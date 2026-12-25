#pragma once

namespace s3re::log {

// Opens s3re.log in the same directory as the given module (our DLL).
void Open(void* module);
void Close();

// printf-style, timestamped, thread-safe; each line is flushed immediately so
// the log survives a crash of the game.
#ifdef __clang__  // (it compares the arguments with the format then: tools/portable_abi.py --long)
__attribute__((format(printf, 1, 2)))
#endif
void Write(const char* format, ...);

}  // namespace s3re::log

#define S3RE_LOG(...) ::s3re::log::Write(__VA_ARGS__)
