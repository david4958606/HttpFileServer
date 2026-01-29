#ifndef HTTPFILESERVER_FILE_HANDLER_HPP
#define HTTPFILESERVER_FILE_HANDLER_HPP

#include "httpfileserver/security.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>
#include <cstddef>

namespace httpfileserver {

/// FileHandler manages all file system operations with security validation.
///
/// This module provides a secure interface for:
/// - Listing directory contents
/// - Reading file contents
/// - Writing files (uploads)
/// - Path validation and normalization
///
/// SECURITY DESIGN:
/// - All paths are validated against directory traversal attacks
/// - File sizes are checked before reading/writing
/// - Operations fail safely (return empty optional/false on error)
/// - No exceptions thrown from public API
///
/// USAGE PATTERN:
/// 1. Create FileHandler with root directory
/// 2. Call operations with relative paths (e.g., "docs/readme.txt")
/// 3. Check return values (std::optional or bool)
/// 4. Handle errors gracefully
///
/// Example:
/// ```cpp
/// FileHandler handler("/var/www/html");
/// if (auto content = handler.readFile("index.html")) {
///     // Use *content
/// } else {
///     // Handle error
/// }
/// ```
class FileHandler {
public:
    /// Information about a file or directory
    struct FileInfo {
        std::string name;                              ///< File/directory name
        bool is_directory;                             ///< true if directory
        uintmax_t size;                                ///< Size in bytes
        std::filesystem::file_time_type last_modified; ///< Last modification time
    };

    /// Creates a FileHandler for the given root directory.
    ///
    /// @param root_directory The root directory for all file operations.
    ///                       All relative paths must stay within this directory.
    /// @param config Security configuration for file size limits
    /// @throws std::filesystem::filesystem_error if root_directory doesn't exist
    explicit FileHandler(const std::filesystem::path& root_directory,
                         const security::SecurityConfig& config);

    /// Lists the contents of a directory.
    ///
    /// SECURITY: The relative_path is validated with security::isPathSafe()
    /// before any directory operations.
    ///
    /// Results are sorted:
    /// 1. Directories first (alphabetically)
    /// 2. Files second (alphabetically)
    ///
    /// @param relative_path Path relative to root (e.g., "docs" or "docs/api")
    /// @return Vector of FileInfo for directory contents, empty on error
    /// @note Returns empty vector if path is invalid, not a directory, or inaccessible
    [[nodiscard]] std::vector<FileInfo> listDirectory(
        const std::string& relative_path) const;

    /// Gets metadata for a file or directory.
    ///
    /// SECURITY: The relative_path is validated with security::isPathSafe()
    /// before any filesystem queries.
    ///
    /// @param relative_path Path relative to root
    /// @return FileInfo if the path exists, empty optional on error or not found
    [[nodiscard]] std::optional<FileInfo> getInfo(
        const std::string& relative_path) const;

    /// Reads the entire contents of a file.
    ///
    /// SECURITY: 
    /// - Path is validated with security::isPathSafe()
    /// - File size is checked with security::isFileSizeAllowedForServing()
    /// - Prevents reading files larger than 1 GB
    ///
    /// @param relative_path Path relative to root (e.g., "docs/readme.txt")
    /// @return File contents as string, empty optional on error
    /// @note Returns empty optional if:
    ///       - Path is invalid or unsafe
    ///       - File doesn't exist
    ///       - File is too large
    ///       - Read fails
    [[nodiscard]] std::optional<std::string> readFile(
        const std::string& relative_path) const;

    /// Writes content to a file (for uploads).
    ///
    /// SECURITY:
    /// - Path is validated with security::isPathSafe()
    /// - Content size is checked with security::isFileSizeAllowed()
    /// - Prevents writing files larger than 100 MB
    /// - Uses atomic write (write to temp file, then rename)
    ///
    /// Creates parent directories if they don't exist.
    ///
    /// @param relative_path Path relative to root (e.g., "uploads/file.txt")
    /// @param content The file contents to write
    /// @return true if write succeeded, false otherwise
    /// @note Returns false if:
    ///       - Path is invalid or unsafe
    ///       - Content is too large
    ///       - Write fails
    ///       - Directory creation fails
    bool writeFile(const std::string& relative_path,
                   const std::string& content);

    /// Checks if a path is valid and accessible.
    ///
    /// SECURITY: Uses security::isPathSafe() to validate the path.
    ///
    /// @param relative_path Path relative to root
    /// @return true if path is safe and within root directory
    [[nodiscard]] bool isValidPath(const std::string& relative_path) const;

    /// Gets the full filesystem path for a relative path.
    ///
    /// SECURITY: This is an internal helper. The result should only be used
    /// after isPathSafe() validation.
    ///
    /// @param relative_path Path relative to root
    /// @return Full filesystem path (may not exist)
    [[nodiscard]] std::filesystem::path getFullPath(
        const std::string& relative_path) const;

private:
    std::filesystem::path root_directory_;
    security::SecurityConfig config_;

    /// Helper to validate path safety before operations.
    /// Returns the full path if safe, empty optional otherwise.
    [[nodiscard]] std::optional<std::filesystem::path> validateAndGetPath(
        const std::string& relative_path) const;
};

}  // namespace httpfileserver

#endif  // HTTPFILESERVER_FILE_HANDLER_HPP
