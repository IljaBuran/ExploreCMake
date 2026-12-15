cmake_minimum_required(VERSION 3.21...4.4)
project (LearnCMake VERSION 0.1
                    DESCRIPTION "LearnCMake description"
                    LANGUAGES CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if (CMAKE_CXX_COMPILER_ID MATCHES "Clang" OR CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  set(CMAKE_CXX_STANDARD 26)
else()
  set(CMAKE_CXX_STANDARD 23)
endif()


if(MSVC AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL "19.52")
    add_compile_options(/Zc:cmath)
endif()

add_subdirectory(ThirdParty/Raylib)
add_subdirectory(Common)
add_subdirectory(MathLib)
add_subdirectory(App)
add_subdirectory(RadianceCascades)
