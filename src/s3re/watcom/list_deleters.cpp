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
#include "game/net/lobby_client_layout.h"
#include "game/ui/ui_message.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"
#include "watcom/value_slist.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {

using ListDeleteFn = std::uint32_t(__fastcall*)(IsvSList* self, void* edx, SLink* link);

// Purpose: Frees a link of the console message queue (MsgConsole list).
std::uint32_t __fastcall ValListDelete_429000(IsvSList* self, void*, SLink* link) {
    using List = WCValListBase<game::ui::Message>;
    return static_cast<List*>(self)->List::DestroyLink(link);
}

// Purpose: Frees a link of the lobby client's status message queue.
std::uint32_t __fastcall ValListDelete_5dfe40(IsvSList* self, void*, SLink* link) {
    using List = WCValListBase<game::lobby::StatusMessage>;
    return static_cast<List*>(self)->List::DestroyLink(link);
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
std::uint32_t __fastcall RecordDeallocate(SLink* link, std::uint32_t size) {
    g_deallocations.push_back(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(link) - g_linkBase));
    g_deallocations.push_back(size);
    return 0;
}

bool CompareListDelete(test::Context& ctx, const ListDeletePair& pair, int cases) {
    for (int i = 0; i < cases; ++i) {
        const bool withDeallocator = ctx.rng().Chance(1, 2);
        const bool null = ctx.rng().Chance(1, 6);
        auto run = [&](ListDeleteFn fn) {
            msvc6::ObjectBytes<IsvSList> list{};
            std::uint8_t fixedLink[0x20] = {};
            if (withDeallocator) {
                list->deallocator = &RecordDeallocate;
            }
            void* link = withDeallocator ? static_cast<void*>(fixedLink) : msvc6::GameOperatorNew(0x20);
            g_linkBase = reinterpret_cast<std::uintptr_t>(link);
            g_deallocations.clear();
            fn(list.get(), nullptr, null ? nullptr : static_cast<SLink*>(link));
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
std::uint32_t __fastcall WrongListDelete(IsvSList* self, void*, SLink* link) {
    return ValListDelete_5dfe40(self, nullptr, link);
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
