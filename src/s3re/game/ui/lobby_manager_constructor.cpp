// The lobby manager's constructor (Menus::priv::CLobbyManager,
// Dirk\LobbyManager.cpp; r19-part2). Thiscall; field map in
// lobby_manager_members.cpp and re/ui_classes.md.
//
//   0x004506c0 CLobbyManager::CLobbyManager  (client) ret 4. EAX = this.
//              - +0x4 = client, +0x8 (suspended) = 0, +0xc (state) = 0;
//              - +0x10 the player name: an empty string (_Tidy(false) 0x402170);
//              - two local strings, each _Tidy(false) and then assigned ""
//                (0x7a7868) through two temporaries (string(const char*)
//                0x407a50, the substring copy 0x4078a0, assign 0x401d60,
//                both temporaries _Tidy(true));
//              - a local Lobby::CGroupEntry (0x5e3aa0);
//              - +0x20 the lobby group: CGroup_full 0x5da8a0 (1, 0, &second,
//                &first, 0, &entry, 0, 0);
//              - the entry's host string (+0x14) and the two locals destroyed
//                inline (erase(0, npos) 0x407b10, _Tidy(true));
//              - default CGroups (0x5da750) +0x13c, +0x258, +0x374, +0x490,
//                +0x5ac; +0x6c8 a WCValSortedVector<CGroup> (base 0x458500
//                (10, 5), vtable 0x65707c), +0x6e4 = 0; CGroup +0x6e8;
//                +0x804 another WCValSortedVector<CGroup>; CGroups +0x824,
//                +0x940, +0xa5c, +0xb7c, +0xc98;
//              - +0xdb4 an empty string (_Tidy(false));
//              - +0xdc4 WCValOrderedVector<CChatMessage> (0x44ce90 (10, 5),
//                vtable 0x657144), +0xde0 = 0; +0xde4 WCValSortedVector<
//                unsigned> (0x44ce10 (10, 5), vtable 0x6571b8), +0xe00 = -1;
//                +0xe04 WCValSkipListDict<unsigned, String> (base 0x458030
//                (3, 8, 0), its key string +0xe80 0x523540, vtable 0x65719c);
//                +0xe90 WCValSkipListDict<unsigned, WCValOrderedVector<
//                String>> (0x457c10 (3, 8)); +0xf28 = -1;
//              - the vtable 0x657194.
//
// Differences from the original (docs/todo/known-differences.md):
// - The allocator bytes of the two member strings (+0x10, +0xdb4) and of
//   the locals are uninitialized bytes of the original's frame ([esp+3],
//   [esp+0xe], [esp+0xf]); ours stores 0. The member strings' allocator
//   byte is never read (MSVC 6's allocator is empty), so this cannot be
//   observed (docs/reimplementation_notes.md, uninitialized stack data).
// - Unwinding: the original's EH map (0x637814, states 0..0x22) destroys
//   the constructed members when a member constructor throws (only an
//   allocation failure could); ours does not mirror that path, as for
//   CLobbyManager::Start.

#include "game/net/lobby_client_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/call.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "test/difftest.h"
#include "watcom/vector_lifetime.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// The functions called here.
namespace s3re::game {
s3re::msvc6::String* __fastcall String_EmptyHighByteAllocator(s3re::msvc6::String* self, void*);  // 0x523540
}  // namespace s3re::game
namespace s3re::msvc6 {
struct String;
}  // namespace s3re::msvc6
namespace s3re::watcom {
struct SkipNonTempBase;
s3re::watcom::SkipListDict<s3re::watcom::VectorBase>* __fastcall SkipDictConstructor_457c10(s3re::watcom::SkipListDict<s3re::watcom::VectorBase>* self, void*, std::uint32_t a, std::uint32_t b);  // 0x457c10
s3re::watcom::SkipNonTempBase* __fastcall SkipListConstructor_458030(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t a, std::uint32_t b, std::uint32_t c);  // 0x458030
}  // namespace s3re::watcom

namespace s3re::game::ui {

namespace {

namespace ctor {
// Fields (re/ui_classes.md).

constexpr std::uint32_t kVectorGrow = 10;       // the vectors' (10, 5)
constexpr std::uint32_t kVectorSecond = 5;
constexpr std::uint32_t kSkipListLevels = 3;    // the skip lists' (3, 8)
constexpr std::uint32_t kSkipListSecond = 8;
constexpr std::uint32_t kLobbyGroupId = 1;      // CGroup_full's first argument
constexpr std::uint32_t kAllChars = 0xffffffffu;  // the substring copy's length -1

// Callees.
S3RE_CODE_CONSTANT std::uint32_t kStringTidy = S3RE_CODE(0x00402170, String_Tidy);        // std::string::_Tidy(bool)
S3RE_CODE_CONSTANT std::uint32_t kStringFromCString = S3RE_CODE(0x00407a50, String_FromText);  // std::string(const char*, const allocator&)
S3RE_CODE_CONSTANT std::uint32_t kStringSubstr = S3RE_CODE(0x004078a0, String_FromSubstr);      // std::string(const string&, pos, n, const allocator&)
S3RE_CODE_CONSTANT std::uint32_t kStringAssign = S3RE_CODE(0x00401d60, String_AssignSubstr);      // std::string::assign(const string&, pos, n)
S3RE_CODE_CONSTANT std::uint32_t kStringErase = S3RE_CODE(0x00407b10, String_Erase);       // std::string::erase(pos, n)
S3RE_CODE_CONSTANT std::uint32_t kEntryConstruct = S3RE_CODE(0x005e3aa0, Lobby_CGroupEntry_Construct);    // Lobby::CGroupEntry::CGroupEntry
S3RE_CODE_CONSTANT std::uint32_t kGroupFull = S3RE_CODE(0x005da8a0, LobbyClient_CGroup_ConstructFull);         // LobbyClient::CGroup::CGroup_full (8 arguments)
S3RE_CODE_CONSTANT std::uint32_t kGroupConstruct = S3RE_CODE(0x005da750, LobbyClient_CGroup_Construct);    // LobbyClient::CGroup::CGroup()
S3RE_CODE_CONSTANT std::uint32_t kUIntVectorBase = S3RE_CODE(0x0044ce10, VectorConstructor_44ce10);    // WCVectorBase<unsigned>(10, 5)
S3RE_CODE_CONSTANT std::uint32_t kSkipListBase = S3RE_CODE(0x00458030, SkipListConstructor_458030);      // WCSkipListBase<KeyVal<unsigned, String>>(3, 8, 0)
S3RE_CODE_CONSTANT std::uint32_t kStringEmpty = S3RE_CODE(0x00523540, String_EmptyHighByteAllocator);       // std::string::string_empty
S3RE_CODE_CONSTANT std::uint32_t kTextListsConstruct = S3RE_CODE(0x00457c10, SkipDictConstructor_457c10);  // WCValSkipListDict<unsigned, WCValOrderedVector<String>>(3, 8)

}  // namespace ctor

template <typename... Args>
std::uint32_t CallThis(std::uint32_t address, std::uintptr_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, Args...);
    return reinterpret_cast<Fn>(address)(self, nullptr, args...);
}

std::uintptr_t Address(const void* p) { return reinterpret_cast<std::uintptr_t>(p); }

// An empty string member or local (_Tidy(false)); the allocator byte is an
// uninitialized frame byte in the original (see the header).
void TidyEmpty(msvc6::String* string) {
    string->allocator = 0;
    string->Tidy(0u);
}

// 0x45071e..0x450793 / 0x4507b2..0x450827: `target` = "" through two
// temporaries (from the C string, then a substring copy).
void AssignEmptyThroughTemporaries(msvc6::String* target, std::uint8_t* firstAllocator,
                                   std::uint8_t* secondAllocator) {
    msvc6::String fromText;
    msvc6::String copy;
    const msvc6::String* const built = fromText.FromText(texts::kEmpty.c_str(), firstAllocator);
    const msvc6::String* const copied =
        copy.FromSubstr(built, 0u, static_cast<std::uint32_t>(ctor::kAllChars), secondAllocator);
    target->AssignSubstr(copied, 0,
                         g_stringNpos.get());
    copy.Tidy(1u);
    fromText.Tidy(1u);
}

// An inlined destructor of a local string: erase(0, npos), _Tidy(true).
void DestroyString(msvc6::String* string) {
    string->Erase(0u, g_stringNpos.get());
    string->Tidy(1u);
}

// A Watcom vector: its base constructor (10, 5), then its vtable.
template <typename Vector>
void ConstructVector(Vector* vector, std::uint32_t base, std::uint32_t vtable) {
    CallThis(base, Address(vector), ctor::kVectorGrow, ctor::kVectorSecond);
    vector->vtable = vtable;
}

}  // namespace

// Purpose: Builds the lobby manager (the state of the lobby screens: the
// client, the groups of each lobby state, the chat messages and the
// selection lists), empty.
CLobbyManager* __fastcall CLobbyManager_Construct(CLobbyManager* self, void*, lobby::LobbyClient* client) {
    msvc6::ConstructKeepingVtableWordOnThrow(self, [&] { ::new (self) CLobbyManager(client); });
    return self;
}

}  // namespace s3re::game::ui

namespace s3re::game {
using namespace ui;  // (the helpers above)

CLobbyManager::CLobbyManager(lobby::LobbyClient* client_) {
    S3RE_ORIGINAL_VTABLE(this, kCLobbyManager);  // the original stores it last
    client = client_;
    suspended = 0;
    state = 0;
    TidyEmpty(&player_name);

    // 0x450705..0x450827: two local strings, both "".
    std::uint8_t allocatorE = 0;  // the original's [esp+0xe] and [esp+0xf]: uninitialized frame bytes
    std::uint8_t allocatorF = 0;
    msvc6::String first;
    TidyEmpty(&first);
    AssignEmptyThroughTemporaries(&first, &allocatorF, &allocatorE);
    msvc6::String second;
    TidyEmpty(&second);
    AssignEmptyThroughTemporaries(&second, &allocatorE, &allocatorF);

    // 0x45082c..0x450859: the lobby group from a default entry.
    lobby::GroupRecord entry;
    const lobby::GroupRecord* const builtEntry = entry.ConstructEntry();
    lobby_group->ConstructFull(ctor::kLobbyGroupId, 0, &second, &first, 0, builtEntry, 0, 0);
    // 0x45085e..0x4508e4: the entry's host string and the locals destroyed.
    DestroyString(&entry.address->host);
    DestroyString(&second);
    DestroyString(&first);

    // 0x4508e9..0x4509f1: the groups and the two group vectors.
    for (lobby::Group* group : {group13c.get(), group258.get(), group374.get(),
                                chat_group.get(), group5ac.get()}) {
        group->Construct();
    }
    watcom::ConstructVectorOf<watcom::WCValSortedVector<lobby::Group>>(&zone_groups, ctor::kVectorGrow, ctor::kVectorSecond);
    option_mask = 0;
    game_group->Construct();
    watcom::ConstructVectorOf<watcom::WCValSortedVector<lobby::Group>>(&game_groups, ctor::kVectorGrow, ctor::kVectorSecond);
    for (lobby::Group* group : {group824.get(), group940.get(), group_a5c.get(),
                                saved_group_b7c.get(), last_chat_group.get()}) {
        group->Construct();
    }

    // 0x4509f6..0x450aa9: the text, the chat messages, the entry lists.
    TidyEmpty(&last_chat_password);
    watcom::ConstructVectorOf<watcom::WCValOrderedVector<lobby::ChatMessage>>(&chat_messages, ctor::kVectorGrow, ctor::kVectorSecond);
    language = 0;
    ConstructVector(&entries, ctor::kUIntVectorBase, vtables::kWCValSortedVector_uint);
    selected_index = -1;
    S3RE_CALL(ctor::kSkipListBase, watcom::SkipListConstructor_458030)(&texts, nullptr, static_cast<std::uint32_t>(ctor::kSkipListLevels), static_cast<std::uint32_t>(ctor::kSkipListSecond), 0u);
    S3RE_CALL(ctor::kStringEmpty, String_EmptyHighByteAllocator)(&texts.lookup_value, nullptr);
    texts.vtable = vtables::kWCValSkipListDict_UIntString;
    S3RE_CALL(ctor::kTextListsConstruct, watcom::SkipDictConstructor_457c10)(
        &text_lists, nullptr, static_cast<std::uint32_t>(ctor::kSkipListLevels),
        static_cast<std::uint32_t>(ctor::kSkipListSecond));
    selected_key = -1;
}

}  // namespace s3re::game

namespace s3re::game::ui {

S3RE_HOOK(0x004506c0, CLobbyManager_Construct, decltype(&CLobbyManager_Construct), Original_CLobbyManager_Construct,
          CLobbyManager_Construct);

#if S3RE_WITH_TESTS
// ---- tests

namespace {

namespace ctor {
constexpr std::int32_t kPlayerName = 0x10;      // std::string
constexpr std::int32_t kText = 0xdb4;           // std::string
constexpr std::int32_t kSelectedKey = 0xf28;
}  // namespace ctor

using ConstructFn = std::uintptr_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t client);

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: lobby manager fields, see the header
    return *reinterpret_cast<T*>(self + offset);
}

using kit::kThis;

// The two member strings' allocator bytes (uninitialized frame bytes in the
// original): cleared after both runs.
void ClearAllocatorBytes(std::uintptr_t base) {
    *reinterpret_cast<std::uint8_t*>(base + kThis + ctor::kPlayerName) = 0;  // raw-ok: test buffer
    *reinterpret_cast<std::uint8_t*>(base + kThis + ctor::kText) = 0;        // raw-ok: test buffer
}

void NoSetup(test::Rng&, std::uint8_t*) {}

// operator new's blocks (the vectors' and the dictionaries' first nodes),
// the same in both runs.
alignas(16) std::uint8_t g_arena[0x10000];
std::uint32_t g_arenaUsed = 0;

std::uint32_t ConstructEffect(const kit::Call& call, const std::uint32_t* raw) {
    if (call.callee == 0x0061efb9 && g_arenaUsed + raw[0] <= sizeof(g_arena)) {
        const auto block = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_arena + g_arenaUsed));
        g_arenaUsed += (raw[0] + 15) & ~15u;
        return block;
    }
    return (call.callee * 2654435761u) ^ call.self ^ 0x10u;
}

int CompareConstruct(test::Context& ctx, ConstructFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<ctor::kStringTidy, 1>()
        .ThisOut<ctor::kStringFromCString, 2>()
        .ThisOut<ctor::kStringSubstr, 4>()
        .ThisOut<ctor::kStringAssign, 3>()
        .This<ctor::kStringErase, 2>()
        .This<ctor::kEntryConstruct, 0>()
        .This<ctor::kGroupFull, 8>()
        .This<ctor::kGroupConstruct, 0>()
        .This<ctor::kUIntVectorBase, 2>()
        .This<ctor::kSkipListBase, 3>()
        .This<ctor::kStringEmpty, 0>()
        .This<ctor::kTextListsConstruct, 2>()
        .Cdecl<0x0061efb9, 1>();  // operator new
    auto run = [](ConstructFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t client = r.Next32();
            g_arenaUsed = 0;
            const std::uintptr_t result = fn(base + kThis, nullptr, client);
            ClearAllocatorBytes(base);
            return static_cast<std::uint32_t>(result);
        };
    };
    return kit::Compare(ctx, "Construct", cases, NoSetup, run(reinterpret_cast<ConstructFn>(Original_CLobbyManager_Construct)), run(ours), 0xffffffffu, &ConstructEffect) ? 0
                                                                                                            : 1;
}

// Wrong: leaves the selected key unset.
std::uintptr_t __fastcall WrongConstruct(std::uintptr_t self, void* edx, std::uint32_t client) {
    const std::uint32_t key = Field<std::uint32_t>(self, ctor::kSelectedKey);
    reinterpret_cast<ConstructFn>(&CLobbyManager_Construct)(self, edx, client);
    Field<std::uint32_t>(self, ctor::kSelectedKey) = key;
    return self;
}

}  // namespace

S3RE_TEST(LobbyManagerConstruct_MatchOriginal) {
    CompareConstruct(ctx, reinterpret_cast<ConstructFn>(&CLobbyManager_Construct), 300);
}

S3RE_TEST(LobbyManagerConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareConstruct(probe, &WrongConstruct, 30) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
