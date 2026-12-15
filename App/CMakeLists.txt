add_executable(App main.cpp)
target_link_libraries(App PRIVATE Math Raylib::Raylib)

if(RAYLIB_SHARED AND WIN32)
    # copy raylib.dll next to App.exe after each build so it can start
    add_custom_command(TARGET App POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_RUNTIME_DLLS:App> $<TARGET_FILE_DIR:App>
        COMMAND_EXPAND_LISTS)
endif()
