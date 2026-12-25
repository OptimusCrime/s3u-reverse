#pragma once

// The image data file (stage 2 of docs/standalone_plan.md): what the host
// needs of the user's S3.EXE, written once from it (the import run) and
// read at every later start instead of S3.EXE. It holds S3.EXE's headers,
// every section but the code section (trailing zero bytes left out: the
// host zero-fills the range first), the few pieces of data that live in the
// code section (dinput.lib's mouse format, host::KeptCodeRanges), and the
// code checksum the game computes at start (Win32::ChecksumModuleCode over
// .text), so no code of S3.EXE is in the file. Written by s3re.dll in host
// mode (WriteImageData), read by s3re_host.exe; both include this header.
// The file is made on the user's machine from their copy and is never
// committed (ground rules).
//
// The direct build (s3re.exe) has a file of its own with the same layout,
// kGameDataFileName: instead of whole sections only what our program keeps
// of S3.EXE (variables that don't start at zero, constant tables, strings
// only tables point to; host/our_data.h, UsedRanges), and the headers.
//
// Layout: ImageDataHeader, then `ranges` times { ImageDataRange, bytes }.

#include "common/word_size.h"

#include <cstdint>

namespace s3re::host {

inline constexpr char kImageDataMagic[16] = "s3re image data";
inline constexpr std::uint32_t kImageDataVersion = 2;
inline constexpr const wchar_t* kImageDataFileName = L"s3re_image.dat";
// The direct build's file; its version changes with what it holds (a file
// of another version is made again from S3.EXE).
#if S3RE_64BIT()
inline constexpr const wchar_t* kGameDataFileName = L"s3re_data64.dat";  // (other neighbours of the tables)
#else
inline constexpr const wchar_t* kGameDataFileName = L"s3re_data.dat";
#endif

#pragma pack(push, 1)
struct ImageDataHeader {
    char magic[16];
    std::uint32_t version;
    char sha256[64];             // of the S3.EXE it was made from (lower-case hex)
    std::uint32_t codeStart;     // the code section's address
    std::uint32_t codeSize;      // its VirtualSize (ChecksumModuleCode's block size)
    std::uint64_t codeChecksum;  // ChecksumBlock(code, codeSize, 0, 0)
    std::uint32_t ranges;
    std::uint32_t contents;  // the direct build: ContentsStamp (host/our_data.h), otherwise 0
};
#pragma pack(pop)

struct ImageDataRange {
    std::uint32_t address;  // absolute (S3.EXE at 0x400000)
    std::uint32_t bytes;
};

}  // namespace s3re::host
