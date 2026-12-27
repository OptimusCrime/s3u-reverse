#pragma once

// Texts and paths between the game (code page 1252, backslashes, letters of any case)
// and the system the portable program runs on.

#include <cstdint>
#include <filesystem>
#include <string>

namespace s3re::portable {

// Code page 1252 and Unicode (languages.cpp).
char32_t WideOf(char c);
std::string Utf8Of(const char* text);
std::string FromUtf8(const std::string& text);
bool SameLetters(const std::string& a, const std::string& b);  // whatever their case
std::u32string Capitals(const std::string& text);

// A path of the game's as the file system has it: an existing file is found
// whatever the case of its letters (files.cpp).
std::filesystem::path FileOf(const char* path);
std::string GamePath(const std::filesystem::path& path);

// How the system hands out a text: its length, or the size it needs (program.cpp).
std::uint32_t CopyOut(const std::string& text, char* buffer, std::uint32_t size);

// S3RE_PORTABLE_TRACE=1: files opened, waits, settings and the game's debug texts
// go into the log (program.cpp).
bool Tracing();

}  // namespace s3re::portable
