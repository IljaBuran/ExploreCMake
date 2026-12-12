option(RAYLIB_SHARED "Link Raylib Dynamically" OFF)

# CMAKE_CURRENT_SOURCE_DIR = the directory of this CMakeLists.txt
set(RAYLIB_DIR ${CMAKE_CURRENT_SOURCE_DIR})

if(RAYLIB_SHARED)
  add_library(Raylib SHARED IMPORTED GLOBAL)
  set_target_properties(Raylib PROPERTIES 
    IMPORTED_LOCATION ${RAYLIB_DIR}/Lib/raylib.dll
    IMPORTED_IMPLIB ${RAYLIB_DIR}/Lib/raylibdll.lib
  )
  # makes RLAPI in raylib.h expand to __declspec(dllimport)
  target_compile_definitions(Raylib INTERFACE USE_LIBTYPE_SHARED)
else()
  add_library(Raylib STATIC IMPORTED GLOBAL)
  set_target_properties(Raylib PROPERTIES 
    IMPORTED_LOCATION ${RAYLIB_DIR}/Lib/raylib.lib
  )
  target_link_libraries(Raylib INTERFACE winmm gdi32 opengl32)
endif()

target_include_directories(Raylib INTERFACE ${RAYLIB_DIR}/Include)

# A name with :: must be a target, so a typo fails at configure time
add_library(Raylib::Raylib ALIAS Raylib)
