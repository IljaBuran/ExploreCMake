option(RAYLIB_SHARED "Link Raylib Dynamically" OFF)

# CMAKE_CURRENT_SOURCE_DIR = the directory of this CMakeLists.txt
set(RAYLIB_DIR ${CMAKE_CURRENT_SOURCE_DIR})

if(RAYLIB_SHARED)
  add_library(Raylib SHARED IMPORTED GLOBAL)
  # makes RLAPI in raylib.h expand to __declspec(dllimport) on Windows
  target_compile_definitions(Raylib INTERFACE USE_LIBTYPE_SHARED)
else()
  add_library(Raylib STATIC IMPORTED GLOBAL)
endif()

if(WIN32)
  set(RAYLIB_LIB_DIR ${RAYLIB_DIR}/Lib/Win)

  if(RAYLIB_SHARED)
    set_target_properties(Raylib PROPERTIES
      IMPORTED_LOCATION ${RAYLIB_LIB_DIR}/raylib.dll      # runtime file
      IMPORTED_IMPLIB   ${RAYLIB_LIB_DIR}/raylibdll.lib   # what the linker sees
    )
  else()
    set_target_properties(Raylib PROPERTIES
      IMPORTED_LOCATION ${RAYLIB_LIB_DIR}/raylib.lib
    )
    # a static lib doesn't carry its dependencies, so we must name them
    target_link_libraries(Raylib INTERFACE winmm gdi32 opengl32)
  endif()

elseif(APPLE)
  set(RAYLIB_LIB_DIR ${RAYLIB_DIR}/Lib/Mac)

  if(RAYLIB_SHARED)
    set_target_properties(Raylib PROPERTIES
      IMPORTED_LOCATION ${RAYLIB_LIB_DIR}/libraylib.dylib
      # the install name baked into the dylib (see `otool -D`); CMake adds
      # Lib/Mac to the executable's build RPATH so @rpath resolves
      IMPORTED_SONAME   @rpath/libraylib.620.dylib
    )
  else()
    set_target_properties(Raylib PROPERTIES
      IMPORTED_LOCATION ${RAYLIB_LIB_DIR}/libraylib.a
    )
    # same set the dylib links against (`otool -L libraylib.dylib`)
    target_link_libraries(Raylib INTERFACE
      "-framework Cocoa"
      "-framework IOKit"
      "-framework CoreVideo"
      "-framework CoreAudio"
      "-framework QuartzCore"
      "-framework OpenGL"
    )
  endif()

else()
  message(FATAL_ERROR
    "No prebuilt raylib for ${CMAKE_SYSTEM_NAME}. Add one under ${RAYLIB_DIR}/Lib/")
endif()

target_include_directories(Raylib INTERFACE ${RAYLIB_DIR}/Include)

# A name with :: must be a target, so a typo fails at configure time
add_library(Raylib::Raylib ALIAS Raylib)
