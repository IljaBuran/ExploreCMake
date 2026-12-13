add_library(Math STATIC 
            Source/Math.cpp 
            Include/Math.hpp)
target_include_directories(Math PUBLIC Include)
target_link_libraries(Math PUBLIC Common Raylib::Raylib)
