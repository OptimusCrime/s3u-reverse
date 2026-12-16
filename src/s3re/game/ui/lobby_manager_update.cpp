// CLobbyManager::Update (0x004532f0, Dirk\LobbyManager.cpp; r20-part2).
// thiscall (unused argument) ret 4; EAX is what the last destructor left
// (callers: CLogicThread::UpdateLobby, Menus::CNetThread::Step, the lobby
// dialog functor 0x4465e0; not compared).
// Locals, in the original's construction order: groups (sorted CGroup
// vector, 0x457f20(10, 5), vtable 0x65707c), messages (CChatMessage
// vector, 0x457fb0, vtable 0x657144), themeGroups (CGroup vector, as
// groups), text (string, _Tidy), lines (String vector, 0x457ea0, vtable
// 0x655440), a ZeroThreeDwords 0x5dc810 (never used), english (CGroup()),
// and the seven "MessageThemes<language>" names.
//   groups = client(+4)->GetGroups() 0x5dd3d0; messages =
//   client->TakeChatMessages() 0x5dd4c0 (each through a temporary:
//   resize(0) + assign when not the same object, then destroyed);
//   RefreshGroupFromVector(groups, +0x20) 0x4524c0; then by state (+0xc):
//   1: refresh +0x20 again; if +0x20 is a savegame (0x4373c0): when the
//      selection +0xe00 is -1, the message ids +0xde4 = +0x20's vector
//      D4 (resize(0) + assign) and, if there are ids, the selection =
//      the position of id 0x91/0x92 (+0xde0 == 0 / != 0) or 0, byte
//      +0xf2c = 1; key = ids[selection]; unless the selection is -1, the
//      key is already in the text dictionary +0xe04 (+0xe7c = key), or
//      client->GetTextMessage(key, &text, &lines) 0x5dd6e0 fails: +0xe04
//      gets (key, text) (LobbyKeyedText 0x458060), +0xe90 gets (key,
//      lines) (0x4582b0), byte +0xf2c = 1;
//   2: refresh +0x13c and +0x258; 3: +0x490; 4: +0x5ac and every option
//      group of +0x6c8; 5: +0x6e8;
//   6: refresh +0x824 and +0x940; if +0x824 is valid and +0x940 not:
//      themeGroups = +0x824's vector B8; for each: if language +0xde0 < 7
//      and the name is MessageThemes<language>: SwitchGroup(theme, +0x940,
//      "") 0x452120; if the name is MessageThemesEnglish: english =
//      theme; afterwards (some theme groups), if +0x940 is still not
//      valid: SwitchGroup(english, +0x940, ""). Then key = ids[selection]
//      (selection != -1); refresh +0xa5c; ids = +0xa5c's vector D4; the
//      selection = the key's position (or -1), or, if it was -1, the last
//      id (byte +0xf2c = 1); unless -1 / known / no text as in state 1:
//      +0xe04 gets (key, string(text)), +0xe90 gets (key, copy of
//      lines); a pending id +0xf28 != -1 becomes the selection (its
//      position or -1) and +0xf28 = -1; byte +0xf2c = 1.
//   Every chat message whose group (CGroup(message id, 0, "", "", 0,
//   CGroupEntry(), 0, 0)) is the chat group +0x490, or that has no
//   +8 member, is appended to +0xdc4 (insertAt(count) 0x458ad0).
//   Then the locals are destroyed.
// Known differences: the strings' allocator bytes and the CGroupEntry's
// frame leftovers (ours 0); a language +0xde0 below 0 would make the
// original read its own frame below the theme names (ours: no theme
// match); the unwinding (funcinfo 0x6381e3) is not mirrored.

#include "msvc6/string.h"
#include "watcom/ptr_vector.h"
#include "game/call.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "game/ui/lobby_kit.h"
#include "game/ui/lobby_manager_layout.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstring>
#include <vector>

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace up {
// CLobbyManager fields.
constexpr std::uint32_t kGroupState1 = 0x20;
constexpr std::uint32_t kGroupState2 = 0x13c;
constexpr std::uint32_t kGroupState2b = 0x258;
constexpr std::uint32_t kChatGroup = 0x490;
constexpr std::uint32_t kGroupState4 = 0x5ac;
constexpr std::uint32_t kOptions = 0x6c8;
constexpr std::uint32_t kOptionsData = 0x6d0;
constexpr std::uint32_t kOptionsCount = 0x6dc;
constexpr std::uint32_t kGameGroup = 0x6e8;
constexpr std::uint32_t kThemeParent = 0x824;
constexpr std::uint32_t kThemeGroup = 0x940;
constexpr std::uint32_t kThemeTopics = 0xa5c;
constexpr std::uint32_t kChatLog = 0xdc4;  // CChatMessage vector
constexpr std::uint32_t kLanguage = 0xde0;
constexpr std::uint32_t kIds = 0xde4;      // sorted dword vector: data +8, count +0x14
constexpr std::uint32_t kSelection = 0xe00;
constexpr std::uint32_t kTexts = 0xe04;    // skip-list dictionary id -> text
constexpr std::uint32_t kLookupKey = 0xe7c;
constexpr std::uint32_t kLines = 0xe90;    // skip-list dictionary id -> lines
constexpr std::uint32_t kPendingId = 0xf28;
constexpr std::uint32_t kChanged = 0xf2c;

constexpr std::uint32_t kVecData = 8;
constexpr std::uint32_t kVecCount = 0x14;
constexpr std::uint32_t kVecBytes = 0x1c;
constexpr std::uint32_t kFindSlot = 0xc;  // virtual slot 3: find(key, mode, &position)
constexpr Dword kFindPosition = 1;
constexpr Dword kNone = 0xffffffffu;
constexpr Dword kSavegameIdFirst = 0x91;  // 0x91 + (language != 0)
constexpr std::int32_t kLanguages = 7;
constexpr std::uint32_t kMessageBytes = 0x20;
constexpr std::uint32_t kInitialCapacity = 10;
constexpr std::uint32_t kGrowBy = 5;

// Vtables of the local containers.
const Dword kGroupVectorVtable = vtables::kWCValSortedVector_CGroup;
const Dword kGroupVectorBaseVtable = vtables::kWCSortedVectorBase_CGroup;
const Dword kGroupVectorBareVtable = vtables::kWCVectorBase_CGroup;
const Dword kMessageVectorVtable = vtables::kWCValOrderedVector_CChatMessage;
const Dword kMessageVectorBaseVtable = vtables::kWCOrderedVectorBase_CChatMessage;
const Dword kMessageVectorBareVtable = vtables::kWCVectorBase_CChatMessage;
const Dword kStringVectorVtable = vtables::kWCValOrderedVector_String;
const Dword kStringVectorBareVtable = vtables::kWCVectorBase_String;

// Callees.
S3RE_CODE_CONSTANT std::uint32_t kGroupVectorBase = S3RE_CODE(0x00457f20, VectorConstructor_457f20);
S3RE_CODE_CONSTANT std::uint32_t kMessageVectorBase = S3RE_CODE(0x00457fb0, VectorConstructor_457fb0);
S3RE_CODE_CONSTANT std::uint32_t kStringVectorBase = S3RE_CODE(0x00457ea0, VectorConstructor_457ea0);
S3RE_CODE_CONSTANT std::uint32_t kZeroThreeDwords = S3RE_CODE(0x005dc810, Lobby_ZeroThreeDwords_5dc810);
S3RE_CODE_CONSTANT std::uint32_t kGetGroups = S3RE_CODE(0x005dd3d0, LobbyClient_CLobbyClient_GetGroups);
S3RE_CODE_CONSTANT std::uint32_t kTakeChatMessages = S3RE_CODE(0x005dd4c0, LobbyClient_CLobbyClient_TakeChatMessages);
S3RE_CODE_CONSTANT std::uint32_t kGroupsResize = S3RE_CODE(0x0044e400, LobbyGroupVector_Resize);
S3RE_CODE_CONSTANT std::uint32_t kGroupsAssign = S3RE_CODE(0x0044e3c0, LobbyGroupVector_Assign);
S3RE_CODE_CONSTANT std::uint32_t kMessagesResize = S3RE_CODE(0x0044e4c0, LobbyChatMessageVector_Resize);
S3RE_CODE_CONSTANT std::uint32_t kMessagesAssign = S3RE_CODE(0x0044e480, LobbyChatMessageVector_Assign);
S3RE_CODE_CONSTANT std::uint32_t kGroupsBareDestroy = S3RE_CODE(0x0044d690, ElementVectorDestructor_44d690);
S3RE_CODE_CONSTANT std::uint32_t kGroupsBareDestroy2 = S3RE_CODE(0x00458770, ElementVectorDestructor_458770);
S3RE_CODE_CONSTANT std::uint32_t kMessagesBareDestroy = S3RE_CODE(0x0044de40, ElementVectorDestructor_44de40);
S3RE_CODE_CONSTANT std::uint32_t kMessagesBareDestroy2 = S3RE_CODE(0x0044dd10, ElementVectorDestructor_44dd10);
S3RE_CODE_CONSTANT std::uint32_t kStringsBareDestroy = S3RE_CODE(0x00414770, StringVectorDestructor_414770);
S3RE_CODE_CONSTANT std::uint32_t kRefresh = S3RE_CODE(0x004524c0, Lobby_RefreshGroupFromVector);   // Lobby_RefreshGroupFromVector(groups, group)
S3RE_CODE_CONSTANT std::uint32_t kIsSavegame = S3RE_CODE(0x004373c0, GameSettings_IsSavegame);
S3RE_CODE_CONSTANT std::uint32_t kGetVectorD4 = S3RE_CODE(0x005db550, LobbyClient_CGroup_GetVectorD4);
S3RE_CODE_CONSTANT std::uint32_t kGetVectorB8 = S3RE_CODE(0x005db540, LobbyClient_CGroup_GetVectorB8);
S3RE_CODE_CONSTANT std::uint32_t kIdsResize = S3RE_CODE(0x00437fe0, PtrVector_ResizeClampLength);
S3RE_CODE_CONSTANT std::uint32_t kIdsAssign = S3RE_CODE(0x00463ab0, DwordVector_Assign);
S3RE_CODE_CONSTANT std::uint32_t kIdsIndex = S3RE_CODE(0x00428ee0, PtrVector_Index);
S3RE_CODE_CONSTANT std::uint32_t kDictFind = S3RE_CODE(0x0060bab0, WCSkipNonTempBase_BaseFind);
S3RE_CODE_CONSTANT std::uint32_t kDictInsert = S3RE_CODE(0x0060bbe0, WCSkipNonTempBase_BaseInsert);
S3RE_CODE_CONSTANT std::uint32_t kGetTextMessage = S3RE_CODE(0x005dd6e0, LobbyClient_CLobbyClient_GetTextMessage);
S3RE_CODE_CONSTANT std::uint32_t kKeyedText = S3RE_CODE(0x00458060, LobbyKeyedText_Construct);
S3RE_CODE_CONSTANT std::uint32_t kKeyedLines = S3RE_CODE(0x004582b0, KeyedStringVector_Construct);
S3RE_CODE_CONSTANT std::uint32_t kStringsBareDestroyTemp = S3RE_CODE(0x0040a280, StringVectorDestructor_40a280);
S3RE_CODE_CONSTANT std::uint32_t kGroupSlot = S3RE_CODE(0x0044d600, LobbyGroupVector_FixIndex);
S3RE_CODE_CONSTANT std::uint32_t kGroupName = S3RE_CODE(0x005db130, LobbyClient_CGroup_GetName);
S3RE_CODE_CONSTANT std::uint32_t kCompareChars = S3RE_CODE(0x0040a0e0, String_CompareText);
S3RE_CODE_CONSTANT std::uint32_t kSwitchGroup = S3RE_CODE(0x00452120, CLobbyManager_SwitchGroup);
S3RE_CODE_CONSTANT std::uint32_t kStringCopy = S3RE_CODE(0x00408cc0, String_FromSubstrDefault);
S3RE_CODE_CONSTANT std::uint32_t kLinesCopy = S3RE_CODE(0x00409c40, StringVector_CopyConstruct);
S3RE_CODE_CONSTANT std::uint32_t kLinesDestroy = S3RE_CODE(0x00409d50, StringVectorDestructor_409d50);
S3RE_CODE_CONSTANT std::uint32_t kMessageSlot = S3RE_CODE(0x0044ddb0, LobbyChatMessageVector_FixIndex);
S3RE_CODE_CONSTANT std::uint32_t kChatLogInsertAt = S3RE_CODE(0x00458ad0, ChatMessageVector_InsertAt);
}  // namespace up

struct Vector {
    alignas(4) std::uint8_t bytes[up::kVecBytes];
    std::uintptr_t at() { return Addr(bytes); }
    Dword& vtable() { return Field<Dword>(at(), 0); }
    Dword data() { return Field<Dword>(at(), up::kVecData); }
    Dword count() { return Field<Dword>(at(), up::kVecCount); }
};

void Refresh(CLobbyManager* self, Vector& groups, std::uintptr_t group) {
    CallThis(up::kRefresh, reinterpret_cast<std::uintptr_t>(self), groups.at(), group);
}

std::uintptr_t GroupAt(std::uintptr_t vector, Dword data, Dword index) {
    return data + CallThis(up::kGroupSlot, vector, index) * kGroupBytes;
}

// target = source through resize(0) + assign, unless they are the same.
void AssignVector(std::uintptr_t target, std::uintptr_t source, std::uint32_t resize, std::uint32_t assign) {
    if (target != source) {
        CallThis(resize, target, 0);
        CallThis(assign, target, source);
    }
}

Dword& Selection(std::uintptr_t self) { return Field<Dword>(self, up::kSelection); }

// The position of *key in the ids (find mode 1), or -1.
Dword FindId(CLobbyManager* self, const Dword* key) {
    const std::uintptr_t ids = reinterpret_cast<std::uintptr_t>(self) + up::kIds;
    Dword position = 0;
    if (Field<Dword>(ids, up::kVecCount) != 0 &&
        CallThis(Field<Dword>(Field<Dword>(ids, 0), up::kFindSlot), ids, Addr(key), up::kFindPosition,
                 Addr(&position)) != 0) {
        return position;
    }
    return up::kNone;
}

Dword IdAt(CLobbyManager* self, Dword index) {
    const std::uintptr_t ids = reinterpret_cast<std::uintptr_t>(self) + up::kIds;
    const Dword slot = reinterpret_cast<watcom::PtrVector*>(ids)->Index(index);
    return Field<Dword>(Field<Dword>(ids, up::kVecData), 4 * slot);
}

void TakeIds(CLobbyManager* self, std::uintptr_t group) {
    const Dword source = CallThis(up::kGetVectorD4, group);
    AssignVector(reinterpret_cast<std::uintptr_t>(self) + up::kIds, source, up::kIdsResize, up::kIdsAssign);
}

// The lookup shared by states 1 and 6: true when the texts of `key` are new
// and were fetched into text and lines.
bool FetchText(CLobbyManager* self, Dword key, String* text, Vector& lines) {
    Field<Dword>(reinterpret_cast<std::uintptr_t>(self), up::kLookupKey) = key;
    if (CallThis(up::kDictFind, reinterpret_cast<std::uintptr_t>(self) + up::kTexts, reinterpret_cast<std::uintptr_t>(self) + up::kLookupKey) != 0) {
        return false;
    }
    return (CallThis(up::kGetTextMessage, self->client, key, Addr(text), lines.at()) & 0xff) !=
           0;
}

// 0x4534f1..0x4536c1.
void UpdateSavegameTexts(CLobbyManager* self, Vector& groups, String* text, Vector& lines) {
    const std::uintptr_t group = reinterpret_cast<std::uintptr_t>(self) + up::kGroupState1;
    Refresh(self, groups, group);
    if ((CallThis(up::kIsSavegame, group) & 0xff) == 0) {
        return;
    }
    if (Selection(reinterpret_cast<std::uintptr_t>(self)) == up::kNone) {
        TakeIds(self, group);
        if (self->entries.length != 0) {
            const Dword wanted = (self->chat_count != 0 ? 1 : 0) + up::kSavegameIdFirst;
            const Dword position = FindId(self, &wanted);
            Selection(reinterpret_cast<std::uintptr_t>(self)) = position == up::kNone ? 0 : position;
            self->selection_changed = 1;
        }
    }
    Dword key = IdAt(self, Selection(reinterpret_cast<std::uintptr_t>(self)));
    if (Selection(reinterpret_cast<std::uintptr_t>(self)) == up::kNone || !FetchText(self, key, text, lines)) {
        return;
    }
    alignas(4) std::uint8_t keyedText[4 + sizeof(String)];  // LobbyKeyedText {key, string}
    CallThis(up::kKeyedText, Addr(keyedText), Addr(&key), Addr(text));
    CallThis(up::kDictInsert, reinterpret_cast<std::uintptr_t>(self) + up::kTexts, Addr(keyedText));
    EraseAndTidy(reinterpret_cast<String*>(keyedText + 4));
    alignas(4) std::uint8_t keyedLines[4 + up::kVecBytes];  // {key, WCValOrderedVector<String>}
    CallThis(up::kKeyedLines, Addr(keyedLines), Addr(&key), lines.at());
    CallThis(up::kDictInsert, reinterpret_cast<std::uintptr_t>(self) + up::kLines, Addr(keyedLines));
    Field<Dword>(Addr(keyedLines), 4) = up::kStringVectorVtable;
    CallThis(up::kStringsBareDestroyTemp, Addr(keyedLines) + 4);
    self->selection_changed = 1;
}

bool NameIs(std::uintptr_t group, const char* name) {
    String groupName;
    const Dword got = CallThis(up::kGroupName, group, Addr(&groupName));
    const bool same = static_cast<Dword>(reinterpret_cast<const msvc6::String*>(got)->CompareText(name)) == 0;
    EraseAndTidy(&groupName);
    return same;
}

// SwitchGroup(theme, +0x940, ""); `theme` is called after the string is built.
template <typename Theme>
void SwitchToTheme(CLobbyManager* self, Theme theme) {
    String empty;
    BuildEmpty(&empty, EmptyStart::kTidy);
    reinterpret_cast<CLobbyManager*>(reinterpret_cast<std::uintptr_t>(self))->SwitchGroup(theme(), reinterpret_cast<std::uintptr_t>(self) + up::kThemeGroup, Addr(&empty));
    EraseAndTidy(&empty);
}

// 0x453770..0x453d63.
void UpdateMessageThemes(CLobbyManager* self, Vector& groups, Vector& themeGroups, std::uintptr_t english,
                         const char* const* themes, String* text, Vector& lines) {
    const std::uintptr_t parent = reinterpret_cast<std::uintptr_t>(self) + up::kThemeParent;
    const std::uintptr_t themeGroup = reinterpret_cast<std::uintptr_t>(self) + up::kThemeGroup;
    Refresh(self, groups, parent);
    Refresh(self, groups, themeGroup);
    if ((CallThis(fn::kGroupIsValid, parent) & 0xff) != 0 && (CallThis(fn::kGroupIsValid, themeGroup) & 0xff) == 0) {
        AssignVector(themeGroups.at(), CallThis(up::kGetVectorB8, parent), up::kGroupsResize, up::kGroupsAssign);
        if (themeGroups.count() != 0) {
            for (Dword i = 0; i < themeGroups.count(); ++i) {
                const std::int32_t language = static_cast<std::int32_t>(self->chat_count);
                if (language < up::kLanguages) {
                    // A negative language: the original reads its frame below the names (see the header).
                    const char* const name = language >= 0 ? themes[language] : nullptr;
                    const std::uintptr_t theme = GroupAt(themeGroups.at(), themeGroups.data(), i);
                    if (name != nullptr && NameIs(theme, name)) {
                        SwitchToTheme(self, [&] { return GroupAt(themeGroups.at(), themeGroups.data(), i); });
                    }
                }
                const std::uintptr_t theme = GroupAt(themeGroups.at(), themeGroups.data(), i);
                if (NameIs(theme, texts::kMessageThemesEnglish)) {
                    CallThis(fn::kGroupAssign, english, GroupAt(themeGroups.at(), themeGroups.data(), i));
                }
            }
            if ((CallThis(fn::kGroupIsValid, themeGroup) & 0xff) == 0) {
                SwitchToTheme(self, [&] { return english; });
            }
        }
    }
    Dword key = 0;  // a frame leftover in the original when the selection is -1 (not read then)
    if (Selection(reinterpret_cast<std::uintptr_t>(self)) != up::kNone) {
        key = IdAt(self, Selection(reinterpret_cast<std::uintptr_t>(self)));
    }
    const std::uintptr_t topics = reinterpret_cast<std::uintptr_t>(self) + up::kThemeTopics;
    Refresh(self, groups, topics);
    TakeIds(self, topics);
    if (Selection(reinterpret_cast<std::uintptr_t>(self)) != up::kNone) {
        Selection(reinterpret_cast<std::uintptr_t>(self)) = FindId(self, &key);
    } else if (self->entries.length != 0) {
        const Dword last = self->entries.length - 1;
        Selection(reinterpret_cast<std::uintptr_t>(self)) = last;
        key = IdAt(self, last);
        self->selection_changed = 1;
    }
    if (Selection(reinterpret_cast<std::uintptr_t>(self)) == up::kNone || !FetchText(self, key, text, lines)) {
        return;
    }
    alignas(4) std::uint8_t keyedText[4 + sizeof(String)];
    Field<Dword>(Addr(keyedText), 0) = key;
    reinterpret_cast<msvc6::String*>(Addr(keyedText) + 4)->FromSubstrDefault(text, 0, up::kNone);
    CallThis(up::kDictInsert, reinterpret_cast<std::uintptr_t>(self) + up::kTexts, Addr(keyedText));
    Destroy(reinterpret_cast<String*>(keyedText + 4));
    alignas(4) std::uint8_t keyedLines[4 + up::kVecBytes];
    Field<Dword>(Addr(keyedLines), 0) = key;
    CallThis(up::kLinesCopy, Addr(keyedLines) + 4, lines.at());
    CallThis(up::kDictInsert, reinterpret_cast<std::uintptr_t>(self) + up::kLines, Addr(keyedLines));
    CallThis(up::kLinesDestroy, Addr(keyedLines) + 4);
    Dword& pending = Field<Dword>(reinterpret_cast<std::uintptr_t>(self), up::kPendingId);
    if (pending != up::kNone) {
        Selection(reinterpret_cast<std::uintptr_t>(self)) = FindId(self, &pending);  // the field itself, as the original
        pending = up::kNone;
    }
    self->selection_changed = 1;
}

// 0x453d6a..0x454041.
void CollectChatMessages(CLobbyManager* self, Vector& messages) {
    for (Dword i = 0; i < messages.count(); ++i) {
        String first, second;
        BuildEmpty(&first, EmptyStart::kTidy);
        BuildEmpty(&second, EmptyStart::kTidy);
        alignas(4) std::uint8_t entry[kEntryBytes];
        std::memset(entry, 0, sizeof(entry));  // frame leftovers in the original
        const Dword entryAt = CallThis(fn::kEntryConstruct, Addr(entry));
        const std::uintptr_t message = messages.data() + CallThis(up::kMessageSlot, messages.at(), i) * up::kMessageBytes;
        const Dword id = CallThis(fn::kGetMember4, message);
        alignas(4) std::uint8_t group[kGroupBytes];
        CallThis(fn::kGroupFull, Addr(group), id, 0, Addr(&second), Addr(&first), 0, entryAt, 0, 0);
        bool take = (CallThis(fn::kGroupEquals, reinterpret_cast<std::uintptr_t>(self) + up::kChatGroup, Addr(group)) & 0xff) != 0;
        if (!take) {
            const std::uintptr_t again =
                messages.data() + CallThis(up::kMessageSlot, messages.at(), i) * up::kMessageBytes;
            take = CallThis(fn::kGetMember8, again) == 0;
        }
        CallThis(fn::kGroupDestroy, Addr(group));
        EraseAndTidy(reinterpret_cast<String*>(entry + kEntryHost));
        EraseAndTidy(&second);
        EraseAndTidy(&first);
        if (take) {
            const std::uintptr_t again =
                messages.data() + CallThis(up::kMessageSlot, messages.at(), i) * up::kMessageBytes;
            const std::uintptr_t log = reinterpret_cast<std::uintptr_t>(self) + up::kChatLog;
            CallThis(up::kChatLogInsertAt, log, Field<Dword>(log, up::kVecCount), again);
        }
    }
}

}  // namespace

std::uint32_t __fastcall CLobbyManager_Update(CLobbyManager* self, void* edx, Dword unused);
using UpdateFn = decltype(&CLobbyManager_Update);

S3RE_HOOK(0x004532f0, CLobbyManager_Update, UpdateFn, Original_CLobbyManager_Update, CLobbyManager_Update);

// Purpose: The lobby manager's per-frame update: takes the server's group
// list and new chat messages, refreshes the groups of the current screen,
// fetches the message-of-the-day / savegame texts and collects the chat
// messages for the chat group.
std::uint32_t __fastcall CLobbyManager_Update(CLobbyManager* self, void*, Dword) {
    Vector groups, messages, themeGroups, lines;
    CallThis(up::kGroupVectorBase, groups.at(), up::kInitialCapacity, up::kGrowBy);
    groups.vtable() = up::kGroupVectorVtable;
    CallThis(up::kMessageVectorBase, messages.at(), up::kInitialCapacity, up::kGrowBy);
    messages.vtable() = up::kMessageVectorVtable;
    CallThis(up::kGroupVectorBase, themeGroups.at(), up::kInitialCapacity, up::kGrowBy);
    themeGroups.vtable() = up::kGroupVectorVtable;
    String text;
    text.allocator = 0;  // an uninitialized frame byte in the original
    msvc6::String_Tidy(&text, nullptr, 0);
    CallThis(up::kStringVectorBase, lines.at(), up::kInitialCapacity, up::kGrowBy);
    lines.vtable() = up::kStringVectorVtable;
    alignas(4) std::uint8_t unused[12];
    CallThis(up::kZeroThreeDwords, Addr(unused));
    alignas(4) std::uint8_t english[kGroupBytes];
    std::memset(english, 0, sizeof(english));  // CGroup() leaves bytes unset: frame leftovers in the original
    CallThis(fn::kGroupDefault, Addr(english));
    const char* const themes[up::kLanguages] = {
        texts::kMessageThemesGerman,  texts::kMessageThemesEnglish, texts::kMessageThemesItalian,
        texts::kMessageThemesFrench,  texts::kMessageThemesPolish,  texts::kMessageThemesSpanish,
        texts::kMessageThemesKorean,
    };

    const Dword client = self->client;
    {
        Vector temporary;
        const Dword got = CallThis(up::kGetGroups, client, temporary.at());
        AssignVector(groups.at(), got, up::kGroupsResize, up::kGroupsAssign);
        temporary.vtable() = up::kGroupVectorBaseVtable;
        CallThis(up::kGroupsBareDestroy, temporary.at());
    }
    {
        Vector temporary;
        const Dword got = CallThis(up::kTakeChatMessages, client, temporary.at());
        AssignVector(messages.at(), got, up::kMessagesResize, up::kMessagesAssign);
        temporary.vtable() = up::kMessageVectorBaseVtable;
        CallThis(up::kMessagesBareDestroy, temporary.at());
    }
    Refresh(self, groups, reinterpret_cast<std::uintptr_t>(self) + up::kGroupState1);
    switch (self->state) {
    case 1:
        UpdateSavegameTexts(self, groups, &text, lines);
        break;
    case 2:
        Refresh(self, groups, reinterpret_cast<std::uintptr_t>(self) + up::kGroupState2);
        Refresh(self, groups, reinterpret_cast<std::uintptr_t>(self) + up::kGroupState2b);
        break;
    case 3:
        Refresh(self, groups, reinterpret_cast<std::uintptr_t>(self) + up::kChatGroup);
        break;
    case 4:
        Refresh(self, groups, reinterpret_cast<std::uintptr_t>(self) + up::kGroupState4);
        for (Dword i = 0; i < self->zone_groups.length; ++i) {
            Refresh(self, groups, GroupAt(reinterpret_cast<std::uintptr_t>(self) + up::kOptions, Field<Dword>(reinterpret_cast<std::uintptr_t>(self), up::kOptionsData), i));
        }
        break;
    case 5:
        Refresh(self, groups, reinterpret_cast<std::uintptr_t>(self) + up::kGameGroup);
        break;
    case 6:
        UpdateMessageThemes(self, groups, themeGroups, Addr(english), themes, &text, lines);
        break;
    default:
        break;
    }
    CollectChatMessages(self, messages);

    CallThis(fn::kGroupDestroy, Addr(english));
    lines.vtable() = up::kStringVectorBareVtable;
    CallThis(up::kStringsBareDestroy, lines.at());
    EraseAndTidy(&text);
    themeGroups.vtable() = up::kGroupVectorBareVtable;
    CallThis(up::kGroupsBareDestroy2, themeGroups.at());
    messages.vtable() = up::kMessageVectorBareVtable;
    CallThis(up::kMessagesBareDestroy2, messages.at());
    groups.vtable() = up::kGroupVectorBaseVtable;
    CallThis(up::kGroupsBareDestroy, groups.at());
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h; r21-part4): the manager at scene offset 0, its bytes
// random, then the fields the code reads: the client +4 (a scene address,
// never dereferenced), state +0xc 0..7, the option groups (data +0x6d0,
// count +0x6dc 0..2), the chat log's count +0xdd8, language +0xde0 (0..7,
// sometimes 100; a negative one is a known difference), the id vector
// +0xde4 (the fake thiscall vtable: find writes a position 0..3; data
// +0xdec -> 16 random ids at 0x1800, count +0xdf8 0..3), selection +0xe00
// (-1 or 0..3), the pending id +0xf28. Every callee is a recording stub,
// as in the emulator spec CLobbyManager_Update: the local containers'
// constructors zero them, the vector assignments give them 0..2 elements
// (data in the scene), the string makers write empty strings, the keyed
// pairs copy the key; boolean answers come with random upper bytes.
// Logged by contents: the strings SwitchGroup and CGroup(...) get, the
// keys the dictionaries get. Compared: the scene (the manager), the heap,
// all logs and stub calls (EAX not: the callers ignore it).
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kClientAt = 0x1000;
constexpr std::size_t kIdsAt = 0x1800;
constexpr std::size_t kGroupsAt = 0x2000;
constexpr std::size_t kMessagesAt = 0x2400;
constexpr std::size_t kOtherIdsAt = 0x2800;
constexpr std::size_t kThemesAt = 0x2900;
constexpr std::size_t kOptionsAt = 0x3000;

std::uint32_t Next() { return scene::Current().rng.Next32(); }

// A boolean answer: AL 0 or 1 under random upper bytes, sometimes 0 / 1.
std::uint32_t RandomBool() {
    const std::uint32_t r = Next();
    switch (r % 5) {
    case 0: return 0;
    case 1: return 1;
    default: return (Next() & 0xffffff00u) | ((r >> 8) & 1);
    }
}

std::uintptr_t Ecx(std::uint32_t self) { return self + scene::SceneAt(0); }

void LogString(Dword address) {
    const auto* s = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(address));
    scene::Log({0x57000000u | s->len, s->ptr == nullptr ? 0u : 1u});
    for (std::uint32_t i = 0; s->ptr != nullptr && i < s->len; ++i) {
        scene::Log({static_cast<std::uint8_t>(s->ptr[i])});
    }
}

void Zero(std::uintptr_t at, std::size_t bytes) { std::memset(reinterpret_cast<void*>(at), 0, bytes); }

template <std::size_t Bytes>
std::uint32_t ZeroThis(game::CGameData*, std::uint32_t self, const std::uint32_t*) {
    Zero(Ecx(self), Bytes);
    return static_cast<std::uint32_t>(Ecx(self));
}

template <std::size_t DataAt>
std::uint32_t FillVector(game::CGameData*, std::uint32_t self, const std::uint32_t*) {
    Field<Dword>(Ecx(self), up::kVecData) = scene::SceneAt(DataAt);
    Field<Dword>(Ecx(self), up::kVecCount) = Next() % 3;
    return Next();
}

// The keyed pairs: the key from *args[0], then zeros.
template <std::size_t Bytes>
std::uint32_t Keyed(game::CGameData*, std::uint32_t self, const std::uint32_t* args) {
    const Dword key = Field<Dword>(args[0], 0);
    scene::Log({0x4e70000u, key});
    Field<Dword>(Ecx(self), 0) = key;
    Zero(Ecx(self) + 4, Bytes);
    return static_cast<std::uint32_t>(Ecx(self));
}

std::uint32_t Random(game::CGameData*, std::uint32_t, const std::uint32_t*) { return Next(); }
std::uint32_t Bool(game::CGameData*, std::uint32_t, const std::uint32_t*) { return RandomBool(); }
std::uint32_t Slot(game::CGameData*, std::uint32_t, const std::uint32_t*) { return Next() & 3; }
std::uint32_t This(game::CGameData*, std::uint32_t self, const std::uint32_t*) {
    return static_cast<std::uint32_t>(Ecx(self));
}

void InstallUpdateStubs(test::CalleeStubs& stubs) {
    using A = const std::uint32_t*;
    stubs.Install<2, up::kGroupVectorBase>(&ZeroThis<up::kVecBytes>);
    stubs.Install<2, up::kMessageVectorBase>(&ZeroThis<up::kVecBytes>);
    stubs.Install<2, up::kStringVectorBase>(&ZeroThis<up::kVecBytes>);
    stubs.Install<0, up::kZeroThreeDwords>(&ZeroThis<12>);
    stubs.Install<0, fn::kGroupDefault>(&ZeroThis<kGroupBytes>);
    stubs.Install<1, up::kGetGroups>([](game::CGameData*, std::uint32_t, A args) {
        return Next() % 4 == 0 ? Next() : args[0];
    });
    stubs.Install<1, up::kTakeChatMessages>([](game::CGameData*, std::uint32_t, A args) {
        return Next() % 4 == 0 ? Next() : args[0];
    });
    stubs.Install<1, up::kGroupsResize>(&Random);
    stubs.Install<1, up::kGroupsAssign>(&FillVector<kGroupsAt>);
    stubs.Install<1, up::kMessagesResize>(&Random);
    stubs.Install<1, up::kMessagesAssign>(&FillVector<kMessagesAt>);
    stubs.Install<0, up::kGroupsBareDestroy>(&Random);
    stubs.Install<0, up::kMessagesBareDestroy>(&Random);
    stubs.Install<0, up::kGroupsBareDestroy2>(&Random);
    stubs.Install<0, up::kMessagesBareDestroy2>(&Random);
    stubs.Install<0, up::kStringsBareDestroy>(&Random);
    stubs.Install<0, up::kStringsBareDestroyTemp>(&Random);
    stubs.Install<0, up::kLinesDestroy>(&Random);
    stubs.Install<2, up::kRefresh>(&Random);
    stubs.Install<0, up::kIsSavegame>(&Bool);
    stubs.Install<0, up::kGetVectorD4>([](game::CGameData*, std::uint32_t, A) {
        return Next() % 2 == 0 ? scene::SceneAt(kOtherIdsAt) : scene::SceneAt(up::kIds);
    });
    stubs.Install<0, up::kGetVectorB8>([](game::CGameData*, std::uint32_t, A) { return scene::SceneAt(kThemesAt); });
    stubs.Install<1, up::kIdsResize>(&Random);
    stubs.Install<1, up::kIdsAssign>([](game::CGameData*, std::uint32_t self, A) {
        Field<Dword>(Ecx(self), up::kVecCount) = Next() % 4;
        return Next();
    });
    stubs.Install<1, up::kIdsIndex>(&Slot);
    stubs.Install<1, up::kDictFind>(&Bool);
    stubs.Install<1, up::kDictInsert>([](game::CGameData*, std::uint32_t, A args) {
        scene::Log({0xd1c70000u, Field<Dword>(args[0], 0)});
        return Next();
    });
    stubs.Install<3, up::kGetTextMessage>(&Bool);
    stubs.Install<2, up::kKeyedText>(&Keyed<sizeof(String)>);
    stubs.Install<2, up::kKeyedLines>(&Keyed<up::kVecBytes>);
    stubs.Install<3, up::kStringCopy>(&ZeroThis<sizeof(String)>);
    stubs.Install<1, up::kLinesCopy>(&This);
    stubs.Install<1, up::kGroupSlot>(&Slot);
    stubs.Install<1, up::kMessageSlot>(&Slot);
    stubs.Install<1, up::kGroupName>([](game::CGameData*, std::uint32_t, A args) {
        Zero(args[0], sizeof(String));
        return args[0];
    });
    stubs.Install<1, up::kCompareChars>([](game::CGameData*, std::uint32_t, A) {
        return Next() % 3 == 0 ? 0u : Next();
    });
    stubs.Install<3, up::kSwitchGroup>([](game::CGameData*, std::uint32_t, A args) {
        LogString(args[2]);
        return Next();
    });
    stubs.Install<1, fn::kGroupAssign>(&This);
    stubs.Install<0, fn::kGroupIsValid>(&Bool);
    stubs.Install<0, fn::kEntryConstruct>([](game::CGameData*, std::uint32_t self, A) {
        Zero(Ecx(self) + kEntryHost, sizeof(String));  // an empty host string
        return static_cast<std::uint32_t>(Ecx(self));
    });
    stubs.Install<8, fn::kGroupFull>([](game::CGameData*, std::uint32_t self, A args) {
        LogString(args[2]);
        LogString(args[3]);
        return static_cast<std::uint32_t>(Ecx(self));
    });
    stubs.Install<0, fn::kGetMember4>(&Random);
    stubs.Install<1, fn::kGroupEquals>(&Bool);
    stubs.Install<0, fn::kGetMember8>([](game::CGameData*, std::uint32_t, A) { return Next() % 2 == 0 ? 0u : Next(); });
    stubs.Install<0, fn::kGroupDestroy>(&Random);
    stubs.Install<2, up::kChatLogInsertAt>(&Random);
}

// The ids' find (virtual slot 3): a position 0..3, found or not.
std::uint32_t FindResult(int slot, std::uint32_t, std::uint32_t* args) {
    if (slot == static_cast<int>(up::kFindSlot)) {
        Field<Dword>(args[2], 0) = Next() & 3;
        return Next() % 3 == 0 ? 0u : Next() % 2 == 0 ? 1u : Next();
    }
    return 0;
}

using UpdateFnPtr = std::uint32_t(__fastcall*)(std::uintptr_t, void*, Dword);

int CompareUpdate(test::Context& ctx, UpdateFnPtr ours, int cases) {
    test::Rng& rng = ctx.rng();
    std::vector<std::uint8_t> initial(scene::kSceneBytes);
    int failures = 0;
    for (int n = 0; n < cases && failures < 3; ++n) {
        rng.Fill(initial.data(), initial.size());
        const auto put = [&](std::size_t offset, Dword value) { std::memcpy(initial.data() + offset, &value, 4); };
        static const Dword kStates[] = {1, 1, 6, 6, 6, 2, 3, 4, 5, 0, 7};
        static const Dword kLanguages[] = {0, 1, 2, 3, 6, 7, 100};
        put(manager::kState, kStates[rng.Below(11)]);
        put(up::kOptionsData, 0);  // set in the run (a scene address)
        put(up::kOptionsCount, rng.Below(3));
        put(up::kChatLog + up::kVecCount, rng.Below(3));
        put(up::kLanguage, kLanguages[rng.Below(7)]);
        put(up::kIds + up::kVecCount, rng.Below(4));
        put(up::kSelection, rng.Chance(2, 3) ? up::kNone : rng.Below(4));
        put(up::kPendingId, rng.Chance(1, 2) ? up::kNone : rng.Next32());
        const Dword unused = rng.Next32();
        const std::uint64_t seed = rng.Next32();
        auto run = [&](UpdateFnPtr f) {
            test::CalleeStubs stubs;
            InstallUpdateStubs(stubs);
            scene::RunOptions options;
            options.seed = seed;
            return scene::Run(
                initial.data(), options,
                [&]() -> std::uint32_t {
                    scene::ThisSlot(up::kFindSlot, 3);
                    scene::Current().thisResult = &FindResult;
                    scene::Put32(manager::kClient, scene::SceneAt(kClientAt));
                    scene::Put32(up::kOptionsData, scene::SceneAt(kOptionsAt));
                    scene::Put32(up::kIds, scene::ThisVtableAddress());
                    scene::Put32(up::kIds + up::kVecData, scene::SceneAt(kIdsAt));
                    f(scene::SceneAt(0), nullptr, unused);
                    return 0;
                },
                &stubs);
        };
        const scene::Result a = run(reinterpret_cast<UpdateFnPtr>(Original_CLobbyManager_Update));
        const scene::Result b = run(ours);
        scene::Current().thisResult = nullptr;
        if (!scene::Same(ctx, a, b, 0, "LobbyManagerUpdate", n)) {
            ++failures;
        }
    }
    return failures;
}

// Wrong: in state 6 the changed flag +0xf2c ends up flipped.
std::uint32_t __fastcall WrongUpdate(std::uintptr_t self, void* edx, Dword unused) {
    const std::uint32_t r = CLobbyManager_Update(reinterpret_cast<CLobbyManager*>(self), edx, unused);
    if (Field<Dword>(self, manager::kState) == 6) {
        Field<std::uint8_t>(self, up::kChanged) ^= 1;
    }
    return r;
}

}  // namespace

S3RE_TEST(LobbyManagerUpdate_MatchOriginal) { S3RE_EXPECT_EQ(CompareUpdate(ctx, reinterpret_cast<UpdateFnPtr>(&CLobbyManager_Update), 3000), 0); }

S3RE_TEST(LobbyManagerUpdate_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareUpdate(probe, &WrongUpdate, 300) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
