#include "httpfileserver/http_server.hpp"

#include "httpfileserver/file_handler.hpp"
#include "httpfileserver/request_router.hpp"
#include "httpfileserver/security.hpp"

#include <chrono>
#include <csignal>
#include <iostream>

namespace httpfileserver {

namespace {

httplib::Server* g_active_server = nullptr;

void handleSignal(int) {
    if (g_active_server) {
        g_active_server->stop();
    }
}

}

HttpServer::HttpServer(const std::filesystem::path& root_directory, 
                       const std::string& address,
                       int port,
                       const security::SecurityConfig& config)
    : file_handler_(std::make_shared<FileHandler>(root_directory, config)),
      router_(std::make_unique<RequestRouter>(file_handler_, config)),
      address_(address),
      port_(port) {
    server_.set_payload_max_length(config.max_upload_size + 1024 * 1024);
    server_.set_read_timeout(std::chrono::seconds(5));
    server_.set_write_timeout(std::chrono::seconds(5));
    server_.set_idle_interval(std::chrono::seconds(30));
    server_.set_keep_alive_timeout(5);
    server_.set_keep_alive_max_count(20);

    server_.Get(R"(/.*)", router_->handleGet());
    server_.Post(R"(/.*)", router_->handlePost());
}

HttpServer::~HttpServer() = default;

void HttpServer::start() {
    std::cout << "HTTP file server listening on http://" << address_ << ":" << port_ << "/"
              << std::endl;

    g_active_server = &server_;
    std::signal(SIGINT, handleSignal);
    
#ifndef _WIN32
    std::signal(SIGTERM, handleSignal);
#endif

    if (!server_.listen(address_, port_)) {
        std::cerr << "Failed to start server on " << address_ << ":" << port_ << std::endl;
    }

    g_active_server = nullptr;
}

void HttpServer::stop() {
    server_.stop();
}

}  // namespace httpfileserver
