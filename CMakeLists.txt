cmake_minimum_required(VERSION 3.20)
project(vb_wario_player C)
set(CMAKE_C_STANDARD 11)

find_package(SDL2 REQUIRED)
find_package(OpenGL REQUIRED)

# Windows-only resource that sets the .exe icon (favicon.ico in the root).
set(APP_RESOURCES "")
if(WIN32)
    enable_language(RC)
    set(APP_RESOURCES app.rc)
endif()

add_executable(vb_wario_player
    src/main.c
    src/core.c
    src/renderer.c
    src/palette.c
    src/mapping.c
    src/gl.c
    src/overlay.c
    src/memory_watcher.c
    src/ui.c
    src/controls.c
    ${APP_RESOURCES}
)

target_include_directories(vb_wario_player PRIVATE src ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(vb_wario_player PRIVATE
    SDL2::SDL2main
    SDL2::SDL2
    OpenGL::GL
)

if(WIN32)
    target_link_libraries(vb_wario_player PRIVATE comdlg32)
    add_custom_command(TARGET vb_wario_player POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL2::SDL2>
            $<TARGET_FILE_DIR:vb_wario_player>
    )
endif()
