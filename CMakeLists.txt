cmake_minimum_required(VERSION 3.16)

# Project name and language
project(app LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Add executable
add_executable(app)

add_subdirectory(hardwareInterface)
add_subdirectory(hardwareInterface/linux/uart)
add_subdirectory(ProtocolInterface)

target_sources(app PRIVATE 
    main.cpp
)