#include "httpfileserver/security.hpp"
#include <cctype>

namespace httpfileserver::security {

// ============================================================================
// PATH TRAVERSAL PREVENTION IMPLEMENTATION
// ============================================================================

std::string sanitizePath(std::string_view path_str) {
    std::string result;
    result.reserve(path_str.length());

    for (size_t i = 0; i < path_str.length(); ++i) {
        char c = path_str[i];
        unsigned char uc = static_cast<unsigned char>(c);

        // Reject null bytes and other control characters
        if (uc < 0x20 && uc != '\t') {
            continue;
        }

        // Decode URL-encoded characters
        if (c == '%' && i + 2 < path_str.length()) {
            char hex1 = path_str[i + 1];
            char hex2 = path_str[i + 2];

            // Check if both characters are valid hex digits
            if (std::isxdigit(hex1) && std::isxdigit(hex2)) {
                // Convert hex to character
                int value = (std::isdigit(hex1) ? (hex1 - '0') : (std::tolower(hex1) - 'a' + 10)) * 16 +
                            (std::isdigit(hex2) ? (hex2 - '0') : (std::tolower(hex2) - 'a' + 10));

                // Decode all bytes except control characters (for UTF-8 support)
                // Allow bytes >= 0x20 (space) to support UTF-8 multi-byte sequences
                if (value >= 0x20) {
                    result += static_cast<char>(value);
                    i += 2;
                    continue;
                }
            }
        }

        // Normalize backslashes to forward slashes
        if (c == '\\') {
            c = '/';
        }

        // Collapse multiple consecutive slashes
        if (c == '/') {
            if (result.empty() || result.back() != '/') {
                result += c;
            }
        } else {
            result += c;
        }
    }

    // Remove trailing slashes (except for root "/")
    while (result.length() > 1 && result.back() == '/') {
        result.pop_back();
    }

    return result;
}

bool isPathSafe(const std::filesystem::path& root,
                const std::filesystem::path& requested_path) {
    try {
        std::filesystem::path canonical_root = std::filesystem::canonical(root);

        std::filesystem::path resolved;
        if (requested_path.is_absolute()) {
            resolved = std::filesystem::weakly_canonical(requested_path);
        } else {
            resolved = canonical_root / requested_path;
            resolved = std::filesystem::weakly_canonical(resolved);
        }

        std::string resolved_str = resolved.string();
        std::string root_str = canonical_root.string();

        if (root_str.back() != std::filesystem::path::preferred_separator) {
            root_str += std::filesystem::path::preferred_separator;
        }

        if (resolved_str == canonical_root.string() ||
            resolved_str.find(root_str) == 0) {
            return true;
        }

        return false;
    } catch (const std::filesystem::filesystem_error&) {
        return false;
    } catch (const std::exception&) {
        return false;
    }
}

// ============================================================================
// FILE SIZE VALIDATION IMPLEMENTATION
// ============================================================================

bool isFileSizeAllowed(size_t file_size, size_t max_size) {
    return file_size <= max_size;
}

bool isFileSizeAllowedForServing(size_t file_size, size_t max_size) {
    return file_size <= max_size;
}

// ============================================================================
// COMBINED VALIDATION IMPLEMENTATION
// ============================================================================

bool isAccessAllowed(const std::filesystem::path& root,
                     const std::filesystem::path& requested_path,
                     size_t file_size,
                     size_t max_size) {
    if (!isPathSafe(root, requested_path)) {
        return false;
    }

    if (file_size > 0 && !isFileSizeAllowed(file_size, max_size)) {
        return false;
    }

    return true;
}

}  // namespace httpfileserver::security
