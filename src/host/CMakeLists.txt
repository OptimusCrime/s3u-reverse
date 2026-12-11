# s3re_host.exe: runs the game from S3.EXE's image as data, with none of
# its code (docs/standalone_plan.md, stage 1). Linked at 0x100000, fixed,
# so that its section .s3img covers S3.EXE's range 0x400000..0x7ed000;
# without SafeSEH, because exception handlers registered by our code at
# original addresses (jumps in that range) must be accepted. Without the UAC
# part of the manifest, like S3.EXE (no manifest): Windows then treats the
# host as a legacy program and virtualizes its registry writes under HKLM
# (VirtualStore), which the game's settings key needs (with asInvoker the
# game's RegCreateKeyEx in Win32/Registry.cpp fails).
add_executable(s3re_host host_main.cpp)
target_link_libraries(s3re_host PRIVATE bcrypt)
target_compile_definitions(s3re_host PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX
    S3RE_DEFAULT_GAME_DIR=L"${S3RE_GAME_DIR}")
target_include_directories(s3re_host PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_compile_options(s3re_host PRIVATE /W4 /utf-8)
target_link_options(s3re_host PRIVATE /BASE:0x00100000 /FIXED /DYNAMICBASE:NO /SAFESEH:NO /MANIFESTUAC:NO)
add_dependencies(s3re_host s3re)
