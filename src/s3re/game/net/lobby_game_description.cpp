// Menus::priv::CLMGameDescription, the lobby message that describes a game
// on offer (Dirk\LobbyManager.cpp; lobbydialogs-r15). A Lobby::CLMGeneric
// (Dirk\protocol.cpp) with its own vtable 0x65718c:
//   CLMGameDescription(name, a, b, c) (0x004504e0): thiscall ret 0x10:
//     CLMGeneric(id 0) (0x601e80), the vtable, then AppendDword a, b,
//     c & 0xff (a byte argument), AppendString name; an exception while
//     appending destroys the CLMGeneric on the way out (as in
//     lobby_messages.cpp). EAX = this.
//   CLMGameDescription(data, size) (0x00450560): thiscall ret 8:
//     CLMGeneric(data, size, 0) (0x601ef0), the vtable. EAX = this.
//   GetName(result) (0x00450590, lobbydialogs-r16): thiscall ret 4, hidden
//     result string: a local string read by CLMGeneric::ReadString
//     (0x602af0) at cursor 12 (behind the three dwords), *result a copy
//     (its allocator byte the low byte of its address, as the original's
//     inlined constructor leaves it), the local destroyed (erase, free).
//     The same code as the protocol text getters (lobby_message_fields.cpp,
//     e.g. CLMChatMessage2::GetText 0x5e2b50). EAX = result.
// (Argument names a, b, c: what the lobby manager passes is not yet known.)

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/string.h"

#include <cstdint>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
}  // namespace s3re::game

namespace s3re::game {

s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGeneric_Construct(s3re::game::framework::CLMGeneric* self, void* edx, std::uint32_t id);
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGeneric_ConstructFromData(s3re::game::framework::CLMGeneric* self, void* edx, const void* data,
                                                            std::uint32_t size, std::int32_t maxSize);
void __fastcall Lobby_CLMGeneric_Destroy(s3re::game::framework::CLMGeneric* self, void* edx);

namespace {

using msvc6::String;

constexpr std::uint32_t kGameDescriptionId = 0;
constexpr std::int32_t kNameCursor = 12;            // behind the three dwords
constexpr std::uint32_t kStringAll = 0xFFFFFFFF;    // the -1 the copy passes as length

void AppendDword(framework::CLMGeneric* self, std::uint32_t value) {
    (self)->WriteDword(value);
}

void AppendString(framework::CLMGeneric* self, const String* text) {
    (self)->WriteString(text);
}

}  // namespace

// Purpose: Builds the lobby message describing a game on offer (its name
// and three values), probably sent when a game is announced in the lobby.
framework::CLMGeneric* __fastcall CLMGameDescription_Construct(s3re::game::framework::CLMGeneric* self, void*, const String* name, std::uint32_t a,
                                              std::uint32_t b, std::uint32_t c) {
    return ::new (self) lobby::CLMGameDescription(name, a, b, c);
}

lobby::CLMGameDescription::CLMGameDescription(const String* name, std::uint32_t a, std::uint32_t b, std::uint32_t c)
    : CLMGeneric(kGameDescriptionId) {
    S3RE_ORIGINAL_VTABLE(this, kCLMGameDescription);
    AppendDword(this, a);
    AppendDword(this, b);
    AppendDword(this, c & 0xff);
    AppendString(this, name);
}

// Purpose: Rebuilds a received game description message from its bytes.
framework::CLMGeneric* __fastcall CLMGameDescription_ConstructFromData(s3re::game::framework::CLMGeneric* self, void*, const void* data, std::uint32_t size) {
    return ::new (self) lobby::CLMGameDescription(data, size);
}

lobby::CLMGameDescription::CLMGameDescription(const void* data, std::uint32_t size) : CLMGeneric(data, size, 0) {
    S3RE_ORIGINAL_VTABLE(this, kCLMGameDescription);
}

// Purpose: Reads the name of the game a received game description message
// describes.
String* __fastcall CLMGameDescription_GetName(s3re::game::framework::CLMGeneric* self, void*, String* result) {
    String text;
    std::int32_t cursor = kNameCursor;
    self->ReadString(&text, &cursor);
    result->allocator = msvc6::AllocatorByteFrom(result);
    msvc6::String_Tidy(result, nullptr, 0);
    msvc6::String_AssignSubstr(result, nullptr, &text, 0, kStringAll);
    msvc6::String_Destroy(&text, nullptr);
    return result;
}

using ConstructFn = decltype(&CLMGameDescription_Construct);
S3RE_HOOK(0x004504e0, CLMGameDescription_Construct, ConstructFn, Original_CLMGameDescription_Construct,
          CLMGameDescription_Construct);
using FromDataFn = decltype(&CLMGameDescription_ConstructFromData);
S3RE_HOOK(0x00450560, CLMGameDescription_ConstructFromData, FromDataFn, Original_CLMGameDescription_ConstructFromData,
          CLMGameDescription_ConstructFromData);
using GetNameFn = decltype(&CLMGameDescription_GetName);
S3RE_HOOK(0x00450590, CLMGameDescription_GetName, GetNameFn, Original_CLMGameDescription_GetName,
          CLMGameDescription_GetName);

}  // namespace s3re::game
