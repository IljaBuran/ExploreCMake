cmake_minimum_required(VERSION 3.21...4.4)
project (LearnCMake VERSION 0.1
                    DESCRIPTION "LearnCMake description"
                    LANGUAGES CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(ThirdParty/Raylib)
add_subdirectory(Common)
add_subdirectory(MathLib)
add_subdirectory(App)
