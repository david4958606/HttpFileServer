cmake_minimum_required(VERSION 3.15...3.25)

project(
    HttpFileServer
    VERSION 1.0.0
    DESCRIPTION "Educational HTTP file server demonstrating modern C++ network programming"
    LANGUAGES CXX
)

# Only do these if this is the main project, not if it's included through add_subdirectory
if(CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME)
    # Use -std=c++xx instead of -std=g++xx
    set(CMAKE_CXX_EXTENSIONS OFF)
    
    # Support folders in IDEs
    set_property(GLOBAL PROPERTY USE_FOLDERS ON)
    
    # Testing support
    include(CTest)
    enable_testing()
endif()

# Require C++20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Educational: Show compiler warnings clearly
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# FetchContent for cpp-httplib
include(FetchContent)

# cpp-httplib - Header-only HTTP library
FetchContent_Declare(
    httplib
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG v0.15.3
)
FetchContent_MakeAvailable(httplib)

# Library target for HttpFileServer components
add_library(httpfileserver_lib
    src/file_handler.cpp
    src/request_router.cpp
    src/http_server.cpp
    src/command_line_parser.cpp
    src/directory_browser.cpp
    src/security.cpp
)

target_include_directories(httpfileserver_lib 
    PUBLIC 
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_features(httpfileserver_lib PUBLIC cxx_std_17)
target_link_libraries(httpfileserver_lib PUBLIC httplib::httplib)

# Executable target
add_executable(httpfileserver src/main.cpp)
target_compile_features(httpfileserver PRIVATE cxx_std_17)
target_link_libraries(httpfileserver PRIVATE httpfileserver_lib)

# Installation rules
install(TARGETS httpfileserver DESTINATION bin)
install(DIRECTORY include/ DESTINATION include)
