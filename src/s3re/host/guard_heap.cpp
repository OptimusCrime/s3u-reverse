// S3RE_GUARD_HEAP=1 (host/guard_heap.h): a tool of the 64-bit Windows build.

#include "host/guard_heap.h"

#if !defined(S3RE_PORTABLE)

#include <windows.h>

namespace s3re::host {

namespace {

class GuardHeap {
public:
    GuardHeap() {
        char value[4] = {};
        if (GetEnvironmentVariableA("S3RE_GUARD_HEAP", value, sizeof(value)) == 1 && value[0] == '1') {
            base_ = static_cast<std::uint8_t*>(VirtualAlloc(nullptr, kBytes, MEM_RESERVE, PAGE_NOACCESS));
        }
    }
    void* Allocate(std::uint32_t size) {
        if (base_ == nullptr) {
            return nullptr;
        }
        const std::uint32_t used = (size + kAlignment - 1) & ~(kAlignment - 1);
        const LONG64 pages = (used + kPage - 1) / kPage;
        const LONG64 first = InterlockedExchangeAdd64(&next_, (pages + 1) * kPage);
        if (first + (pages + 1) * kPage > kBytes) {
            return nullptr;
        }
        // (fresh pages are zero)
        if (VirtualAlloc(base_ + first, pages * kPage, MEM_COMMIT, PAGE_READWRITE) == nullptr) {
            return nullptr;
        }
        return base_ + first + pages * kPage - used;
    }
    bool Release(void* block) {
        auto* const byte = static_cast<std::uint8_t*>(block);
        if (base_ == nullptr || byte < base_ || byte >= base_ + kBytes) {
            return false;
        }
        MEMORY_BASIC_INFORMATION region;
        VirtualQuery(byte, &region, sizeof(region));
        if (region.State != MEM_COMMIT) {
            DebugBreak();  // freed twice
        }
        VirtualFree(region.BaseAddress, region.RegionSize, MEM_DECOMMIT);
        return true;
    }

private:
    static constexpr LONG64 kBytes = 1024 * 1024 * 1024;
    static constexpr std::uint32_t kPage = 4096;
    static constexpr std::uint32_t kAlignment = 8;
    std::uint8_t* base_ = nullptr;
    LONG64 next_ = 0;
};

GuardHeap& Guarded() {
    static GuardHeap s_guarded;
    return s_guarded;
}

}  // namespace

void* GuardedBlock(std::uint32_t size) { return Guarded().Allocate(size == 0 ? 1 : size); }
bool ReleaseGuardedBlock(void* block) { return Guarded().Release(block); }

}  // namespace s3re::host

#endif
