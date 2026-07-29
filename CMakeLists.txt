cmake_minimum_required(VERSION 3.10)

project(resrap_cpp VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include_directories(include)

set(SOURCE_FILES
    source/parser.cpp
    source/engine.cpp
    source/config.cpp
    source/main.cpp
)

add_executable(resrap_cpp ${SOURCE_FILES})

if(MSVC)
    target_compile_options(resrap_cpp PRIVATE /W4)
else()
    target_compile_options(resrap_cpp PRIVATE -Wall -Wextra -O2)
endif()