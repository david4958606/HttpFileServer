#ifndef HTTPFILESERVER_REQUEST_ROUTER_HPP
#define HTTPFILESERVER_REQUEST_ROUTER_HPP

#include "httpfileserver/security.hpp"

#include <httplib.h>
#include <memory>
#include <string>

namespace httpfileserver {

class FileHandler;

/// RequestRouter handles HTTP routing and business logic.
class RequestRouter {
public:
    explicit RequestRouter(std::shared_ptr<FileHandler> file_handler,
                          const security::SecurityConfig& config);

    // Handle GET requests (browse/download)
    httplib::Server::Handler handleGet();

    // Handle POST requests (upload)
    httplib::Server::Handler handlePost();

private:
    std::shared_ptr<FileHandler> file_handler_;
    security::SecurityConfig config_;

    // Generate directory listing HTML
    void serveDirectory(const httplib::Request& req, httplib::Response& res,
                        const std::string& path);

    // Serve file download
    void serveFile(const httplib::Request& req, httplib::Response& res,
                   const std::string& path);

    // Handle file upload
    void handleUpload(const httplib::Request& req, httplib::Response& res,
                      const std::string& path);

    // Get MIME type from filename
    std::string getMimeType(const std::string& filename);
};

}  // namespace httpfileserver

#endif  // HTTPFILESERVER_REQUEST_ROUTER_HPP
