#ifndef HTTPFILESERVER_SECURITY_HPP
#define HTTPFILESERVER_SECURITY_HPP

#include <filesystem>
#include <string>
#include <string_view>
#include <cstddef>

namespace httpfileserver::security {

// ============================================================================
// SECURITY CONFIGURATION
// ============================================================================

/// Configuration for file size limits
struct SecurityConfig {
    size_t max_upload_size;     ///< Maximum allowed upload size in bytes
    size_t max_download_size;   ///< Maximum allowed download size in bytes
};

/// Default security limits
constexpr size_t DEFAULT_MAX_UPLOAD_SIZE = 4ULL * 1024 * 1024 * 1024;    // 4 GiB
constexpr size_t DEFAULT_MAX_DOWNLOAD_SIZE = 4ULL * 1024 * 1024 * 1024;  // 4 GiB

// ============================================================================
// PATH TRAVERSAL PREVENTION
// ============================================================================

/// Validates that a requested path is safe and within the root directory.
///
/// SECURITY CRITICAL: This function prevents directory traversal attacks
/// (CWE-22: Improper Limitation of a Pathname to a Restricted Directory).
///
/// Attack vectors prevented:
/// - Absolute paths: /etc/passwd (rejected)
/// - Relative traversal: ../../etc/passwd (rejected)
/// - Symbolic links: symlinks pointing outside root (rejected)
/// - URL encoding: %2e%2e%2fpasswd (decoded and rejected)
/// - Mixed separators: ..\\..\\passwd (normalized and rejected)
///
/// Implementation details:
/// - Uses std::filesystem::canonical() to resolve all symlinks and ".."
/// - Compares canonical paths to ensure requested_path is within root
/// - Handles both existing and non-existing paths via weakly_canonical()
/// - Fail-safe: returns false on any error or boundary violation
///
/// OWASP Reference: https://owasp.org/www-community/attacks/Path_Traversal
///
/// @param root The root directory that all requests must stay within
/// @param requested_path The path requested by the client
/// @return true if path is safe and within root, false otherwise
/// @note This function is fail-safe: any error returns false
[[nodiscard]] bool isPathSafe(const std::filesystem::path& root,
                               const std::filesystem::path& requested_path);

/// Sanitizes a path string by removing dangerous characters and decoding.
///
/// Performs the following transformations:
/// - Decodes URL-encoded characters (%2e -> ., %2f -> /)
/// - Normalizes path separators to forward slashes
/// - Removes null bytes and other control characters
/// - Collapses multiple consecutive slashes
///
/// NOTE: This function is a preprocessing step. The result MUST be
/// validated with isPathSafe() before any file operations.
///
/// @param path_str The raw path string from the HTTP request
/// @return Sanitized path string
[[nodiscard]] std::string sanitizePath(std::string_view path_str);

// ============================================================================
// FILE SIZE VALIDATION
// ============================================================================

/// Validates that a file size is within allowed limits.
///
/// Prevents:
/// - Denial-of-service via extremely large uploads
/// - Memory exhaustion when reading files
/// - Disk space exhaustion
///
/// @param file_size The size of the file in bytes
/// @param max_size Maximum allowed size in bytes
/// @return true if file_size <= max_size, false otherwise
[[nodiscard]] bool isFileSizeAllowed(size_t file_size, size_t max_size);

/// Validates that a file size is safe for serving to clients.
///
/// @param file_size The size of the file in bytes
/// @param max_size Maximum allowed size for serving in bytes
/// @return true if file_size <= max_size, false otherwise
[[nodiscard]] bool isFileSizeAllowedForServing(size_t file_size, size_t max_size);

// ============================================================================
// COMBINED VALIDATION
// ============================================================================

/// Performs complete security validation for a file access request.
///
/// Combines path safety check and file size validation in a single call.
/// This is the recommended function to use before any file operations.
///
/// @param root The root directory for file serving
/// @param requested_path The path requested by the client
/// @param file_size The size of the file (0 if unknown)
/// @param max_size Maximum allowed file size in bytes
/// @return true if all security checks pass, false otherwise
[[nodiscard]] bool isAccessAllowed(const std::filesystem::path& root,
                                    const std::filesystem::path& requested_path,
                                    size_t file_size,
                                    size_t max_size);

}  // namespace httpfileserver::security

#endif  // HTTPFILESERVER_SECURITY_HPP
