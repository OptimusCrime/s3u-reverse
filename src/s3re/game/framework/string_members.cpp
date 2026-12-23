// Small game-class functions that only copy, set or destroy embedded MSVC 6.0
// std::string members (msvc6/string.h): compiler-generated destructors,
// assignment operators and setters with the string code inlined. The
// function survey filed them under std::string because they call nothing but
// string internals (the address in each name keeps them apart). Their classes
// come from their callers: Lobby::CSocketAddress (0x411980, 0x5ed590),
// CImageDescription (0x441740, 0x4499e0), Lobby::CGroupEntry and CGroupInfo
// (0x450ae0, 0x455170), the Watcom dictionaries' key and value pairs
// (0x4581a0, 0x459440, 0x499470, 0x49a070), CServerData (0x5e1b10),
// GameConfig (0x412130), CControl (0x4181f0) and CRunningSession (0x45f060).
//
// Destructors (void, thiscall): the inlined ~string of the member at the
// given offset (erase(), then _Tidy(true)), which is String_Destroy.
// Setters (void, thiscall, one argument): member = x, i.e. assign(x, 0, npos).
// Assignment operators (thiscall, return this): plain fields copied as
// dwords, then the string member assigned.
// Constructors:
//   0x005bb0b0  probably a wrapper of DirectPlay's DPSESSIONDESC2 (80 bytes,
//               copied as dwords; the session name at +0x30 is a char*), with
//               the name as a string at +0x50 (DirectX/netsession.cpp)
//   0x005b6790  DirectX::CDirectDrawDevice(GUID*, description, name): a GUID
//               (16 bytes, default GUID_NULL from 0x65c0b8) followed by the
//               description and name strings at +0x10 and +0x20
//   0x006161e0  Win32::CRegistryValueInfo(std::string name, value): vtable
//               0x65d984, name at +4, value at +0x14; the name is passed by
//               value and destroyed by the callee
// Allocator bytes (the first byte of each string, an empty allocator object)
// get whatever byte the original copies there, sometimes the low byte of an
// unrelated stack slot; we copy the same byte.

#include "game/framework/directdraw_device_layout.h"
#include "game/framework/framework_layout.h"
#include "game/framework/running_session.h"
#include "game/globals.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/socket_address.h"
#include "game/raw.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "watcom/skip_list_nodes.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

using msvc6::String;
namespace sd = msvc6::detail;

// DPSESSIONDESC2 (80 bytes) and a GUID (16 bytes), copied as dwords.
constexpr std::uint32_t kGuidDwords = 16 / 4;

namespace {

using framework::DirectDrawDevice;
using framework::CRegistryValueInfo;
using framework::CRunningSession;

void CopyDwords(void* to, const void* from, std::uint32_t count) {
    auto* t = static_cast<std::uint32_t*>(to);
    const auto* f = static_cast<const std::uint32_t*>(from);
    for (std::uint32_t i = 0; i < count; ++i) {
        t[i] = f[i];
    }
}

void AssignMember(String* member, const String* x) {
    msvc6::String_AssignSubstr(member, nullptr, x, 0, sd::Npos());
}

// member = string(text) through two temporaries, as 0x5b6790 does it:
// string(text), a copy of that, then the assignment.
void AssignTextViaTemporaries(String* member, const char* text) {
    String first{};
    msvc6::String_AssignChars(&first, nullptr, text, sd::Length(text));
    String second{};
    msvc6::String_AssignSubstr(&second, nullptr, &first, 0, 0xFFFFFFFFu);
    msvc6::String_AssignSubstr(member, nullptr, &second, 0, sd::Npos());
    msvc6::String_Tidy(&second, nullptr, 1);
    if (first.ptr != nullptr) {
        sd::Release(first.ptr);
    }
}

}  // namespace

using DestroyFn = void(__fastcall*)(void* self, void* edx);
using SetStringFn = void(__fastcall*)(void* self, void* edx, const String* x);

void __fastcall DestroyStringMember14_411980(s3re::game::lobby::SocketAddress* self, void* edx);
void __fastcall DestroyStringMember08_441740(s3re::game::lobby::ImageDescription* self, void* edx);
void __fastcall DestroyStringMember14_450ae0(s3re::game::lobby::GroupRecord* self, void* edx);
void __fastcall DestroyStringMember14_455170(s3re::game::lobby::GroupRecord* self, void* edx);
void __fastcall DestroyStringMember04_4581a0(s3re::watcom::StringKeyVal* self, void* edx);
void __fastcall DestroyStringMember04_459440(s3re::watcom::StringKeyVal* self, void* edx);
void __fastcall DestroyStringMember50_45f060(s3re::game::framework::CRunningSession* self, void* edx);
void __fastcall DestroyStringMember04_499470(s3re::watcom::StringKeyVal* self, void* edx);
void __fastcall DestroyStringMember04_49a070(s3re::watcom::StringKeyVal* self, void* edx);
void __fastcall DestroyStringMembers10And00_5e1b10(s3re::game::lobby::ServerData* self, void* edx);
void __fastcall SetStringMember14_412130(s3re::game::GameConfig* self, void* edx, const String* x);
void __fastcall SetStringMember10_4181f0(s3re::game::ui::CControl* self, void* edx, const String* x);
lobby::ImageDescription* __fastcall AssignTwoDwordsAndString_4499e0(lobby::ImageDescription* self, void* edx, lobby::ImageDescription* x);
s3re::game::framework::CRunningSession* __fastcall DirectX_CRunningSession_Assign(s3re::game::framework::CRunningSession* self, void* edx, const s3re::game::framework::CRunningSession* x);
s3re::game::lobby::SocketAddress* __fastcall LobbyRecord_Assign_5ed590(s3re::game::lobby::SocketAddress* self, void* edx, const s3re::game::lobby::SocketAddress* x);
s3re::game::framework::CRunningSession* __fastcall DirectX_CRunningSession_ConstructFromDescription(s3re::game::framework::CRunningSession* self, void* edx, const s3re::game::framework::SessionDescription* desc);
framework::DirectDrawDevice* __fastcall CDirectDrawDevice_Construct(s3re::game::framework::DirectDrawDevice* self, void* edx, const void* guid, const char* description,
                                             const char* name);
s3re::game::framework::CRegistryValueInfo* __fastcall CRegistryValueInfo_Construct(s3re::game::framework::CRegistryValueInfo* self, void* edx, String name, std::uint32_t value);

// ---------------------------------------------------------------------------
// Destructors
// ---------------------------------------------------------------------------

S3RE_HOOK(0x00411980, DestroyStringMember14_411980, decltype(&DestroyStringMember14_411980), Original_DestroyStringMember14_411980, DestroyStringMember14_411980);

// Purpose: Destructor of a lobby socket address (Lobby::CSocketAddress: its
// host name at +0x14; also run by exception cleanup).
void __fastcall DestroyStringMember14_411980(s3re::game::lobby::SocketAddress* self, void* /*edx*/) {
    msvc6::String_Destroy(&self->host, nullptr);
}

S3RE_HOOK(0x00441740, DestroyStringMember08_441740, decltype(&DestroyStringMember08_441740), Original_DestroyStringMember08_441740, DestroyStringMember08_441740);

// Purpose: Destructor of a lobby picture description (CImageDescription: its
// name at +0x08; the elements of WCValOrderedVector<CImageDescription>,
// 0x44e320 deletes one; also run by exception cleanup).
void __fastcall DestroyStringMember08_441740(s3re::game::lobby::ImageDescription* self, void* /*edx*/) {
    msvc6::String_Destroy(&self->name, nullptr);
}

S3RE_HOOK(0x00450ae0, DestroyStringMember14_450ae0, decltype(&DestroyStringMember14_450ae0), Original_DestroyStringMember14_450ae0, DestroyStringMember14_450ae0);

// Purpose: Destructor of a lobby group entry (Lobby::CGroupEntry: the host
// name of its address at +0x14; also run by exception cleanup).
void __fastcall DestroyStringMember14_450ae0(s3re::game::lobby::GroupRecord* self, void* /*edx*/) {
    msvc6::String_Destroy(&self->address->host, nullptr);
}

S3RE_HOOK(0x00455170, DestroyStringMember14_455170, decltype(&DestroyStringMember14_455170), Original_DestroyStringMember14_455170, DestroyStringMember14_455170);

// Purpose: Destructor of a lobby group info (Lobby::CGroupInfo: the host
// name of its address at +0x14; also run by exception cleanup).
void __fastcall DestroyStringMember14_455170(s3re::game::lobby::GroupRecord* self, void* /*edx*/) {
    msvc6::String_Destroy(&self->address->host, nullptr);
}

S3RE_HOOK(0x004581a0, DestroyStringMember04_4581a0, decltype(&DestroyStringMember04_4581a0), Original_DestroyStringMember04_4581a0, DestroyStringMember04_4581a0);

// Purpose: Destructor of a string dictionary's key and value pair (the
// string at +0x04); only reached from exception cleanup.
void __fastcall DestroyStringMember04_4581a0(s3re::watcom::StringKeyVal* self, void* /*edx*/) {
    msvc6::String_Destroy(&self->value, nullptr);
}

S3RE_HOOK(0x00459440, DestroyStringMember04_459440, decltype(&DestroyStringMember04_459440), Original_DestroyStringMember04_459440, DestroyStringMember04_459440);

// Purpose: Destructor of a lobby string dictionary's key and value pair (the
// string at +0x04; the skip list's node destructor 0x458ff0 calls it).
void __fastcall DestroyStringMember04_459440(s3re::watcom::StringKeyVal* self, void* /*edx*/) {
    msvc6::String_Destroy(&self->value, nullptr);
}

S3RE_HOOK(0x0045f060, DestroyStringMember50_45f060, decltype(&DestroyStringMember50_45f060), Original_DestroyStringMember50_45f060, DestroyStringMember50_45f060);

// Purpose: Destructor of a game object whose only member that needs cleaning
// up is a string at +0x50 (also run by exception cleanup); probably the
// session description (CRunningSession, whose only class-type member is its
// name at +0x50; Dirk\MenuNetThread.cpp handles network sessions).
void __fastcall DestroyStringMember50_45f060(CRunningSession* self, void* /*edx*/) {
    msvc6::String_Destroy(&self->name, nullptr);
}

S3RE_HOOK(0x00499470, DestroyStringMember04_499470, decltype(&DestroyStringMember04_499470), Original_DestroyStringMember04_499470, DestroyStringMember04_499470);

// Purpose: Destructor of a key and value pair (the string at +0x04), the
// team setup pair the game setup dialog inserts; only reached from
// exception cleanup.
void __fastcall DestroyStringMember04_499470(s3re::watcom::StringKeyVal* self, void* /*edx*/) {
    msvc6::String_Destroy(&self->value, nullptr);
}

S3RE_HOOK(0x0049a070, DestroyStringMember04_49a070, decltype(&DestroyStringMember04_49a070), Original_DestroyStringMember04_49a070, DestroyStringMember04_49a070);

// Purpose: Destructor of a menus' string dictionary's key and value pair
// (the string at +0x04; the skip list's node destructor 0x499d60 calls it).
void __fastcall DestroyStringMember04_49a070(s3re::watcom::StringKeyVal* self, void* /*edx*/) {
    msvc6::String_Destroy(&self->value, nullptr);
}

S3RE_HOOK(0x005e1b10, DestroyStringMembers10And00_5e1b10, decltype(&DestroyStringMembers10And00_5e1b10),
          Original_DestroyStringMembers10And00_5e1b10, DestroyStringMembers10And00_5e1b10);

// Purpose: Destructor of a lobby server record (CServerData /
// CLobbyServer: two strings, at +0x10, then +0).
void __fastcall DestroyStringMembers10And00_5e1b10(s3re::game::lobby::ServerData* self, void* /*edx*/) {
    msvc6::String_Destroy(&self->address, nullptr);
    msvc6::String_Destroy(&self->name, nullptr);
}

// ---------------------------------------------------------------------------
// Setters
// ---------------------------------------------------------------------------

S3RE_HOOK(0x00412130, SetStringMember14_412130, decltype(&SetStringMember14_412130), Original_SetStringMember14_412130,
          SetStringMember14_412130);

// Purpose: Sets the configuration's player name (GameConfig, string member
// at +0x14).
void __fastcall SetStringMember14_412130(s3re::game::GameConfig* self, void* /*edx*/, const String* x) {
    msvc6::String_AssignSubstr(&self->player_name, nullptr, x, 0, sd::Npos());
}

S3RE_HOOK(0x004181f0, SetStringMember10_4181f0, decltype(&SetStringMember10_4181f0), Original_SetStringMember10_4181f0,
          SetStringMember10_4181f0);

// Purpose: Sets a control's tooltip text (CControl, string member at
// +0x10).
void __fastcall SetStringMember10_4181f0(s3re::game::ui::CControl* self, void* /*edx*/, const String* x) {
    msvc6::String_AssignSubstr(&self->tooltip_text, nullptr, x, 0, sd::Npos());
}

// ---------------------------------------------------------------------------
// Assignment operators
// ---------------------------------------------------------------------------

using AssignFn = decltype(&AssignTwoDwordsAndString_4499e0);
S3RE_HOOK(0x004499e0, AssignTwoDwordsAndString_4499e0, AssignFn,
          Original_AssignTwoDwordsAndString_4499e0, AssignTwoDwordsAndString_4499e0);

// Purpose: Copies a lobby picture description (CImageDescription: two
// numbers and a string; operator=).
lobby::ImageDescription* __fastcall AssignTwoDwordsAndString_4499e0(lobby::ImageDescription* self, void* /*edx*/, lobby::ImageDescription* x) {
    self->id = x->id;
    self->second = x->second;
    AssignMember(&self->name, &x->name);
    return self;
}

S3RE_HOOK(0x005be000, DirectX_CRunningSession_Assign, decltype(&DirectX_CRunningSession_Assign), Original_DirectX_CRunningSession_Assign,
          DirectX_CRunningSession_Assign);

// Purpose: Copies a network session description (operator=): the 80-byte
// DirectPlay record and the session name string.
s3re::game::framework::CRunningSession* __fastcall DirectX_CRunningSession_Assign(CRunningSession* to, void* /*edx*/, const s3re::game::framework::CRunningSession* x) {
    const CRunningSession* const from = x;
    to->desc = from->desc;
    AssignMember(&to->name, &from->name);
    return to;
}

S3RE_HOOK(0x005ed590, LobbyRecord_Assign_5ed590, decltype(&LobbyRecord_Assign_5ed590), Original_LobbyRecord_Assign_5ed590,
          LobbyRecord_Assign_5ed590);

// Purpose: Copies a lobby socket address (Lobby::CSocketAddress::operator=;
// Dirk/Lobby.cpp): the sockaddr_in at +4 and the host name at +0x14, nothing
// when assigned to itself; the vtable stays.
s3re::game::lobby::SocketAddress* __fastcall LobbyRecord_Assign_5ed590(s3re::game::lobby::SocketAddress* self, void* /*edx*/, const s3re::game::lobby::SocketAddress* x) {
    if (self != x) {
        CopyDwords(&self->family, &x->family, 4);  // the sockaddr_in
        AssignMember(&self->host, &x->host);
    }
    return self;
}

// ---------------------------------------------------------------------------
// Constructors
// ---------------------------------------------------------------------------

using SessionDescConstructFn = decltype(&DirectX_CRunningSession_ConstructFromDescription);
S3RE_HOOK(0x005bb0b0, DirectX_CRunningSession_ConstructFromDescription, SessionDescConstructFn,
          Original_DirectX_CRunningSession_ConstructFromDescription, DirectX_CRunningSession_ConstructFromDescription);

// Purpose: Builds a network session description from a DirectPlay one
// (probably DPSESSIONDESC2): copies the record and keeps its session name as
// a string. Without a record, only the first field is set to 0.
s3re::game::framework::CRunningSession* __fastcall DirectX_CRunningSession_ConstructFromDescription(CRunningSession* session, void* /*edx*/, const s3re::game::framework::SessionDescription* desc) {
    const auto low = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(desc));
    String* name = &session->name;
    name->allocator = low;
    sd::Clear(name);
    if (desc == nullptr) {
        session->desc.size = 0;
        return session;
    }
    session->desc = *desc;
    const char* text = session->desc.name;
    if (text != nullptr) {
        String temporary{};
        temporary.allocator = low;
        msvc6::String_AssignChars(&temporary, nullptr, text, sd::Length(text));
        msvc6::String_AssignSubstr(name, nullptr, &temporary, 0, sd::Npos());
        if (temporary.ptr != nullptr) {
            sd::Release(temporary.ptr);
        }
    } else {
        const char* empty = texts::kEmpty;
        msvc6::String_AssignChars(name, nullptr, empty, sd::Length(empty));
    }
    return session;
}

using DirectDrawDeviceConstructFn = decltype(&CDirectDrawDevice_Construct);
S3RE_HOOK(0x005b6790, CDirectDrawDevice_Construct, DirectDrawDeviceConstructFn,
          Original_CDirectDrawDevice_Construct, CDirectDrawDevice_Construct);

// Purpose: Constructor of a DirectDraw device record (DirectX::CDirectDrawDevice,
// GUID, description and name), used when the game lists the display devices
// (CGameDrawer::EnumDevicesCallback): the GUID defaults to GUID_NULL, null
// names stay empty.
framework::DirectDrawDevice* __fastcall CDirectDrawDevice_Construct(s3re::game::framework::DirectDrawDevice* self, void* /*edx*/, const void* guid,
                                             const char* description, const char* name) {
    DirectDrawDevice* const device = self;
    CopyDwords(device->guid, &g_guidNull, kGuidDwords);
    String* a = &device->description;
    a->allocator = msvc6::AllocatorByteFrom(description);
    sd::Clear(a);
    if (description != nullptr) {
        AssignTextViaTemporaries(a, description);
    }
    String* b = &device->name;
    // The compiler reused the stack slot of `description` for &b, and takes
    // the allocator byte from there.
    b->allocator = msvc6::AllocatorByteFrom(b);
    sd::Clear(b);
    if (name != nullptr) {
        AssignTextViaTemporaries(b, name);
    }
    if (guid != nullptr) {
        CopyDwords(device->guid, guid, kGuidDwords);
    }
    return self;
}

using RegistryValueInfoConstructFn = decltype(&CRegistryValueInfo_Construct);
S3RE_HOOK(0x006161e0, CRegistryValueInfo_Construct, RegistryValueInfoConstructFn,
          Original_CRegistryValueInfo_Construct, CRegistryValueInfo_Construct);

// Purpose: Constructor of Win32::CRegistryValueInfo (a registry value's name
// and a number, probably its type or size), used when the game lists
// registry values.
s3re::game::framework::CRegistryValueInfo* __fastcall CRegistryValueInfo_Construct(CRegistryValueInfo* info, void* /*edx*/, String name,
                                              std::uint32_t value) {
    ::new (info) CRegistryValueInfo(name, value, static_cast<std::uint8_t>(value));
    // ~string of the by-value parameter (its fields are not cleared: the
    // parameter goes away with the stack frame).
    sd::Erase(&name, 0, sd::Npos());
    if (name.ptr != nullptr) {
        sd::Release(name.ptr);
    }
    return info;
}

framework::CRegistryValueInfo::CRegistryValueInfo(const String& valueName, std::uint32_t valueType,
                                                  std::uint8_t allocator) {
    S3RE_ORIGINAL_VTABLE(this, kCRegistryValueInfo);
    name.allocator = allocator;
    sd::Clear(&name);
    msvc6::String_AssignSubstr(&name, nullptr, &valueName, 0, 0xFFFFFFFFu);
    value = valueType;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

// The string member at `offset` of a test buffer, for the tests' generic
// per-offset comparisons.
String* StringAt(void* object, std::uint32_t offset) {
    return &RawAt<String>(object, offset);  // raw-ok: test buffers compared per member offset
}

const String* StringAt(const void* object, std::uint32_t offset) {
    return &RawAt<String>(object, offset);  // raw-ok: test buffers compared per member offset
}

constexpr std::uint32_t kObjectBytes = 0x60;
constexpr std::uint32_t kGuard = 16;

// Random texts for the tests (non-zero characters).
std::vector<std::string> MakeTexts(test::Context& ctx) {
    std::vector<std::string> texts;
    for (int i = 0; i < 16; ++i) {
        std::string text(ctx.rng().Below(i < 3 ? 3 : 70), 'x');
        for (char& c : text) {
            c = static_cast<char>(1 + ctx.rng().Below(255));
        }
        texts.push_back(text);
    }
    return texts;
}

// A side of a comparison: two objects (bytes, with guard bytes) and a loose
// string, all with string members made the same way on both sides.
struct Side {
    std::vector<std::uint8_t> a, b;
    String loose{};
};

// Fills the string at `offset` of both sides with the same text (shared with
// `shareWith` on that side when asked).
void MakeString(test::Context& ctx, String* x, String* y, const std::vector<std::string>& texts,
                const String* shareX, const String* shareY) {
    *x = String{};
    *y = String{};
    const std::uint8_t allocator = static_cast<std::uint8_t>(ctx.rng().Next32());
    x->allocator = y->allocator = allocator;
    if (ctx.rng().Chance(1, 6)) {
        return;  // empty, no buffer
    }
    if (shareX != nullptr && shareX->ptr != nullptr && ctx.rng().Chance(1, 3)) {
        msvc6::String_AssignSubstr(x, nullptr, shareX, 0, 0xFFFFFFFFu);
        msvc6::String_AssignSubstr(y, nullptr, shareY, 0, 0xFFFFFFFFu);
        return;
    }
    const std::string& text = texts[ctx.rng().Below(static_cast<std::uint32_t>(texts.size()))];
    msvc6::String_AssignChars(x, nullptr, text.c_str(), static_cast<std::uint32_t>(text.size()));
    msvc6::String_AssignChars(y, nullptr, text.c_str(), static_cast<std::uint32_t>(text.size()));
    if (x->ptr != nullptr && ctx.rng().Chance(1, 5)) {
        const std::uint8_t count = ctx.rng().Chance(1, 2) ? 0xFF : 0;  // frozen or not
        x->ptr[-1] = y->ptr[-1] = static_cast<char>(count);
    }
}

bool SameString(test::Context& ctx, const String* x, const String* y) {
    bool same = true;
    same &= S3RE_EXPECT_EQ(x->allocator, y->allocator);
    same &= S3RE_EXPECT_EQ(x->ptr == nullptr, y->ptr == nullptr);
    same &= S3RE_EXPECT_EQ(x->len, y->len);
    same &= S3RE_EXPECT_EQ(x->res, y->res);
    if (same && x->ptr != nullptr) {
        same &= S3RE_EXPECT_EQ(static_cast<std::uint8_t>(x->ptr[-1]), static_cast<std::uint8_t>(y->ptr[-1]));
        same &= S3RE_EXPECT_MEM_EQ(x->ptr, y->ptr, x->len + 1);
    }
    return same;
}

// Compares two objects: plain bytes outside the string members must be
// identical, the string members equal (their pointers differ by side), and
// the members' sharing with each other and with `loose` the same.
bool SameObjects(test::Context& ctx, const std::vector<std::uint8_t>& x, const std::vector<std::uint8_t>& y,
                 const std::vector<std::uint32_t>& strings) {
    bool same = true;
    std::vector<bool> isString(x.size(), false);
    for (std::uint32_t offset : strings) {
        for (std::uint32_t i = 0; i < sizeof(String); ++i) {
            isString[offset + i] = true;
        }
        same &= SameString(ctx, StringAt(x.data(), offset), StringAt(y.data(), offset));
    }
    for (std::size_t i = 0; i < x.size() && same; ++i) {
        if (!isString[i]) {
            same &= S3RE_EXPECT_EQ(x[i], y[i]);
        }
    }
    return same;
}

void ReleaseString(String* s) {
    if (s->ptr != nullptr) {
        msvc6::String_TidyFree(s, nullptr);
    }
}

// The functions of one side.
struct Members {
    DestroyFn destroy[10];
    SetStringFn set14, set10;
    AssignFn assign4499e0, assign5be000, assign5ed590;
    SessionDescConstructFn sessionDesc;
    DirectDrawDeviceConstructFn directDrawDevice;
    RegistryValueInfoConstructFn registryValueInfo;
};

constexpr std::uint32_t kDestroyOffsets[10] = {0x14, 0x08, 0x14, 0x14, 0x04, 0x04, 0x50, 0x04, 0x04, 0x10};

Members OriginalMembers() {
    return {{test::AnyFunction(Original_DestroyStringMember14_411980), test::AnyFunction(Original_DestroyStringMember08_441740),
             test::AnyFunction(Original_DestroyStringMember14_450ae0), test::AnyFunction(Original_DestroyStringMember14_455170),
             test::AnyFunction(Original_DestroyStringMember04_4581a0), test::AnyFunction(Original_DestroyStringMember04_459440),
             test::AnyFunction(Original_DestroyStringMember50_45f060), test::AnyFunction(Original_DestroyStringMember04_499470),
             test::AnyFunction(Original_DestroyStringMember04_49a070), test::AnyFunction(Original_DestroyStringMembers10And00_5e1b10)},
            test::AnyFunction(Original_SetStringMember14_412130),
            test::AnyFunction(Original_SetStringMember10_4181f0),
            Original_AssignTwoDwordsAndString_4499e0,
            test::AnyFunction(Original_DirectX_CRunningSession_Assign),
            test::AnyFunction(Original_LobbyRecord_Assign_5ed590),
            test::AnyFunction(Original_DirectX_CRunningSession_ConstructFromDescription),
            Original_CDirectDrawDevice_Construct,
            test::AnyFunction(Original_CRegistryValueInfo_Construct)};
}

Members OurMembers() {
    return {{test::AnyFunction(&DestroyStringMember14_411980), test::AnyFunction(&DestroyStringMember08_441740), test::AnyFunction(&DestroyStringMember14_450ae0),
             test::AnyFunction(&DestroyStringMember14_455170), test::AnyFunction(&DestroyStringMember04_4581a0), test::AnyFunction(&DestroyStringMember04_459440),
             test::AnyFunction(&DestroyStringMember50_45f060), test::AnyFunction(&DestroyStringMember04_499470), test::AnyFunction(&DestroyStringMember04_49a070),
             test::AnyFunction(&DestroyStringMembers10And00_5e1b10)},
            test::AnyFunction(&SetStringMember14_412130),
            test::AnyFunction(&SetStringMember10_4181f0),
            &AssignTwoDwordsAndString_4499e0,
            test::AnyFunction(&DirectX_CRunningSession_Assign),
            test::AnyFunction(&LobbyRecord_Assign_5ed590),
            test::AnyFunction(&DirectX_CRunningSession_ConstructFromDescription),
            &CDirectDrawDevice_Construct,
            test::AnyFunction(&CRegistryValueInfo_Construct)};
}

// A deliberately wrong setter: copies the text instead of sharing the buffer.
void __fastcall WrongSet14(void* self, void* /*edx*/, const String* x) {
    msvc6::String_AssignChars(StringAt(self, 0x14), nullptr, sd::CStr(x), x->len);
}

void CompareMembers(test::Context& ctx, const Members& candidate, int iterations) {
    const Members original = OriginalMembers();
    const std::vector<std::string> texts = MakeTexts(ctx);
    for (int iteration = 0; iteration < iterations; ++iteration) {
        const int op = static_cast<int>(ctx.rng().Below(16));
        // Two objects per side; random plain bytes, strings at the offsets
        // the operation uses.
        std::vector<std::uint8_t> a1(kObjectBytes + kGuard), b1, a2(kObjectBytes + kGuard), b2;
        ctx.rng().Fill(a1.data(), static_cast<std::uint32_t>(a1.size()));
        ctx.rng().Fill(a2.data(), static_cast<std::uint32_t>(a2.size()));
        b1 = a1;
        b2 = a2;
        std::vector<std::uint32_t> strings;
        if (op < 10) {
            strings = {kDestroyOffsets[op]};
            if (op == 9) {
                strings.push_back(0x00);
            }
        } else if (op == 10) {
            strings = {0x14};
        } else if (op == 11) {
            strings = {0x10};
        } else if (op == 12) {
            strings = {0x08};
        } else if (op == 13) {
            strings = {0x50};
        } else if (op == 14) {
            strings = {0x14};
        } else {
            strings = {0x50};  // the constructors build theirs from nothing
        }
        for (std::uint32_t offset : strings) {
            MakeString(ctx, StringAt(a2.data(), offset), StringAt(b2.data(), offset), texts, nullptr, nullptr);
            MakeString(ctx, StringAt(a1.data(), offset), StringAt(b1.data(), offset), texts,
                       StringAt(a2.data(), offset), StringAt(b2.data(), offset));
        }
        bool self = ctx.rng().Chance(1, 6);
        bool same = true;
        if (op < 10) {
            original.destroy[op](a1.data(), nullptr);
            candidate.destroy[op](b1.data(), nullptr);
            for (std::uint32_t offset : strings) {  // nothing to release afterwards
                *StringAt(a1.data(), offset) = *StringAt(b1.data(), offset) = String{};
            }
        } else if (op <= 11) {
            const std::uint32_t offset = strings[0];
            const String* xa = self ? StringAt(a1.data(), offset) : StringAt(a2.data(), offset);
            const String* xb = self ? StringAt(b1.data(), offset) : StringAt(b2.data(), offset);
            if (op == 10) {
                original.set14(a1.data(), nullptr, xa);
                candidate.set14(b1.data(), nullptr, xb);
            } else {
                original.set10(a1.data(), nullptr, xa);
                candidate.set10(b1.data(), nullptr, xb);
            }
        } else if (op <= 14) {
            const AssignFn fa = op == 12 ? original.assign4499e0 : op == 13 ? original.assign5be000
                                                                            : original.assign5ed590;
            const AssignFn fb = op == 12 ? candidate.assign4499e0 : op == 13 ? candidate.assign5be000
                                                                             : candidate.assign5ed590;
            void* ra = fa(reinterpret_cast<lobby::ImageDescription*>(a1.data()), nullptr, reinterpret_cast<lobby::ImageDescription*>(self ? a1.data() : a2.data()));
            void* rb = fb(reinterpret_cast<lobby::ImageDescription*>(b1.data()), nullptr, reinterpret_cast<lobby::ImageDescription*>(self ? b1.data() : b2.data()));
            same &= S3RE_EXPECT(ra == a1.data() && rb == b1.data());
        } else {
            // Constructors: build into fresh objects a1/b1 (their string
            // members start as garbage, as in raw memory).
            for (std::uint32_t offset : strings) {
                ReleaseString(StringAt(a1.data(), offset));
                ReleaseString(StringAt(b1.data(), offset));
            }
            const std::string& t1 = texts[ctx.rng().Below(static_cast<std::uint32_t>(texts.size()))];
            const std::string& t2 = texts[ctx.rng().Below(static_cast<std::uint32_t>(texts.size()))];
            const int which = static_cast<int>(ctx.rng().Below(3));
            if (which == 0) {
                // Session description: an 80-byte record with a name pointer.
                std::vector<std::uint8_t> desc(0x50);
                ctx.rng().Fill(desc.data(), 0x50);
                const char* name = ctx.rng().Chance(1, 4) ? nullptr : t1.c_str();
                reinterpret_cast<framework::SessionDescription*>(desc.data())->name = name;
                const void* d = ctx.rng().Chance(1, 8) ? nullptr : desc.data();
                // The low byte of the record pointer becomes the allocator byte.
                original.sessionDesc(reinterpret_cast<s3re::game::framework::CRunningSession*>(a1.data()), nullptr, test::AnyPointer(d));
                candidate.sessionDesc(reinterpret_cast<s3re::game::framework::CRunningSession*>(b1.data()), nullptr, test::AnyPointer(d));
                strings = {0x50};
            } else if (which == 1) {
                std::uint8_t guid[16];
                ctx.rng().Fill(guid, 16);
                const void* g = ctx.rng().Chance(1, 3) ? nullptr : guid;
                const char* first = ctx.rng().Chance(1, 4) ? nullptr : t1.c_str();
                const char* second = ctx.rng().Chance(1, 4) ? nullptr : t2.c_str();
                original.directDrawDevice(test::AnyPointer(a1.data()), nullptr, g, first, second);
                candidate.directDrawDevice(test::AnyPointer(b1.data()), nullptr, g, first, second);
                strings = {0x10, 0x20};
                // b's allocator byte is the low byte of its own address,
                // which differs between the two buffers: compare it apart.
                same &= S3RE_EXPECT_EQ(StringAt(a1.data(), 0x20)->allocator,
                                       static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(
                                           StringAt(a1.data(), 0x20))));
                same &= S3RE_EXPECT_EQ(StringAt(b1.data(), 0x20)->allocator,
                                       static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(
                                           StringAt(b1.data(), 0x20))));
                StringAt(a1.data(), 0x20)->allocator = StringAt(b1.data(), 0x20)->allocator = 0;
            } else {
                String na{}, nb{};
                MakeString(ctx, &na, &nb, texts, StringAt(a2.data(), 0x50), StringAt(b2.data(), 0x50));
                const std::uint32_t value = ctx.rng().Next32();
                original.registryValueInfo(reinterpret_cast<s3re::game::framework::CRegistryValueInfo*>(a1.data()), nullptr, na, value);
                candidate.registryValueInfo(reinterpret_cast<s3re::game::framework::CRegistryValueInfo*>(b1.data()), nullptr, nb, value);
                strings = {0x04};
            }
        }
        same &= SameObjects(ctx, a1, b1, strings);
        same &= SameObjects(ctx, a2, b2, op >= 15 ? std::vector<std::uint32_t>{0x50} : strings);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  iteration %d: op %d self=%d", iteration, op, self ? 1 : 0);
            return;
        }
        for (std::uint32_t offset : strings) {
            ReleaseString(StringAt(a1.data(), offset));
            ReleaseString(StringAt(b1.data(), offset));
        }
        for (std::uint32_t offset : (op >= 15 ? std::vector<std::uint32_t>{0x50} : strings)) {
            ReleaseString(StringAt(a2.data(), offset));
            ReleaseString(StringAt(b2.data(), offset));
        }
    }
}

}  // namespace

S3RE_TEST(StringMembers_MatchOriginal) {
    CompareMembers(ctx, OurMembers(), 20000);
}

S3RE_TEST(StringMembers_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Members wrong = OurMembers();
    wrong.set14 = &WrongSet14;
    CompareMembers(probe, wrong, 20000);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
