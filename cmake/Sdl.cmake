# SDL 3 (zlib licence): the portable program's window, input, picture and sound on every
# system (src/platform/platform_sdl.cpp; user decision 2026-12-25). Only what it uses is
# built, linked in statically.

include(FetchContent)

enable_language(C)

set(SDL_SHARED OFF)
set(SDL_STATIC ON)
set(SDL_TEST_LIBRARY OFF)
set(SDL_TESTS OFF)
set(SDL_EXAMPLES OFF)
set(SDL_INSTALL OFF)
foreach(part GPU CAMERA JOYSTICK HAPTIC HIDAPI SENSOR POWER TRAY VULKAN OPENGLES)
    set(SDL_${part} OFF)
endforeach()
if(NOT APPLE)  # (there the application asks for the game's folder, platform/folder_dialog_sdl.cpp)
    set(SDL_DIALOG OFF)
endif()
FetchContent_Declare(sdl
    URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz
    URL_HASH SHA256=60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427
    DOWNLOAD_EXTRACT_TIMESTAMP ON
    EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(sdl)
