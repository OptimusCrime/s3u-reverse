# The direct build links the host's main into s3re.exe (src/s3re/CMakeLists.txt).
if(S3RE_DIRECT_CALLS)
    return()
endif()

# s3re_host.exe: runs the game from S3.EXE's image as data, with none of
# its code (docs/standalone_plan.md, stage 1). Linked at 0x100000, fixed,
# so that its section .s3img covers S3.EXE's range 0x400000..0x7ed000;
# without SafeSEH, because exception handlers registered by our code at
# original addresses (jumps in that range) must be accepted. Without the UAC
# part of the manifest, like S3.EXE (no manifest): Windows then treats the
# host as a legacy program and virtualizes its registry writes under HKLM
# (VirtualStore), which the game's settings key needs (with asInvoker the
# game's RegCreateKeyEx in Win32/Registry.cpp fails).
add_executable(s3re_host host_main.cpp cd_audio.cpp cd_audio.h cd_audio_tracks.h cd_audio_tracks_windows.cpp
    ../s3re/msvc6/system_c.cpp)
# winmm: the seven _INMM.dll imports that are plain winmm, and waveOut for
# the CD music (cd_audio.cpp, decoded by stb_vorbis).
target_link_libraries(s3re_host PRIVATE bcrypt winmm stb_vorbis)
target_compile_definitions(s3re_host PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX
    S3RE_DEFAULT_GAME_DIR=L"${S3RE_GAME_DIR}")
target_include_directories(s3re_host PRIVATE ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/src/s3re)
target_compile_options(s3re_host PRIVATE /W4 /utf-8)
target_link_options(s3re_host PRIVATE /BASE:0x00100000 /FIXED /DYNAMICBASE:NO /SAFESEH:NO /MANIFESTUAC:NO)
add_dependencies(s3re_host s3re)

# s3re_cdaudio_probe: one scenario of MCI cdaudio commands against GOG's
# _INMM.dll or our device (cd_audio.cpp), printing results and
# notifications for a line-by-line comparison.
add_executable(s3re_cdaudio_probe cd_audio_probe.cpp cd_audio.cpp cd_audio.h cd_audio_tracks.h cd_audio_tracks_windows.cpp
    ../s3re/msvc6/system_c.cpp)
target_link_libraries(s3re_cdaudio_probe PRIVATE winmm stb_vorbis)
target_compile_definitions(s3re_cdaudio_probe PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(s3re_cdaudio_probe PRIVATE ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/src/s3re)
target_compile_options(s3re_cdaudio_probe PRIVATE /W4 /utf-8)
