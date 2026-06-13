cmake_minimum_required(VERSION 3.16)

project(LappycallDesktop VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Enable Qt's automatic build tools
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets WebSockets Network)

# Source files
set(SOURCES
    src/main.cpp
    src/widget.h
    src/widget.cpp
    src/websocket_server.h
    src/websocket_server.cpp
    src/json_parser.h
    src/json_parser.cpp
)

# Create a Windows GUI application (no command line window)
add_executable(LappycallDesktop WIN32 ${SOURCES})

# Link libraries
target_link_libraries(LappycallDesktop PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::WebSockets
    Qt6::Network
)

# Enable compiler warnings
if(MSVC)
    target_compile_options(LappycallDesktop PRIVATE /W4)
else()
    target_compile_options(LappycallDesktop PRIVATE -Wall -Wextra)
endif()
