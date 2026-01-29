#include "httpfileserver/directory_browser.hpp"
#include <sstream>
#include <iomanip>
#include <chrono>
#include <ctime>
#include <algorithm>
#include <cctype>

namespace httpfileserver {

std::string DirectoryBrowser::generateHTML(
    const std::string& current_path,
    const std::vector<FileHandler::FileInfo>& entries)
{
    std::ostringstream html;
    
    html << R"(<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Index of )" << current_path << R"(</title>
    <style>
        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }
        
        body {
            font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, Oxygen, Ubuntu, Cantarell, sans-serif;
            background: #f5f5f5;
            color: #333;
            line-height: 1.6;
        }
        
        .container {
            max-width: 1200px;
            margin: 0 auto;
            padding: 20px;
            background: white;
            min-height: 100vh;
        }
        
        header {
            border-bottom: 2px solid #e1e4e8;
            padding-bottom: 20px;
            margin-bottom: 30px;
        }
        
        h1 {
            color: #24292e;
            font-size: 32px;
            font-weight: 600;
            margin-bottom: 10px;
        }
        
        .breadcrumb {
            font-size: 14px;
            color: #586069;
            margin-top: 10px;
        }
        
        .breadcrumb a {
            color: #0366d6;
            text-decoration: none;
            transition: color 0.2s;
        }
        
        .breadcrumb a:hover {
            color: #0056b3;
            text-decoration: underline;
        }
        
        .breadcrumb span {
            margin: 0 5px;
            color: #959da5;
        }
        
        table {
            width: 100%;
            border-collapse: collapse;
            margin-bottom: 40px;
        }
        
        thead {
            background: #f6f8fa;
            border-top: 1px solid #e1e4e8;
            border-bottom: 1px solid #e1e4e8;
        }
        
        th {
            text-align: left;
            padding: 12px 15px;
            font-weight: 600;
            font-size: 14px;
            color: #24292e;
        }
        
        tbody tr {
            border-bottom: 1px solid #e1e4e8;
            transition: background-color 0.2s;
        }
        
        tbody tr:hover {
            background: #f6f8fa;
        }
        
        td {
            padding: 12px 15px;
            font-size: 14px;
        }
        
        .icon {
            font-size: 20px;
            width: 30px;
            display: inline-block;
        }
        
        .file-name {
            color: #0366d6;
            text-decoration: none;
            font-weight: 500;
            transition: color 0.2s;
        }
        
        .file-name:hover {
            color: #0056b3;
            text-decoration: underline;
        }
        
        .size {
            color: #586069;
            font-family: 'Monaco', 'Menlo', monospace;
            font-size: 13px;
        }
        
        .date {
            color: #586069;
            font-size: 13px;
        }
        
        .upload-section {
            background: #f6f8fa;
            border: 2px dashed #d1d5da;
            border-radius: 6px;
            padding: 30px;
            text-align: center;
            margin-top: 40px;
        }
        
        .upload-section h2 {
            font-size: 20px;
            color: #24292e;
            margin-bottom: 20px;
        }
        
        .upload-form {
            display: flex;
            flex-direction: column;
            align-items: center;
            gap: 15px;
        }
        
        input[type="file"] {
            padding: 10px;
            border: 1px solid #d1d5da;
            border-radius: 6px;
            background: white;
            font-size: 14px;
            cursor: pointer;
        }
        
        input[type="submit"] {
            background: #0366d6;
            color: white;
            border: none;
            padding: 10px 30px;
            border-radius: 6px;
            font-size: 14px;
            font-weight: 600;
            cursor: pointer;
            transition: background-color 0.2s;
        }
        
        input[type="submit"]:hover {
            background: #0056b3;
        }
        
        .empty-message {
            text-align: center;
            padding: 60px 20px;
            color: #586069;
            font-size: 16px;
        }
        
        @media (max-width: 768px) {
            .container {
                padding: 10px;
            }
            
            h1 {
                font-size: 24px;
            }
            
            th, td {
                padding: 8px 10px;
                font-size: 13px;
            }
            
            .size, .date {
                display: none;
            }
        }
    </style>
</head>
<body>
    <div class="container">
        <header>
            <h1>Index of )" << current_path << R"(</h1>
            <div class="breadcrumb">
)";

    html << generateBreadcrumb(current_path);
    
    html << R"(
            </div>
        </header>
        
        <main>
)";

    if (entries.empty()) {
        html << R"(
            <div class="empty-message">
                📭 This directory is empty
            </div>
)";
    } else {
        html << R"(
            <table>
                <thead>
                    <tr>
                        <th colspan="2">Name</th>
                        <th>Size</th>
                        <th>Modified</th>
                    </tr>
                </thead>
                <tbody>
)";
        
        if (current_path != "/" && !current_path.empty()) {
            std::string parent_path = current_path;
            auto last_slash = parent_path.find_last_of('/');
            if (last_slash != std::string::npos && last_slash > 0) {
                parent_path = parent_path.substr(0, last_slash);
            } else {
                parent_path = "/";
            }
            
            html << R"(
                    <tr>
                        <td class="icon">📁</td>
                        <td><a href=")" << parent_path << R"(" class="file-name">..</a></td>
                        <td class="size">-</td>
                        <td class="date">-</td>
                    </tr>
)";
        }
        
        for (const auto& entry : entries) {
            std::string icon = getFileIcon(entry.is_directory, entry.name);
            std::string file_path = current_path;
            if (file_path.back() != '/') {
                file_path += '/';
            }
            file_path += entry.name;
            
            std::string encoded_path = urlEncode(file_path);
            std::string size_str = entry.is_directory ? "-" : formatFileSize(entry.size);
            std::string date_str = formatDateTime(entry.last_modified);
            
            html << R"(
                    <tr>
                        <td class="icon">)" << icon << R"(</td>
                        <td><a href=")" << encoded_path << R"(" class="file-name">)"
                << entry.name << R"(</a></td>
                        <td class="size">)" << size_str << R"(</td>
                        <td class="date">)" << date_str << R"(</td>
                    </tr>
)";
        }
        
        html << R"(
                </tbody>
            </table>
)";
    }
    
    html << R"(
            <div class="upload-section">
                <h2>📤 Upload Files</h2>
                <form class="upload-form" method="POST" action=")" << current_path << R"(" enctype="multipart/form-data">
                    <input type="file" name="file" multiple required>
                    <input type="submit" value="Upload">
                </form>
            </div>
        </main>
    </div>
</body>
</html>
)";
    
    return html.str();
}

std::string DirectoryBrowser::formatFileSize(uintmax_t bytes) {
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    int unit_index = 0;
    double size = static_cast<double>(bytes);
    
    while (size >= 1024.0 && unit_index < 4) {
        size /= 1024.0;
        unit_index++;
    }
    
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << size << " " << units[unit_index];
    return oss.str();
}

std::string DirectoryBrowser::formatDateTime(
    const std::filesystem::file_time_type& time)
{
    auto sctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
        time - std::filesystem::file_time_type::clock::now() +
        std::chrono::system_clock::now()
    );
    
    auto time_t = std::chrono::system_clock::to_time_t(sctp);
    std::tm* tm = std::localtime(&time_t);
    
    std::ostringstream oss;
    oss << std::put_time(tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

std::string DirectoryBrowser::getFileIcon(
    bool is_directory,
    const std::string& filename)
{
    if (is_directory) {
        return "📁";
    }
    
    auto dot_pos = filename.find_last_of('.');
    if (dot_pos == std::string::npos) {
        return "📄";
    }
    
    std::string ext = filename.substr(dot_pos + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    
    if (ext == "txt" || ext == "md" || ext == "log") {
        return "📝";
    } else if (ext == "jpg" || ext == "jpeg" || ext == "png" || 
               ext == "gif" || ext == "bmp" || ext == "svg") {
        return "🖼️";
    } else if (ext == "mp4" || ext == "avi" || ext == "mov" || 
               ext == "mkv" || ext == "webm") {
        return "🎬";
    } else if (ext == "mp3" || ext == "wav" || ext == "flac" || 
               ext == "ogg" || ext == "m4a") {
        return "🎵";
    } else if (ext == "zip" || ext == "tar" || ext == "gz" || 
               ext == "7z" || ext == "rar") {
        return "📦";
    } else if (ext == "pdf") {
        return "📕";
    } else if (ext == "doc" || ext == "docx") {
        return "📘";
    } else if (ext == "xls" || ext == "xlsx") {
        return "📊";
    } else if (ext == "ppt" || ext == "pptx") {
        return "📙";
    } else if (ext == "cpp" || ext == "hpp" || ext == "c" || ext == "h" ||
               ext == "py" || ext == "js" || ext == "ts" || ext == "java" ||
               ext == "html" || ext == "css" || ext == "json" || ext == "xml") {
        return "💻";
    } else if (ext == "exe" || ext == "dll" || ext == "so" || ext == "app") {
        return "⚙️";
    }
    
    return "📄";
}

std::string DirectoryBrowser::urlEncode(const std::string& str) {
    std::ostringstream encoded;
    encoded << std::hex << std::uppercase;
    
    for (unsigned char c : str) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || 
            c == '~' || c == '/') {
            encoded << c;
        } else {
            encoded << '%' << std::setw(2) << std::setfill('0') 
                    << static_cast<int>(c);
        }
    }
    
    return encoded.str();
}

std::string DirectoryBrowser::generateBreadcrumb(const std::string& current_path) {
    std::ostringstream breadcrumb;
    
    breadcrumb << R"(<a href="/">🏠 Home</a>)";
    
    if (current_path != "/" && !current_path.empty()) {
        std::string path = current_path;
        if (path.front() == '/') {
            path = path.substr(1);
        }
        if (!path.empty() && path.back() == '/') {
            path.pop_back();
        }
        
        std::istringstream iss(path);
        std::string component;
        std::string accumulated_path = "";
        
        while (std::getline(iss, component, '/')) {
            if (!component.empty()) {
                accumulated_path += "/" + component;
                breadcrumb << R"( <span>/</span> <a href=")" 
                          << accumulated_path << R"(">)" 
                          << component << R"(</a>)";
            }
        }
    }
    
    return breadcrumb.str();
}

}
