#include "httpfileserver/file_handler.hpp"
#include "httpfileserver/security.hpp"

#include <algorithm>
#include <fstream>
#include <iostream>

namespace httpfileserver {

FileHandler::FileHandler(const std::filesystem::path& root_directory,
                         const security::SecurityConfig& config)
    : root_directory_(root_directory), config_(config) {
    if (!std::filesystem::exists(root_directory_)) {
        throw std::filesystem::filesystem_error(
            "Root directory does not exist",
            root_directory_,
            std::make_error_code(std::errc::no_such_file_or_directory));
    }
}

std::optional<std::filesystem::path> FileHandler::validateAndGetPath(
    const std::string& relative_path) const {
    std::string sanitized = security::sanitizePath(relative_path);
    std::filesystem::path requested_path(sanitized);

    if (!security::isPathSafe(root_directory_, requested_path)) {
        std::cerr << "Security violation: unsafe path requested: " << relative_path
                  << std::endl;
        return std::nullopt;
    }

    return root_directory_ / requested_path;
}

std::vector<FileHandler::FileInfo> FileHandler::listDirectory(
    const std::string& relative_path) const {
    std::vector<FileInfo> result;

    auto full_path = validateAndGetPath(relative_path);
    if (!full_path) {
        return result;
    }

    try {
        if (!std::filesystem::exists(*full_path)) {
            std::cerr << "Directory does not exist: " << *full_path << std::endl;
            return result;
        }

        if (!std::filesystem::is_directory(*full_path)) {
            std::cerr << "Path is not a directory: " << *full_path << std::endl;
            return result;
        }

        std::vector<FileInfo> directories;
        std::vector<FileInfo> files;

        for (const auto& entry : std::filesystem::directory_iterator(*full_path)) {
            try {
                FileInfo info;
                info.name = entry.path().filename().string();
                info.is_directory = entry.is_directory();
                info.size = entry.is_regular_file() ? entry.file_size() : 0;
                info.last_modified = entry.last_write_time();

                if (info.is_directory) {
                    directories.push_back(info);
                } else {
                    files.push_back(info);
                }
            } catch (const std::filesystem::filesystem_error& e) {
                std::cerr << "Error reading entry: " << e.what() << std::endl;
            }
        }

        std::sort(directories.begin(), directories.end(),
                  [](const FileInfo& a, const FileInfo& b) {
                      return a.name < b.name;
                  });

        std::sort(files.begin(), files.end(),
                  [](const FileInfo& a, const FileInfo& b) {
                      return a.name < b.name;
                  });

        result.insert(result.end(), directories.begin(), directories.end());
        result.insert(result.end(), files.begin(), files.end());

    } catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "Error listing directory: " << e.what() << std::endl;
    }

    return result;
}

std::optional<FileHandler::FileInfo> FileHandler::getInfo(
    const std::string& relative_path) const {
    auto full_path = validateAndGetPath(relative_path);
    if (!full_path) {
        return std::nullopt;
    }

    try {
        if (!std::filesystem::exists(*full_path)) {
            std::cerr << "Path does not exist: " << *full_path << std::endl;
            return std::nullopt;
        }

        FileInfo info;
        info.name = full_path->filename().string();
        info.is_directory = std::filesystem::is_directory(*full_path);

        if (!info.is_directory && !std::filesystem::is_regular_file(*full_path)) {
            std::cerr << "Path is not a file or directory: " << *full_path
                      << std::endl;
            return std::nullopt;
        }

        info.size = info.is_directory ? 0 : std::filesystem::file_size(*full_path);
        info.last_modified = std::filesystem::last_write_time(*full_path);

        return info;
    } catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "Filesystem error getting info: " << e.what() << std::endl;
        return std::nullopt;
    } catch (const std::exception& e) {
        std::cerr << "Unexpected error getting info: " << e.what() << std::endl;
        return std::nullopt;
    }
}

std::optional<std::string> FileHandler::readFile(
    const std::string& relative_path) const {
    auto full_path = validateAndGetPath(relative_path);
    if (!full_path) {
        return std::nullopt;
    }

    try {
        if (!std::filesystem::exists(*full_path)) {
            std::cerr << "File does not exist: " << *full_path << std::endl;
            return std::nullopt;
        }

        if (!std::filesystem::is_regular_file(*full_path)) {
            std::cerr << "Path is not a regular file: " << *full_path << std::endl;
            return std::nullopt;
        }

        uintmax_t file_size = std::filesystem::file_size(*full_path);
        if (!security::isFileSizeAllowedForServing(file_size, config_.max_download_size)) {
            std::cerr << "File too large to serve: " << *full_path
                      << " (" << file_size << " bytes)" << std::endl;
            return std::nullopt;
        }

        std::ifstream file(*full_path, std::ios::binary);
        if (!file.is_open()) {
            std::cerr << "Failed to open file: " << *full_path << std::endl;
            return std::nullopt;
        }

        std::string content((std::istreambuf_iterator<char>(file)),
                            std::istreambuf_iterator<char>());

        if (file.bad()) {
            std::cerr << "Error reading file: " << *full_path << std::endl;
            return std::nullopt;
        }

        return content;

    } catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "Filesystem error reading file: " << e.what() << std::endl;
        return std::nullopt;
    } catch (const std::exception& e) {
        std::cerr << "Unexpected error reading file: " << e.what() << std::endl;
        return std::nullopt;
    }
}

bool FileHandler::writeFile(const std::string& relative_path,
                            const std::string& content) {
    auto full_path = validateAndGetPath(relative_path);
    if (!full_path) {
        return false;
    }

    try {
        if (!security::isFileSizeAllowed(content.size(), config_.max_upload_size)) {
            std::cerr << "File content too large to upload: " << content.size()
                      << " bytes" << std::endl;
            return false;
        }

        std::filesystem::path parent = full_path->parent_path();
        if (!std::filesystem::exists(parent)) {
            try {
                std::filesystem::create_directories(parent);
            } catch (const std::filesystem::filesystem_error& e) {
                std::cerr << "Failed to create parent directories: " << e.what()
                          << std::endl;
                return false;
            }
        }

        std::filesystem::path temp_path = full_path->string() + ".tmp";

        std::ofstream temp_file(temp_path, std::ios::binary);
        if (!temp_file.is_open()) {
            std::cerr << "Failed to open temporary file: " << temp_path
                      << std::endl;
            return false;
        }

        temp_file.write(content.data(), content.size());
        if (temp_file.bad()) {
            std::cerr << "Error writing to temporary file: " << temp_path
                      << std::endl;
            temp_file.close();
            std::filesystem::remove(temp_path);
            return false;
        }

        temp_file.close();

        try {
            std::filesystem::rename(temp_path, *full_path);
        } catch (const std::filesystem::filesystem_error& e) {
            std::cerr << "Failed to rename temporary file: " << e.what()
                      << std::endl;
            std::filesystem::remove(temp_path);
            return false;
        }

        return true;

    } catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "Filesystem error writing file: " << e.what() << std::endl;
        return false;
    } catch (const std::exception& e) {
        std::cerr << "Unexpected error writing file: " << e.what() << std::endl;
        return false;
    }
}

bool FileHandler::isValidPath(const std::string& relative_path) const {
    return validateAndGetPath(relative_path).has_value();
}

std::filesystem::path FileHandler::getFullPath(
    const std::string& relative_path) const {
    std::string sanitized = security::sanitizePath(relative_path);
    return root_directory_ / sanitized;
}

}  // namespace httpfileserver
