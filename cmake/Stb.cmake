# stb (Sean Barrett; public domain or MIT, at the user's choice), one C file for each purpose:
# stb_vorbis plays the GOG release's CD music (MUSIC/TrackNN.ogg) in place of GOG's _INMM.dll
# (src/host/cd_audio.cpp; user decision 2026-12-12), stb_image reads the lobby's banner, a PNG
# (src/s3re/game/ui/banner_picture.cpp). Compiled as C++ (the project enables only C++), like their users.

include(FetchContent)

FetchContent_Declare(stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG        21866938dc8288aec83f31bb02e655a0d3847cd7
)
FetchContent_MakeAvailable(stb)

foreach(part stb_vorbis stb_image)
    add_library(${part} STATIC ${CMAKE_CURRENT_LIST_DIR}/${part}_unit.cpp)
    target_include_directories(${part} SYSTEM PUBLIC ${stb_SOURCE_DIR})
    target_compile_options(${part} PRIVATE $<IF:$<CXX_COMPILER_ID:MSVC>,/W0,-w>)
endforeach()
target_compile_definitions(stb_vorbis PUBLIC STB_VORBIS_NO_PUSHDATA_API)
# Only PNG, only from memory.
target_compile_definitions(stb_image PRIVATE STBI_ONLY_PNG STBI_NO_STDIO STBI_NO_FAILURE_STRINGS)
