# stb_vorbis (Sean Barrett; public domain or MIT, at the user's choice): an
# Ogg Vorbis decoder in one C file. The standalone host plays the GOG
# release's CD music (MUSIC/TrackNN.ogg) with it, in place of GOG's
# _INMM.dll (src/host/cd_audio.cpp; user decision 2026-12-12). Compiled
# as C++ (the project enables only C++), like its users.

include(FetchContent)

FetchContent_Declare(stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG        21866938dc8288aec83f31bb02e655a0d3847cd7
)
FetchContent_MakeAvailable(stb)

add_library(stb_vorbis STATIC ${CMAKE_CURRENT_LIST_DIR}/stb_vorbis_unit.cpp)
target_include_directories(stb_vorbis SYSTEM PUBLIC ${stb_SOURCE_DIR})
target_compile_definitions(stb_vorbis PUBLIC STB_VORBIS_NO_PUSHDATA_API)
target_compile_options(stb_vorbis PRIVATE $<IF:$<CXX_COMPILER_ID:MSVC>,/W0,-w>)
