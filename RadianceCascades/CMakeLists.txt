add_executable(RadianceCascades main.cpp)
target_link_libraries(RadianceCascades PRIVATE Common Raylib::Raylib)

# Shaders are loaded from the source tree at runtime, so you can edit them
# and press F5 in the running app to hot-reload without rebuilding.
target_compile_definitions(RadianceCascades PRIVATE
    SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/Shaders")

if(RAYLIB_SHARED AND WIN32)
    add_custom_command(TARGET RadianceCascades POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_RUNTIME_DLLS:RadianceCascades> $<TARGET_FILE_DIR:RadianceCascades>
        COMMAND_EXPAND_LISTS)
endif()
