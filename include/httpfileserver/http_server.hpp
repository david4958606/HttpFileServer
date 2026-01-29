#ifndef HTTPFILESERVER_HTTP_SERVER_HPP
#define HTTPFILESERVER_HTTP_SERVER_HPP

#include "httpfileserver/security.hpp"

#include <httplib.h>
#include <filesystem>
#include <memory>
#include <string>

namespace httpfileserver {

class FileHandler;
class RequestRouter;

/// HttpServer manages the HTTP server lifecycle and wiring.
class HttpServer {
public:
    explicit HttpServer(const std::filesystem::path& root_directory,
                        const std::string& address,
                        int port,
                        const security::SecurityConfig& config);
    
    ~HttpServer();

    // Start the server (blocking)
    void start();

    // Stop the server
    void stop();

private:
    httplib::Server server_;
    std::shared_ptr<FileHandler> file_handler_;
    std::unique_ptr<RequestRouter> router_;
    std::string address_;
    int port_;
};

}  // namespace httpfileserver

#endif  // HTTPFILESERVER_HTTP_SERVER_HPP
