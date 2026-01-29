#include "httpfileserver/command_line_parser.hpp"
#include "httpfileserver/http_server.hpp"
#include "httpfileserver/security.hpp"
#include <iostream>
#include <exception>
#include <csignal>

namespace {
    httpfileserver::HttpServer* g_server = nullptr;

    void signalHandler(int signal) {
        if (signal == SIGINT && g_server) {
            std::cout << "\n\nReceived interrupt signal. Shutting down server...\n";
            g_server->stop();
        }
    }
}

int main(int argc, char* argv[]) {
    try {
        httpfileserver::CommandLineParser parser(argc, argv);
        
        if (parser.shouldShowHelp()) {
            httpfileserver::CommandLineParser::printUsage(argv[0]);
            return 0;
        }
        
        auto root_directory = parser.getRootDirectory();
        int port = parser.getPort();
        std::string address = parser.getAddress();
        
        httpfileserver::security::SecurityConfig config{
            .max_upload_size = parser.getUploadSizeBytes(),
            .max_download_size = parser.getDownloadSizeBytes()
        };
        
        std::cout << "===========================================\n";
        std::cout << "   HttpFileServer - Modern C++ Edition\n";
        std::cout << "===========================================\n";
        std::cout << "Root Directory:   " << root_directory << "\n";
        std::cout << "Server Address:   " << address << "\n";
        std::cout << "Server Port:      " << port << "\n";
        std::cout << "Max Upload Size:  " << (config.max_upload_size / (1024.0 * 1024 * 1024)) << " GiB\n";
        std::cout << "Max Download Size: " << (config.max_download_size / (1024.0 * 1024 * 1024)) << " GiB\n";
        std::cout << "===========================================\n\n";
        
        httpfileserver::HttpServer server(root_directory, address, port, config);
        g_server = &server;
        
        std::signal(SIGINT, signalHandler);
        
        std::cout << "Server starting...\n";
        std::cout << "Visit http://" << (address == "0.0.0.0" ? "localhost" : address) << ":" << port << " in your browser\n";
        std::cout << "Press Ctrl+C to stop the server\n\n";
        
        server.start();
        
        std::cout << "\nServer stopped.\n";
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n\n";
        httpfileserver::CommandLineParser::printUsage(argv[0]);
        return 1;
    }
}
