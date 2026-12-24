// The code section of S3.EXE as loaded (pristine_code.h). The PE headers at
// 0x400000 give .text's address and size; the copy takes the whole section
// (VirtualSize rounded up to the section alignment, so a read a little past
// VirtualSize, as ChecksumBlock's extra dword, stays in the copy).

#include "pristine_code.h"

#include "host/our_data.h"
#include "log.h"

#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace s3re::pristine {

namespace {

std::uintptr_t g_textStart = 0;
std::size_t g_textBytes = 0;
std::uint8_t* g_copy = nullptr;

std::uintptr_t g_storedStart = 0;
std::uint32_t g_storedSize = 0;
std::uint64_t g_storedChecksum = 0;
bool g_stored = false;

// "start size checksum" in hex, from the host (image data file).
bool ReadStoredChecksum() {
    char text[64] = {};
    const DWORD length = GetEnvironmentVariableA("S3RE_HOST_CODE_CHECKSUM", text, sizeof(text));
    if (length == 0 || length >= sizeof(text)) {
        return false;
    }
    unsigned start = 0;
    unsigned long long checksum = 0;
    if (sscanf_s(text, "%x %x %llx", &start, &g_storedSize, &checksum) != 3) {
        S3RE_LOG("pristine code: S3RE_HOST_CODE_CHECKSUM '%s' not understood", text);
        return false;
    }
    g_storedStart = host::ImageBase() + (start - 0x00400000);  // raw-ok: S3.EXE's base
    g_storedChecksum = checksum;
    return true;
}

}  // namespace

bool StoredChecksum(const void* data, std::uint32_t size, std::uint32_t seedXor, std::uint32_t seedSum,
                    std::uint64_t* checksum) {
    if (!g_stored || reinterpret_cast<std::uintptr_t>(data) != g_storedStart || size != g_storedSize ||
        seedXor != 0 || seedSum != 0) {
        return false;
    }
    *checksum = g_storedChecksum;
    return true;
}

void SnapshotGameCode() {
    if (ReadStoredChecksum()) {
        g_stored = true;
        S3RE_LOG("pristine code: from the image data file (checksum of .text %p..+%x)", reinterpret_cast<const void*>(g_storedStart),
                 g_storedSize);
        return;
    }
    // S3.EXE's image (in s3re_host.exe the host's copy, still with the
    // original code: the host fills it with int 3 after this snapshot).
    const auto* base = reinterpret_cast<const std::uint8_t*>(host::ImageBase());
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(base + dos->e_lfanew);
    const IMAGE_SECTION_HEADER* section = IMAGE_FIRST_SECTION(nt);
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++section) {
        if (std::memcmp(section->Name, ".text", 6) != 0) {
            continue;
        }
        const std::size_t alignment = nt->OptionalHeader.SectionAlignment;
        const std::size_t bytes = (section->Misc.VirtualSize + alignment - 1) / alignment * alignment;
        auto* copy = static_cast<std::uint8_t*>(VirtualAlloc(nullptr, bytes, MEM_COMMIT | MEM_RESERVE,
                                                             PAGE_READWRITE));
        if (copy == nullptr) {
            S3RE_LOG("pristine code: no memory for the copy of .text");
            return;
        }
        g_textStart = reinterpret_cast<std::uintptr_t>(base) + section->VirtualAddress;
        std::memcpy(copy, reinterpret_cast<const void*>(g_textStart), bytes);
        g_textBytes = bytes;
        g_copy = copy;
        return;
    }
    S3RE_LOG("pristine code: no .text section found");
}

const void* CodeView(const void* live, std::size_t bytes) {
    const auto address = reinterpret_cast<std::uintptr_t>(live);
    if (g_copy == nullptr || address < g_textStart || address - g_textStart > g_textBytes ||
        bytes > g_textBytes - (address - g_textStart)) {
        return live;
    }
    return g_copy + (address - g_textStart);
}

}  // namespace s3re::pristine
