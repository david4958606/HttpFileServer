#ifndef HTTPFILESERVER_DIRECTORY_BROWSER_HPP
#define HTTPFILESERVER_DIRECTORY_BROWSER_HPP

#include "file_handler.hpp"
#include <string>
#include <vector>

namespace httpfileserver {

/// DirectoryBrowser generates HTML pages for browsing directories.
///
/// This module converts FileHandler::FileInfo into beautiful, responsive HTML
/// suitable for display in web browsers.
///
/// FEATURES:
/// - Modern, clean design with embedded CSS
/// - Responsive layout (works on mobile/desktop)
/// - File type icons (folders, documents, images, etc.)
/// - Human-readable file sizes (KB, MB, GB)
/// - Formatted timestamps
/// - Breadcrumb navigation
/// - Upload form integrated into the page
///
/// DESIGN PHILOSOPHY:
/// This is an educational project demonstrating:
/// - HTML generation in C++
/// - Modern CSS techniques (flexbox, hover effects)
/// - URL encoding for safe links
/// - User-friendly file browser UI patterns
///
/// Example:
/// ```cpp
/// std::vector<FileHandler::FileInfo> files = handler.listDirectory("/docs");
/// std::string html = DirectoryBrowser::generateHTML("/docs", files);
/// response.set_content(html, "text/html");
/// ```
class DirectoryBrowser {
public:
    /// Generates HTML for a directory listing.
    ///
    /// @param current_path The current directory path (e.g., "/docs" or "/")
    /// @param entries Vector of FileInfo entries to display
    /// @return Complete HTML document with embedded CSS
    [[nodiscard]] static std::string generateHTML(
        const std::string& current_path,
        const std::vector<FileHandler::FileInfo>& entries);

private:
    /// Formats file size in human-readable format.
    /// @param bytes Size in bytes
    /// @return Formatted string like "1.5 KB", "250 MB", etc.
    [[nodiscard]] static std::string formatFileSize(uintmax_t bytes);

    /// Formats file modification time.
    /// @param time Filesystem timestamp
    /// @return Formatted string like "2024-01-29 14:30:00"
    [[nodiscard]] static std::string formatDateTime(
        const std::filesystem::file_time_type& time);

    /// Gets appropriate emoji icon for file type.
    /// @param is_directory True if the entry is a directory
    /// @param filename Filename to determine type from extension
    /// @return Unicode emoji string (e.g., "📁", "📄", "🖼️")
    [[nodiscard]] static std::string getFileIcon(
        bool is_directory,
        const std::string& filename);

    /// URL-encodes a string for safe use in URLs.
    /// @param str String to encode
    /// @return URL-encoded string
    [[nodiscard]] static std::string urlEncode(const std::string& str);

    /// Generates breadcrumb navigation HTML.
    /// @param current_path Current directory path
    /// @return HTML string with breadcrumb links
    [[nodiscard]] static std::string generateBreadcrumb(
        const std::string& current_path);
};

}  // namespace httpfileserver

#endif  // HTTPFILESERVER_DIRECTORY_BROWSER_HPP
