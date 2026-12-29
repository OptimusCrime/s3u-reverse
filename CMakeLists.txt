cmake_minimum_required(VERSION 3.25)

project(s3re LANGUAGES C CXX)
if(WIN32)
    enable_language(ASM_MASM)
elseif(NOT S3RE_PORTABLE)
    message(FATAL_ERROR "Only the portable program builds here: cmake --preset linux or macos (docs/portable_plan.md)")
endif()

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4 AND NOT S3RE_DIRECT_CALLS)
    message(FATAL_ERROR
        "The injected build (s3re.dll) must be 32-bit (x86) to load into S3.EXE. "
        "Use the 'x86' configure preset (cmake --preset x86), or 'x64' for the "
        "64-bit s3re.exe.")
endif()

# A cache whose compiler options got lost builds without optimization and without exception handling, and says
# nothing (build/x64, found 2026-12-29).
if(WIN32 AND NOT CMAKE_CXX_FLAGS MATCHES "EHsc")
    message(FATAL_ERROR "No /EHsc in CMAKE_CXX_FLAGS (\"${CMAKE_CXX_FLAGS}\"): make the cache again with cmake --fresh --preset ...")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Link the C++ runtime statically so the DLL injected into the game does not
# depend on any runtime DLLs being installed on the system.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Compile the files of a target in parallel, one compiler per core (the
# Visual Studio generator runs one file at a time otherwise).
add_compile_options($<$<COMPILE_LANG_AND_ID:CXX,MSVC>:/MP>)

# `#if S3RE_64BIT()` without its header (src/common/word_size.h) is only a warning to
# Microsoft's compiler and would count as 0.
add_compile_options($<$<COMPILE_LANG_AND_ID:CXX,MSVC>:/we4067>)

# Launcher and DLL end up side by side in build/<preset>/bin/<Config>/.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

set(S3RE_GAME_DIR "${CMAKE_SOURCE_DIR}/Settlers3Ultimate" CACHE PATH
    "Default location of the original game installation (contains S3.EXE)")

# Clang's (or GCC's) checks built into everything, also SDL and FreeType (docs/portable_plan.md,
# "Linux"; on Windows tools/build_clang.py --check sets the options itself).
set(S3RE_CHECK "" CACHE STRING "undefined, address, alignment or thread; empty: none")
if(S3RE_CHECK)
    set(check_options_undefined -fsanitize=undefined,float-cast-overflow -fno-sanitize=vptr,function,alignment)
    set(check_options_address -fsanitize=address -fsanitize-recover=address -DS3RE_REPORT_LEAKS=1)
    set(check_options_alignment -fsanitize=alignment)
    set(check_options_thread -fsanitize=thread)
    if(NOT DEFINED check_options_${S3RE_CHECK})
        message(FATAL_ERROR "S3RE_CHECK: ${S3RE_CHECK} is none of undefined, address, alignment, thread")
    endif()
    add_compile_options(${check_options_${S3RE_CHECK}} -fno-omit-frame-pointer -g1)
    add_link_options(${check_options_${S3RE_CHECK}})
endif()

if(WIN32)
    include(cmake/Detours.cmake)
endif()
include(cmake/StbVorbis.cmake)
if(S3RE_PORTABLE)
    include(cmake/Sdl.cmake)
    include(cmake/FreeType.cmake)
endif()

if(CMAKE_SIZEOF_VOID_P EQUAL 4)
    add_subdirectory(src/launcher)
endif()
add_subdirectory(src/s3re)
if(NOT S3RE_PORTABLE)
    add_subdirectory(src/host)
endif()
