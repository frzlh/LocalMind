cmake_minimum_required(VERSION 3.16)
project(LocalMind VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Qt6 查找
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Sql Network)
# Qt6 6.5+ PDF支持（可选）
find_package(Qt6 QUIET COMPONENTS Pdf)

# 输出目录
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# 头文件搜索路径
include_directories(
    ${CMAKE_SOURCE_DIR}/src
)

# 收集源文件
file(GLOB_RECURSE SOURCES
    src/model/*.cpp
    src/utils/*.cpp
    src/core/*.cpp
    src/storage/*.cpp
    src/parser/*.cpp
    src/scanner/*.cpp
    src/index/*.cpp
    src/ai/*.cpp
    src/ui/*.cpp
)

file(GLOB_RECURSE HEADERS
    src/model/*.h
    src/utils/*.h
    src/core/*.h
    src/storage/*.h
    src/parser/*.h
    src/scanner/*.h
    src/index/*.h
    src/ai/*.h
    src/ui/*.h
)

# 创建可执行文件
add_executable(LocalMind
    src/main.cpp
    ${SOURCES}
    ${HEADERS}
)

# 链接Qt库
target_link_libraries(LocalMind PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::Sql
    Qt6::Network
)

# 如果有PDF支持
if(Qt6Pdf_FOUND)
    target_link_libraries(LocalMind PRIVATE Qt6::Pdf)
    target_compile_definitions(LocalMind PRIVATE HAS_QT_PDF)
    message(STATUS "Qt PDF support: enabled")
else()
    message(STATUS "Qt PDF support: disabled (Qt6::Pdf not found)")
endif()

# Windows平台特定设置
if(WIN32)
    target_compile_definitions(LocalMind PRIVATE
        _CRT_SECURE_NO_WARNINGS
        WIN32_LEAN_AND_MEAN
        NOMINMAX
    )
    # Unicode
    target_compile_definitions(LocalMind PRIVATE UNICODE _UNICODE)
endif()

# 编译警告
if(MSVC)
    target_compile_options(LocalMind PRIVATE /W3 /utf-8)
else()
    target_compile_options(LocalMind PRIVATE -Wall -Wextra -Wpedantic)
endif()

# 安装
install(TARGETS LocalMind RUNTIME DESTINATION bin)

# 复制资源文件
file(COPY ${CMAKE_SOURCE_DIR}/config DESTINATION ${CMAKE_BINARY_DIR}/bin)
file(COPY ${CMAKE_SOURCE_DIR}/resources DESTINATION ${CMAKE_BINARY_DIR}/bin)

# 创建运行时目录
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/bin/database)
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/bin/logs)

message(STATUS "")
message(STATUS "=== LocalMind Build Configuration ===")
message(STATUS "  Version:     ${PROJECT_VERSION}")
message(STATUS "  C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "  Qt Version:  ${Qt6_VERSION}")
message(STATUS "  Source Files: ${CMAKE_CURRENT_SOURCE_DIR}/src")
message(STATUS "  Build Dir:   ${CMAKE_BINARY_DIR}")
message(STATUS "  PDF Support: ${Qt6Pdf_FOUND}")
message(STATUS "====================================")
