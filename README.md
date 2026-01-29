# HttpFileServer

A modern C++ HTTP file server for educational purposes, demonstrating clean architecture and modern C++ practices.

## Features

- 📁 **Directory Browsing**: Beautiful web interface for navigating directories
- ⬇️ **File Download**: Download files with proper MIME types and HTTP headers
- ⬆️ **File Upload**: Upload files via multipart form-data
- 🔒 **Security**: Path traversal prevention, file size limits
- 🎨 **Modern UI**: Responsive design with file type icons and breadcrumb navigation
- 🏗️ **Clean Architecture**: Layered design with clear separation of concerns

## Architecture

The project demonstrates modern C++ software architecture with clear layer separation:

```
┌─────────────────────────────────────────┐
│           main.cpp (Entry Point)        │
└──────────────────┬──────────────────────┘
                   │
┌──────────────────▼──────────────────────┐
│         HttpServer (HTTP Layer)         │
│  - Server lifecycle management          │
│  - Handler registration                 │
└──────────────────┬──────────────────────┘
                   │
┌──────────────────▼──────────────────────┐
│      RequestRouter (Routing Layer)      │
│  - GET/POST request handling            │
│  - MIME type detection                  │
│  - Multipart form parsing               │
└──────┬────────────────────┬─────────────┘
       │                    │
       ▼                    ▼
┌─────────────────┐  ┌──────────────────┐
│   FileHandler   │  │ DirectoryBrowser │
│ (File System)   │  │  (HTML Gen)      │
│  - List dirs    │  │  - HTML/CSS      │
│  - Read files   │  │  - Breadcrumbs   │
│  - Write files  │  │  - Icons         │
└────────┬────────┘  └──────────────────┘
         │
         ▼
┌─────────────────────────────────────────┐
│        Security (Validation Layer)      │
│  - Path traversal prevention (CWE-22)   │
│  - File size limits                     │
│  - Path sanitization                    │
└─────────────────────────────────────────┘
```

### Module Descriptions

- **CommandLineParser**: Parses CLI arguments, validates directories
- **Security**: Prevents path traversal attacks, enforces size limits
- **FileHandler**: Abstracts file system operations with security checks
- **DirectoryBrowser**: Generates beautiful HTML for directory listings
- **RequestRouter**: Routes HTTP requests to appropriate handlers
- **HttpServer**: Manages HTTP server lifecycle using cpp-httplib

## Modern C++ Features Demonstrated

- ✅ **C++17 Standard Library**
  - `std::filesystem` for cross-platform path handling
  - `std::optional` for error handling
  - `std::string_view` for efficient string operations
  - Structured bindings

- ✅ **Smart Pointers**
  - `std::unique_ptr` for unique ownership
  - `std::shared_ptr` for shared ownership
  - No raw pointers or manual memory management

- ✅ **RAII Principles**
  - Automatic resource management
  - Exception-safe code

- ✅ **Modern Error Handling**
  - `std::optional` for expected failures
  - Exceptions for unexpected errors
  - `[[nodiscard]]` attributes for safety-critical functions

- ✅ **Security Best Practices**
  - Canonical path resolution
  - URL encoding/decoding
  - Input validation
  - Fail-safe error handling

## Build Requirements

- **C++17 compatible compiler**:
  - GCC 8+ / Clang 7+ / MSVC 2019+
- **CMake 3.15 or higher**
- **Internet connection** (for downloading cpp-httplib via FetchContent)

## Building the Project

```bash
# Clone or navigate to the project directory
cd HttpFileServer

# Create build directory
mkdir build
cd build

# Configure with CMake
cmake ..

# Build
cmake --build .

# The executable will be at: build/httpfileserver
```

## Usage

### Basic Usage

```bash
# Run server with default settings (port 8080, bind to all interfaces)
./httpfileserver

# Run server in specific directory
./httpfileserver /path/to/serve

# Run with custom port
./httpfileserver -p 3000 /path/to/serve

# Run on localhost only (more secure)
./httpfileserver -a 127.0.0.1 /path/to/serve

# Run with custom file size limits (in GiB)
./httpfileserver -us 2 -ds 10 /path/to/serve

# Show help
./httpfileserver --help
```

### Command-Line Options

| Option | Description | Default |
|--------|-------------|---------|
| `[DIRECTORY]` | Path to directory to serve | Executable's directory |
| `-h, --help` | Show help message and exit | - |
| `-p, --port PORT` | Server port (1-65535) | 8080 |
| `-a, --address ADDRESS` | Bind address | 0.0.0.0 (all interfaces) |
| `-ds, --download-size GB` | Max download size in GiB | 4 |
| `-us, --upload-size GB` | Max upload size in GiB | 4 |

**Address Options:**
- `0.0.0.0` - Listen on all network interfaces (default)
- `127.0.0.1` - Listen on localhost only (more secure, local access only)

### Example Sessions

**Basic usage:**
```bash
$ ./httpfileserver /Users/alice/Documents
===========================================
   HttpFileServer - Modern C++ Edition
===========================================
Root Directory:   /Users/alice/Documents
Server Address:   0.0.0.0
Server Port:      8080
Max Upload Size:  4 GiB
Max Download Size: 4 GiB
===========================================

Server starting...
Visit http://localhost:8080 in your browser
Press Ctrl+C to stop the server
```

**Custom port and localhost only:**
```bash
$ ./httpfileserver -p 9000 -a 127.0.0.1 ~/projects
===========================================
   HttpFileServer - Modern C++ Edition
===========================================
Root Directory:   /Users/alice/projects
Server Address:   127.0.0.1
Server Port:      9000
Max Upload Size:  4 GiB
Max Download Size: 4 GiB
===========================================

Server starting...
Visit http://127.0.0.1:9000 in your browser
Press Ctrl+C to stop the server
```

**Large file transfers:**
```bash
$ ./httpfileserver -us 10 -ds 20 /media
===========================================
   HttpFileServer - Modern C++ Edition
===========================================
Root Directory:   /media
Server Address:   0.0.0.0
Server Port:      8080
Max Upload Size:  10 GiB
Max Download Size: 20 GiB
===========================================

Server starting...
Visit http://localhost:8080 in your browser
Press Ctrl+C to stop the server
```

Then open the server URL in your browser to:
- Browse directories
- Download files by clicking on them
- Upload files using the upload form at the bottom

## Security Features

### Path Traversal Prevention (CWE-22)

The server prevents directory traversal attacks:

```
❌ Blocked: http://localhost:8080/../../../etc/passwd
❌ Blocked: http://localhost:8080/folder/../../outside
❌ Blocked: http://localhost:8080/%2e%2e%2f (URL encoded)
✅ Allowed: http://localhost:8080/folder/file.txt
```

### File Size Limits

File size limits are **configurable** via command-line options:

- **Upload limit**: Configurable via `-us/--upload-size` (default: 4 GiB)
- **Download limit**: Configurable via `-ds/--download-size` (default: 4 GiB)

These limits protect against:
- Denial-of-service via extremely large uploads
- Memory exhaustion when reading files
- Disk space exhaustion

Example with custom limits:
```bash
# Allow 10 GiB uploads and 20 GiB downloads
./httpfileserver -us 10 -ds 20 /path/to/serve
```

### URL Encoding

All file names are properly URL-encoded in links to handle special characters safely.

## Project Structure

```
HttpFileServer/
├── CMakeLists.txt           # Build configuration
├── .gitignore               # Git ignore rules
├── README.md                # This file
├── include/
│   └── httpfileserver/
│       ├── command_line_parser.hpp
│       ├── security.hpp
│       ├── file_handler.hpp
│       ├── directory_browser.hpp
│       ├── request_router.hpp
│       └── http_server.hpp
├── src/
│   ├── main.cpp
│   ├── command_line_parser.cpp
│   ├── security.cpp
│   ├── file_handler.cpp
│   ├── directory_browser.cpp
│   ├── request_router.cpp
│   └── http_server.cpp
└── build/                   # Created during build
    └── httpfileserver       # Executable
```

## Dependencies

The project uses **cpp-httplib** (v0.15.3), a header-only C++ HTTP library:
- Automatically downloaded via CMake FetchContent
- MIT License (permissive)
- No manual installation required

## Educational Value

This project is designed for teaching modern C++ network programming:

1. **Clear Layer Separation**: Each module has a single responsibility
2. **Modern C++ Patterns**: Smart pointers, RAII, std::optional
3. **Security Awareness**: Real-world attack prevention (CWE-22)
4. **Cross-Platform**: Uses std::filesystem for portability
5. **Comprehensive Comments**: Educational docstrings and explanations
6. **Clean Code**: Following C++ Core Guidelines

## License

This is an educational project. Use as you see fit.

## Troubleshooting

### "Command not found" or "Permission denied"

```bash
# Make sure the executable has execute permissions
chmod +x build/httpfileserver
```

### "Address already in use"

Port 8080 (or your specified port) is occupied. Options:
1. Use a different port: `./httpfileserver -p 3000 /path/to/serve`
2. Kill the process using that port
3. Bind to localhost only if you have permission issues: `./httpfileserver -a 127.0.0.1`

### "Directory doesn't exist"

Ensure the directory path you're providing exists and is readable:

```bash
ls -la /path/to/serve
```

### Build errors

Ensure you have:
- C++17 compatible compiler
- CMake 3.15+
- Internet connection (for downloading cpp-httplib)

## Contributing

This is an educational project. Suggestions for improving code clarity or demonstrating additional modern C++ features are welcome.

## References

- [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/)
- [cpp-httplib](https://github.com/yhirose/cpp-httplib)
- [CWE-22: Path Traversal](https://cwe.mitre.org/data/definitions/22.html)
- [Modern CMake](https://cliutils.gitlab.io/modern-cmake/)
