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
// Layout: ImageDataHeader, then `ranges` times { ImageDataRange, bytes }.

#include <cstdint>

namespace s3re::host {

inline constexpr char kImageDataMagic[16] = "s3re image data";
inline constexpr std::uint32_t kImageDataVersion = 1;
inline constexpr const wchar_t* kImageDataFileName = L"s3re_image.dat";

#pragma pack(push, 1)
struct ImageDataHeader {
    char magic[16];
    std::uint32_t version;
    char sha256[64];             // of the S3.EXE it was made from (lower-case hex)
    std::uint32_t codeStart;     // the code section's address
    std::uint32_t codeSize;      // its VirtualSize (ChecksumModuleCode's block size)
    std::uint64_t codeChecksum;  // ChecksumBlock(code, codeSize, 0, 0)
    std::uint32_t ranges;
};

struct ImageDataRange {
    std::uint32_t address;  // absolute (S3.EXE at 0x400000)
    std::uint32_t bytes;
};
#pragma pack(pop)

}  // namespace s3re::host
