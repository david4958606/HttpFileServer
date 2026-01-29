#ifndef HTTPFILESERVER_COMMAND_LINE_PARSER_HPP
#define HTTPFILESERVER_COMMAND_LINE_PARSER_HPP

#include <filesystem>
#include <string>
#include <string_view>

namespace httpfileserver {

class CommandLineParser {
public:
    explicit CommandLineParser(int argc, char* argv[]);

    std::filesystem::path getRootDirectory() const;
    bool shouldShowHelp() const;
    int getPort() const;
    std::string getAddress() const;
    size_t getDownloadSizeBytes() const;
    size_t getUploadSizeBytes() const;

    static void printUsage(std::string_view program_name);

private:
    static void validateDirectory(const std::filesystem::path& path);
    static std::filesystem::path getExecutableDirectory(std::string_view argv0);
    static size_t parseSize(const std::string& value, const std::string& option_name);

    std::filesystem::path root_directory_;
    bool show_help_;
    int port_;
    std::string address_;
    size_t download_size_bytes_;
    size_t upload_size_bytes_;
};

}  // namespace httpfileserver

#endif  // HTTPFILESERVER_COMMAND_LINE_PARSER_HPP
