# FreeType (FreeType License, a BSD-like one): the shapes of the letters from the system's
# font files (src/platform/fonts_freetype.cpp; user decision 2026-12-25).

include(FetchContent)

enable_language(C)

foreach(part ZLIB BZIP2 PNG HARFBUZZ BROTLI HVF)
    set(FT_DISABLE_${part} ON)
endforeach()
set(SKIP_INSTALL_ALL ON)
FetchContent_Declare(freetype
    URL https://download.savannah.gnu.org/releases/freetype/freetype-2.15.0.tar.xz
        https://downloads.sourceforge.net/project/freetype/freetype2/2.15.0/freetype-2.15.0.tar.xz
    URL_HASH SHA256=93cd47eb719c325107f2d3cf087d06299e944c3b48a40b55537302304dea1dd5
    DOWNLOAD_EXTRACT_TIMESTAMP ON
    PATCH_COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_LIST_DIR}/freetype_rounding.cmake
    EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(freetype)
# Also in sources that were downloaded before the last change of that file.
execute_process(COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_LIST_DIR}/freetype_rounding.cmake
    WORKING_DIRECTORY ${freetype_SOURCE_DIR} COMMAND_ERROR_IS_FATAL ANY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/freetype_rounding.cmake)
