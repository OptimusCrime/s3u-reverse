#pragma once

// The image data file (stage 2 of docs/history/standalone_plan.md): what the program needs of the user's S3.EXE,
// written once from it (the import run) and read at every later start instead of S3.EXE: its headers, the
// variables that don't start at zero, the constant tables, the strings only tables point to (host/our_data.h,
// UsedRanges), and the checksum the game computes over its code at start (Win32::ChecksumModuleCode), so no
// code of S3.EXE is in the file. Written by host/host_mode.cpp (WriteImageDataIfAsked), read by
// src/host/host_main.cpp. The file is made on the user's machine from their copy and is never committed
// (ground rules).
//
// Layout: ImageDataHeader, then `ranges` times { ImageDataRange, bytes }.

#include <cstdint>

namespace s3re::host {

inline constexpr char kImageDataMagic[16] = "s3re image data";
inline constexpr std::uint32_t kImageDataVersion = 2;
// Its version changes with what it holds (a file of another version is made again from S3.EXE).
inline constexpr const wchar_t* kGameDataFileName = L"s3re_data64.dat";  // (other neighbours of the tables)

#pragma pack(push, 1)
struct ImageDataHeader {
    char magic[16];
    std::uint32_t version;
    char sha256[64];             // of the S3.EXE it was made from (lower-case hex)
    std::uint32_t codeStart;     // the code section's address
    std::uint32_t codeSize;      // its VirtualSize (ChecksumModuleCode's block size)
    std::uint64_t codeChecksum;  // ChecksumBlock(code, codeSize, 0, 0)
    std::uint32_t ranges;
    std::uint32_t contents;  // ContentsStamp (host/our_data.h)
};
#pragma pack(pop)

struct ImageDataRange {
    std::uint32_t address;  // absolute (S3.EXE at 0x400000)
    std::uint32_t bytes;
};

}  // namespace s3re::host
