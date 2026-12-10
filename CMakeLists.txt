cmake_minimum_required(VERSION 3.16...4.4)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project (LearnCMake VERSION 0.1
                    DESCRIPTION "LearnCMake description"
                    LANGUAGES CXX)

add_executable(name main.cpp)
target_include_directories(name PRIVATE Include)
