#include "httpfileserver/request_router.hpp"

#include "httpfileserver/directory_browser.hpp"
#include "httpfileserver/file_handler.hpp"
#include "httpfileserver/security.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <memory>
#include <unordered_map>
#include <vector>

namespace httpfileserver {

namespace {

std::string sanitizeRequestPath(const std::string& raw_path) {
    std::string sanitized = security::sanitizePath(raw_path);
    if (sanitized.empty()) {
        return "/";
    }
    return sanitized;
}

std::string toRelativePath(const std::string& sanitized_path) {
    if (!sanitized_path.empty() && sanitized_path.front() == '/') {
        return sanitized_path.substr(1);
    }
    return sanitized_path;
}

}

RequestRouter::RequestRouter(std::shared_ptr<FileHandler> file_handler,
                             const security::SecurityConfig& config)
    : file_handler_(std::move(file_handler)), config_(config) {}

httplib::Server::Handler RequestRouter::handleGet() {
    return [this](const httplib::Request& req, httplib::Response& res) {
        if (!file_handler_) {
            res.status = 500;
            res.set_content("File handler not initialized", "text/plain");
            return;
        }

        const std::string sanitized_path = sanitizeRequestPath(req.path);
        const std::string relative_path = toRelativePath(sanitized_path);

        if (!file_handler_->isValidPath(relative_path)) {
            std::cerr << "Security violation: rejected GET path: " << req.path
                      << std::endl;
            res.status = 403;
            res.set_content("Forbidden", "text/plain");
            return;
        }

        auto info = file_handler_->getInfo(relative_path);
        if (!info) {
            res.status = 404;
            res.set_content("Not Found", "text/plain");
            return;
        }

        if (info->is_directory) {
            serveDirectory(req, res, relative_path);
            return;
        }

        if (!security::isFileSizeAllowedForServing(info->size, config_.max_download_size)) {
            std::cerr << "Security violation: file too large to serve: "
                      << relative_path << std::endl;
            res.status = 413;
            res.set_content("File too large", "text/plain");
            return;
        }

        serveFile(req, res, relative_path);
    };
}

httplib::Server::Handler RequestRouter::handlePost() {
    return [this](const httplib::Request& req, httplib::Response& res) {
        if (!file_handler_) {
            res.status = 500;
            res.set_content("File handler not initialized", "text/plain");
            return;
        }

        const std::string sanitized_path = sanitizeRequestPath(req.path);
        const std::string relative_path = toRelativePath(sanitized_path);

        if (!file_handler_->isValidPath(relative_path)) {
            std::cerr << "Security violation: rejected POST path: " << req.path
                      << std::endl;
            res.status = 403;
            res.set_content("Forbidden", "text/plain");
            return;
        }

        auto info = file_handler_->getInfo(relative_path);
        if (info && !info->is_directory) {
            res.status = 400;
            res.set_content("Upload target must be a directory", "text/plain");
            return;
        }

        handleUpload(req, res, relative_path);
    };
}

void RequestRouter::serveDirectory(const httplib::Request& req,
                                   httplib::Response& res,
                                   const std::string& path) {
    const std::string sanitized_path = sanitizeRequestPath(req.path);
    const std::string display_path = sanitized_path.empty() ? "/" : sanitized_path;

    auto entries = file_handler_->listDirectory(path);
    std::string html = DirectoryBrowser::generateHTML(display_path, entries);
    res.status = 200;
    res.set_content(html, "text/html");
}

void RequestRouter::serveFile(const httplib::Request& req,
                              httplib::Response& res,
                              const std::string& path) {
    (void)req;
    
    auto info = file_handler_->getInfo(path);
    if (!info || info->is_directory) {
        res.status = 500;
        res.set_content("Failed to read file", "text/plain");
        return;
    }

    const uintmax_t file_size = info->size;
    const std::filesystem::path full_path = file_handler_->getFullPath(path);
    const std::string mime_type = getMimeType(path);
    
    res.set_header("Accept-Ranges", "bytes");
    
    auto file_ptr = std::make_shared<std::ifstream>(full_path, std::ios::binary);
    if (!file_ptr->is_open()) {
        res.status = 500;
        res.set_content("Failed to open file", "text/plain");
        return;
    }
    
    res.set_content_provider(
        file_size,
        mime_type,
        [file_ptr](size_t offset, size_t length, httplib::DataSink& sink) -> bool {
            constexpr size_t CHUNK_SIZE = 256 * 1024;
            
            file_ptr->clear();
            file_ptr->seekg(static_cast<std::streamoff>(offset), std::ios::beg);
            if (!*file_ptr) {
                return false;
            }
            
            size_t remaining = length;
            std::vector<char> buffer(CHUNK_SIZE);
            
            while (remaining > 0) {
                const size_t to_read = std::min(remaining, buffer.size());
                file_ptr->read(buffer.data(), static_cast<std::streamsize>(to_read));
                const size_t bytes_read = static_cast<size_t>(file_ptr->gcount());
                
                if (bytes_read == 0) {
                    return false;
                }
                
                if (!sink.write(buffer.data(), bytes_read)) {
                    return false;
                }
                
                remaining -= bytes_read;
            }
            
            return true;
        },
        [file_ptr](bool) {
        }
    );
    
    std::cout << "✓ Downloaded: " << path << " (" << file_size << " bytes)" << std::endl;
}

void RequestRouter::handleUpload(const httplib::Request& req,
                                 httplib::Response& res,
                                 const std::string& path) {
    if (!req.is_multipart_form_data()) {
        res.status = 400;
        res.set_content("Expected multipart/form-data", "text/plain");
        return;
    }

    if (req.files.empty()) {
        res.status = 400;
        res.set_content("No files provided", "text/plain");
        return;
    }

    // cpp-httplib parses multipart form-data into req.files entries.
    size_t saved_files = 0;

    for (const auto& item : req.files) {
        const auto& file = item.second;

        if (file.filename.empty()) {
            continue;
        }

        if (file.filename.find('/') != std::string::npos ||
            file.filename.find('\\') != std::string::npos) {
            res.status = 400;
            res.set_content("Invalid filename", "text/plain");
            return;
        }

        if (!security::isFileSizeAllowed(file.content.size(), config_.max_upload_size)) {
            std::cerr << "Security violation: upload too large: "
                      << file.filename << std::endl;
            res.status = 413;
            res.set_content("File too large", "text/plain");
            return;
        }

        std::string target_path =
            path.empty() ? file.filename : (path + "/" + file.filename);

        if (!file_handler_->isValidPath(target_path)) {
            std::cerr << "Security violation: rejected upload path: "
                      << target_path << std::endl;
            res.status = 403;
            res.set_content("Forbidden", "text/plain");
            return;
        }

        if (!file_handler_->writeFile(target_path, file.content)) {
            res.status = 500;
            res.set_content("Failed to save file", "text/plain");
            return;
        }

        ++saved_files;
    }

    if (saved_files == 0) {
        res.status = 400;
        res.set_content("No valid files provided", "text/plain");
        return;
    }

    res.status = 200;
    res.set_content("Upload complete", "text/plain");
}

std::string RequestRouter::getMimeType(const std::string& filename) {
    // Common extension-to-MIME mappings for browser rendering.
    static const std::unordered_map<std::string, std::string> kMimeTypes = {
        {"html", "text/html"},
        {"htm", "text/html"},
        {"txt", "text/plain"},
        {"log", "text/plain"},
        {"md", "text/plain"},
        {"css", "text/css"},
        {"js", "application/javascript"},
        {"json", "application/json"},
        {"xml", "application/xml"},
        {"csv", "text/csv"},
        {"png", "image/png"},
        {"jpg", "image/jpeg"},
        {"jpeg", "image/jpeg"},
        {"gif", "image/gif"},
        {"svg", "image/svg+xml"},
        {"webp", "image/webp"},
        {"ico", "image/x-icon"},
        {"pdf", "application/pdf"},
        {"zip", "application/zip"},
        {"tar", "application/x-tar"},
        {"gz", "application/gzip"},
        {"bz2", "application/x-bzip2"},
        {"7z", "application/x-7z-compressed"},
        {"rar", "application/vnd.rar"},
        {"mp3", "audio/mpeg"},
        {"wav", "audio/wav"},
        {"ogg", "audio/ogg"},
        {"m4a", "audio/mp4"},
        {"flac", "audio/flac"},
        {"mp4", "video/mp4"},
        {"webm", "video/webm"}
    };

    auto dot_pos = filename.find_last_of('.');
    if (dot_pos == std::string::npos || dot_pos + 1 >= filename.size()) {
        return "application/octet-stream";
    }

    std::string ext = filename.substr(dot_pos + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return std::tolower(c); });

    auto it = kMimeTypes.find(ext);
    if (it != kMimeTypes.end()) {
        return it->second;
    }

    return "application/octet-stream";
}

}  // namespace httpfileserver
