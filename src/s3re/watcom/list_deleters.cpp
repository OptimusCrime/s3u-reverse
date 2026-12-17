// WCValListBase<T, WCIsvSListBase<WCNIsvSLink<T>>, WCNIsvSLink<T>>::
// WCListDelete (vtable slot 1; Open Watcom's name): frees one link of a
// value list. thiscall (link) ret 4. A non-null link: the link's destructor
// (folded by the linker into DebugLog's bare `ret` 0x428720: T's destructor
// is empty), then the list's deallocator (+0x14; fastcall, ECX = the link,
// EDX = the link's size) or operator delete. EAX is not used by the callers
// (clearAndDestroy / the list's remove paths); it is left as the callee or
// the caller left it.
//   0x00429000 <MsgConsole>                    link 0x18
//   0x005dfe40 <LobbyClient::CStatusMessage>   link 0x10
//
// The original calls 0x428720 with the caller's saved EDI where DebugLog's
// format argument would be; DebugLog ignores what it can't format (our
// passthrough only formats pointers into S3.EXE's data), so the argument
// is not part of the behaviour. The emulator spec records these calls
// without arguments (Spec.debug_log_bare).

#include "game/call.h"
#include "game/debug_log.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {

namespace {

constexpr std::uintptr_t kLinkDestructor = 0x00428720;  // the empty destructor (folded with DebugLog)

#pragma pack(push, 1)
}  // namespace

struct ValListObject {
    std::uint32_t vtable;      // +0x00
    std::uint8_t unknown[16];  // +0x04 the intrusive list base's fields
    std::uint32_t deallocate;  // +0x14 the link deallocator (0: operator delete)
};

namespace {
#pragma pack(pop)
static_assert(sizeof(ValListObject) == 0x18);

using DeallocatorFn = void(__fastcall*)(void* link, std::uint32_t size);
// The empty destructor is DebugLog's bare `ret` (folded), so ours is
// called with the destructor's type.
using LinkDestructorFn = void(__fastcall*)(void* link, void* edx);

void DeleteLink(const ValListObject* list, void* link, std::uint32_t linkSize) {
    if (link == nullptr) {
        return;
    }
    S3RE_CALL_AS(kLinkDestructor, game::Hooked_DebugLog, LinkDestructorFn)(link, nullptr);
    if (list->deallocate != 0) {
        reinterpret_cast<DeallocatorFn>(list->deallocate)(link, linkSize);
        return;
    }
    msvc6::GameOperatorDelete(link);
}

}  // namespace

using ListDeleteFn = void(__fastcall*)(const ValListObject* self, void* edx, void* link);

// Purpose: Frees a link of the console message queue (MsgConsole list).
void __fastcall ValListDelete_429000(const ValListObject* self, void*, void* link) {
    DeleteLink(self, link, 0x18);
}

// Purpose: Frees a link of the lobby client's status message queue.
void __fastcall ValListDelete_5dfe40(const ValListObject* self, void*, void* link) {
    DeleteLink(self, link, 0x10);
}

S3RE_HOOK(0x00429000, ValListDelete_429000, decltype(&ValListDelete_429000), Original_ValListDelete_429000, ValListDelete_429000);
S3RE_HOOK(0x005dfe40, ValListDelete_5dfe40, decltype(&ValListDelete_5dfe40), Original_ValListDelete_5dfe40, ValListDelete_5dfe40);

#if S3RE_WITH_TESTS
// Tests: lists with a recording deallocator or none (then a block from
// operator new, freed by the function), links null or not. Compared: the
// deallocator's calls (link offset, size). (The link destructor is the
// harmless DebugLog passthrough; its call is checked by the emulator spec.)
namespace {

struct ListDeletePair {
    ListDeleteFn original;
    ListDeleteFn ours;
    std::uint32_t address;
};

// Function-local, so that the Original_ pointers are read after the hooks
// are installed.
const std::vector<ListDeletePair>& ListDeletePairs() {
    static const std::vector<ListDeletePair> table = {
        {Original_ValListDelete_429000, &ValListDelete_429000, 0x429000},
        {Original_ValListDelete_5dfe40, &ValListDelete_5dfe40, 0x5dfe40},
    };
    return table;
}

std::vector<std::uint32_t> g_deallocations;
std::uintptr_t g_linkBase = 0;
void __fastcall RecordDeallocate(void* link, std::uint32_t size) {
    g_deallocations.push_back(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(link) - g_linkBase));
    g_deallocations.push_back(size);
}

bool CompareListDelete(test::Context& ctx, const ListDeletePair& pair, int cases) {
    for (int i = 0; i < cases; ++i) {
        const bool withDeallocator = ctx.rng().Chance(1, 2);
        const bool null = ctx.rng().Chance(1, 6);
        auto run = [&](ListDeleteFn fn) {
            ValListObject list{};
            std::uint8_t fixedLink[0x20] = {};
            if (withDeallocator) {
                list.deallocate = reinterpret_cast<std::uint32_t>(&RecordDeallocate);
            }
            void* link = withDeallocator ? static_cast<void*>(fixedLink) : msvc6::GameOperatorNew(0x20);
            g_linkBase = reinterpret_cast<std::uintptr_t>(link);
            g_deallocations.clear();
            fn(&list, nullptr, null ? nullptr : link);
            if (null && !withDeallocator) {
                msvc6::GameOperatorDelete(link);
            }
            return g_deallocations;
        };
        const std::vector<std::uint32_t> a = run(pair.original);
        const std::vector<std::uint32_t> b = run(pair.ours);
        if (!S3RE_EXPECT(a == b)) {
            ctx.Fail(__FILE__, __LINE__, "  0x%x case %d: deallocator %d, null %d", pair.address, i, withDeallocator,
                     null);
            return false;
        }
    }
    return true;
}

// Wrong: the other list's link size.
void __fastcall WrongListDelete(const ValListObject* self, void*, void* link) {
    DeleteLink(self, link, 0x10);
}

}  // namespace

S3RE_TEST(WatcomValListDelete_MatchOriginal) {
    for (const ListDeletePair& pair : ListDeletePairs()) {
        if (!CompareListDelete(ctx, pair, 300)) {
            return;
        }
    }
}

S3RE_TEST(WatcomValListDelete_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareListDelete(probe, {Original_ValListDelete_429000, &WrongListDelete, 0x429000}, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
