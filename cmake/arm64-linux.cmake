# Toolchain file: the portable program for ARM64 Linux, built on an Intel computer with clang and
# Ubuntu's cross libraries (package g++-aarch64-linux-gnu) and run with qemu-aarch64
# (tools/wsl_build.sh --arm64). macOS runs on the same processors.
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)
set(CMAKE_C_COMPILER_TARGET aarch64-linux-gnu)
set(CMAKE_CXX_COMPILER_TARGET aarch64-linux-gnu)
set(CMAKE_FIND_ROOT_PATH /usr/aarch64-linux-gnu)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
# No X11 or Wayland libraries for ARM here: SDL with its dummy and offscreen drivers only.
set(SDL_UNIX_CONSOLE_BUILD ON)
# (pkg-config would find the Intel ones)
set(ENV{PKG_CONFIG_LIBDIR} /usr/aarch64-linux-gnu/lib/pkgconfig)
foreach(part X11 WAYLAND KMSDRM PULSEAUDIO PIPEWIRE ALSA JACK SNDIO DBUS IBUS LIBUDEV)
    set(SDL_${part} OFF)
endforeach()
