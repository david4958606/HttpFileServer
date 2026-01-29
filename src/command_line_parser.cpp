#include "httpfileserver/command_line_parser.hpp"

#include <iostream>
#include <stdexcept>
#include <charconv>

namespace httpfileserver {

CommandLineParser::CommandLineParser(int argc, char* argv[])
    : show_help_(false),
      port_(8080),
      address_("0.0.0.0"),
      download_size_bytes_(4ULL * 1024 * 1024 * 1024),
      upload_size_bytes_(4ULL * 1024 * 1024 * 1024) {
    
    if (argc < 1 || argv == nullptr) {
        throw std::runtime_error("Invalid command-line arguments");
    }

    std::string positional_arg;
    
    for (int i = 1; i < argc; ++i) {
        std::string_view arg(argv[i]);
        
        if (arg == "--help" || arg == "-h") {
            show_help_ = true;
            return;
        } else if (arg == "-p" || arg == "--port") {
            if (i + 1 >= argc) {
                throw std::runtime_error("Option " + std::string(arg) + " requires a value");
            }
            std::string port_str(argv[++i]);
            int port_val = 0;
            auto [ptr, ec] = std::from_chars(port_str.data(), port_str.data() + port_str.size(), port_val);
            if (ec != std::errc() || port_val <= 0 || port_val > 65535) {
                throw std::runtime_error("Invalid port number: " + port_str + " (must be 1-65535)");
            }
            port_ = port_val;
        } else if (arg == "-a" || arg == "--address") {
            if (i + 1 >= argc) {
                throw std::runtime_error("Option " + std::string(arg) + " requires a value");
            }
            address_ = argv[++i];
        } else if (arg == "-ds" || arg == "--download-size") {
            if (i + 1 >= argc) {
                throw std::runtime_error("Option " + std::string(arg) + " requires a value");
            }
            download_size_bytes_ = parseSize(argv[++i], std::string(arg));
        } else if (arg == "-us" || arg == "--upload-size") {
            if (i + 1 >= argc) {
                throw std::runtime_error("Option " + std::string(arg) + " requires a value");
            }
            upload_size_bytes_ = parseSize(argv[++i], std::string(arg));
        } else if (arg[0] == '-') {
            throw std::runtime_error("Unknown option: " + std::string(arg));
        } else {
            if (!positional_arg.empty()) {
                throw std::runtime_error("Multiple directories specified");
            }
            positional_arg = arg;
        }
    }

    if (!positional_arg.empty()) {
        root_directory_ = std::filesystem::path(positional_arg);
    } else {
        root_directory_ = getExecutableDirectory(argv[0]);
    }

    validateDirectory(root_directory_);
}

std::filesystem::path CommandLineParser::getRootDirectory() const {
    return root_directory_;
}

bool CommandLineParser::shouldShowHelp() const {
    return show_help_;
}

int CommandLineParser::getPort() const {
    return port_;
}

std::string CommandLineParser::getAddress() const {
    return address_;
}

size_t CommandLineParser::getDownloadSizeBytes() const {
    return download_size_bytes_;
}

size_t CommandLineParser::getUploadSizeBytes() const {
    return upload_size_bytes_;
}

void CommandLineParser::printUsage(std::string_view program_name) {
    std::cout << "Usage: " << program_name << " [OPTIONS] [DIRECTORY]\n"
              << "\n"
              << "Serve files from a directory via HTTP.\n"
              << "\n"
              << "Positional arguments:\n"
              << "  DIRECTORY                Path to directory to serve (default: executable's directory)\n"
              << "\n"
              << "Options:\n"
              << "  -h, --help               Show this help message and exit\n"
              << "  -p, --port PORT          Server port (default: 8080)\n"
              << "  -a, --address ADDRESS    Bind address (default: 0.0.0.0)\n"
              << "                           Use 127.0.0.1 for localhost only\n"
              << "  -ds, --download-size GB  Max download size in GiB (default: 4)\n"
              << "  -us, --upload-size GB    Max upload size in GiB (default: 4)\n"
              << "\n"
              << "Examples:\n"
              << "  " << program_name << "                              # Default settings\n"
              << "  " << program_name << " -p 3000 /var/www             # Custom port\n"
              << "  " << program_name << " -a 127.0.0.1 ./public        # Localhost only\n"
              << "  " << program_name << " -us 10 -ds 20 /data          # Custom size limits\n";
}

void CommandLineParser::validateDirectory(const std::filesystem::path& path) {
    if (!std::filesystem::exists(path)) {
        throw std::runtime_error("Directory does not exist: " + path.string());
    }

    if (!std::filesystem::is_directory(path)) {
        throw std::runtime_error("Path is not a directory: " + path.string());
    }
}

std::filesystem::path CommandLineParser::getExecutableDirectory(
    std::string_view argv0) {
    std::filesystem::path exe_path(argv0);

    if (!exe_path.is_absolute()) {
        exe_path = std::filesystem::absolute(exe_path);
    }

    return exe_path.parent_path();
}

size_t CommandLineParser::parseSize(const std::string& value, const std::string& option_name) {
    double size_gib = 0.0;
    try {
        size_gib = std::stod(value);
    } catch (const std::exception&) {
        throw std::runtime_error("Invalid size for " + option_name + ": " + value);
    }
    
    if (size_gib <= 0) {
        throw std::runtime_error("Size must be positive for " + option_name + ": " + value);
    }
    
    if (size_gib > 1024) {
        throw std::runtime_error("Size too large for " + option_name + ": " + value + " (max 1024 GiB)");
    }
    
    return static_cast<size_t>(size_gib * 1024 * 1024 * 1024);
}

}  // namespace httpfileserver
