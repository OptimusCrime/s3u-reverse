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

#include "game/texts.h"
#include "game/vtables.h"
#include "game/ui/lobby_kit.h"
#include "hooks.h"

#include <cstring>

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
constexpr Dword kGroupVectorVtable = vtables::kWCValSortedVector_CGroup;
constexpr Dword kGroupVectorBaseVtable = vtables::kWCSortedVectorBase_CGroup;
constexpr Dword kGroupVectorBareVtable = vtables::kWCVectorBase_CGroup;
constexpr Dword kMessageVectorVtable = vtables::kWCValOrderedVector_CChatMessage;
constexpr Dword kMessageVectorBaseVtable = vtables::kWCOrderedVectorBase_CChatMessage;
constexpr Dword kMessageVectorBareVtable = vtables::kWCVectorBase_CChatMessage;
constexpr Dword kStringVectorVtable = vtables::kWCValOrderedVector_String;
constexpr Dword kStringVectorBareVtable = vtables::kWCVectorBase_String;

// Callees.
constexpr std::uint32_t kGroupVectorBase = 0x00457f20;
constexpr std::uint32_t kMessageVectorBase = 0x00457fb0;
constexpr std::uint32_t kStringVectorBase = 0x00457ea0;
constexpr std::uint32_t kZeroThreeDwords = 0x005dc810;
constexpr std::uint32_t kGetGroups = 0x005dd3d0;
constexpr std::uint32_t kTakeChatMessages = 0x005dd4c0;
constexpr std::uint32_t kGroupsResize = 0x0044e400;
constexpr std::uint32_t kGroupsAssign = 0x0044e3c0;
constexpr std::uint32_t kMessagesResize = 0x0044e4c0;
constexpr std::uint32_t kMessagesAssign = 0x0044e480;
constexpr std::uint32_t kGroupsBareDestroy = 0x0044d690;
constexpr std::uint32_t kGroupsBareDestroy2 = 0x00458770;
constexpr std::uint32_t kMessagesBareDestroy = 0x0044de40;
constexpr std::uint32_t kMessagesBareDestroy2 = 0x0044dd10;
constexpr std::uint32_t kStringsBareDestroy = 0x00414770;
constexpr std::uint32_t kRefresh = 0x004524c0;   // Lobby_RefreshGroupFromVector(groups, group)
constexpr std::uint32_t kIsSavegame = 0x004373c0;
constexpr std::uint32_t kGetVectorD4 = 0x005db550;
constexpr std::uint32_t kGetVectorB8 = 0x005db540;
constexpr std::uint32_t kIdsResize = 0x00437fe0;
constexpr std::uint32_t kIdsAssign = 0x00463ab0;
constexpr std::uint32_t kIdsIndex = 0x00428ee0;
constexpr std::uint32_t kDictFind = 0x0060bab0;
constexpr std::uint32_t kDictInsert = 0x0060bbe0;
constexpr std::uint32_t kGetTextMessage = 0x005dd6e0;
constexpr std::uint32_t kKeyedText = 0x00458060;
constexpr std::uint32_t kKeyedLines = 0x004582b0;
constexpr std::uint32_t kStringsBareDestroyTemp = 0x0040a280;
constexpr std::uint32_t kGroupSlot = 0x0044d600;
constexpr std::uint32_t kGroupName = 0x005db130;
constexpr std::uint32_t kCompareChars = 0x0040a0e0;
constexpr std::uint32_t kSwitchGroup = 0x00452120;
constexpr std::uint32_t kStringCopy = 0x00408cc0;
constexpr std::uint32_t kLinesCopy = 0x00409c40;
constexpr std::uint32_t kLinesDestroy = 0x00409d50;
constexpr std::uint32_t kMessageSlot = 0x0044ddb0;
constexpr std::uint32_t kChatLogInsertAt = 0x00458ad0;
}  // namespace up

struct Vector {
    alignas(4) std::uint8_t bytes[up::kVecBytes];
    std::uintptr_t at() { return Addr(bytes); }
    Dword& vtable() { return Field<Dword>(at(), 0); }
    Dword data() { return Field<Dword>(at(), up::kVecData); }
    Dword count() { return Field<Dword>(at(), up::kVecCount); }
};

void Refresh(std::uintptr_t self, Vector& groups, std::uintptr_t group) {
    CallThis(up::kRefresh, self, groups.at(), group);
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
Dword FindId(std::uintptr_t self, const Dword* key) {
    const std::uintptr_t ids = self + up::kIds;
    Dword position = 0;
    if (Field<Dword>(ids, up::kVecCount) != 0 &&
        CallThis(Field<Dword>(Field<Dword>(ids, 0), up::kFindSlot), ids, Addr(key), up::kFindPosition,
                 Addr(&position)) != 0) {
        return position;
    }
    return up::kNone;
}

Dword IdAt(std::uintptr_t self, Dword index) {
    const std::uintptr_t ids = self + up::kIds;
    const Dword slot = CallThis(up::kIdsIndex, ids, index);
    return Field<Dword>(Field<Dword>(ids, up::kVecData), 4 * slot);
}

void TakeIds(std::uintptr_t self, std::uintptr_t group) {
    const Dword source = CallThis(up::kGetVectorD4, group);
    AssignVector(self + up::kIds, source, up::kIdsResize, up::kIdsAssign);
}

// The lookup shared by states 1 and 6: true when the texts of `key` are new
// and were fetched into text and lines.
bool FetchText(std::uintptr_t self, Dword key, String* text, Vector& lines) {
    Field<Dword>(self, up::kLookupKey) = key;
    if (CallThis(up::kDictFind, self + up::kTexts, self + up::kLookupKey) != 0) {
        return false;
    }
    return (CallThis(up::kGetTextMessage, Field<Dword>(self, manager::kClient), key, Addr(text), lines.at()) & 0xff) !=
           0;
}

// 0x4534f1..0x4536c1.
void UpdateSavegameTexts(std::uintptr_t self, Vector& groups, String* text, Vector& lines) {
    const std::uintptr_t group = self + up::kGroupState1;
    Refresh(self, groups, group);
    if ((CallThis(up::kIsSavegame, group) & 0xff) == 0) {
        return;
    }
    if (Selection(self) == up::kNone) {
        TakeIds(self, group);
        if (Field<Dword>(self, up::kIds + up::kVecCount) != 0) {
            const Dword wanted = (Field<std::int32_t>(self, up::kLanguage) != 0 ? 1 : 0) + up::kSavegameIdFirst;
            const Dword position = FindId(self, &wanted);
            Selection(self) = position == up::kNone ? 0 : position;
            Field<std::uint8_t>(self, up::kChanged) = 1;
        }
    }
    Dword key = IdAt(self, Selection(self));
    if (Selection(self) == up::kNone || !FetchText(self, key, text, lines)) {
        return;
    }
    alignas(4) std::uint8_t keyedText[4 + sizeof(String)];  // LobbyKeyedText {key, string}
    CallThis(up::kKeyedText, Addr(keyedText), Addr(&key), Addr(text));
    CallThis(up::kDictInsert, self + up::kTexts, Addr(keyedText));
    EraseAndTidy(reinterpret_cast<String*>(keyedText + 4));
    alignas(4) std::uint8_t keyedLines[4 + up::kVecBytes];  // {key, WCValOrderedVector<String>}
    CallThis(up::kKeyedLines, Addr(keyedLines), Addr(&key), lines.at());
    CallThis(up::kDictInsert, self + up::kLines, Addr(keyedLines));
    Field<Dword>(Addr(keyedLines), 4) = up::kStringVectorVtable;
    CallThis(up::kStringsBareDestroyTemp, Addr(keyedLines) + 4);
    Field<std::uint8_t>(self, up::kChanged) = 1;
}

bool NameIs(std::uintptr_t group, const char* name) {
    String groupName;
    const Dword got = CallThis(up::kGroupName, group, Addr(&groupName));
    const bool same = CallThis(up::kCompareChars, got, Addr(name)) == 0;
    EraseAndTidy(&groupName);
    return same;
}

// SwitchGroup(theme, +0x940, ""); `theme` is called after the string is built.
template <typename Theme>
void SwitchToTheme(std::uintptr_t self, Theme theme) {
    String empty;
    BuildEmpty(&empty, EmptyStart::kTidy);
    CallThis(up::kSwitchGroup, self, theme(), self + up::kThemeGroup, Addr(&empty));
    EraseAndTidy(&empty);
}

// 0x453770..0x453d63.
void UpdateMessageThemes(std::uintptr_t self, Vector& groups, Vector& themeGroups, std::uintptr_t english,
                         const char* const* themes, String* text, Vector& lines) {
    const std::uintptr_t parent = self + up::kThemeParent;
    const std::uintptr_t themeGroup = self + up::kThemeGroup;
    Refresh(self, groups, parent);
    Refresh(self, groups, themeGroup);
    if ((CallThis(fn::kGroupIsValid, parent) & 0xff) != 0 && (CallThis(fn::kGroupIsValid, themeGroup) & 0xff) == 0) {
        AssignVector(themeGroups.at(), CallThis(up::kGetVectorB8, parent), up::kGroupsResize, up::kGroupsAssign);
        if (themeGroups.count() != 0) {
            for (Dword i = 0; i < themeGroups.count(); ++i) {
                const std::int32_t language = Field<std::int32_t>(self, up::kLanguage);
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
    if (Selection(self) != up::kNone) {
        key = IdAt(self, Selection(self));
    }
    const std::uintptr_t topics = self + up::kThemeTopics;
    Refresh(self, groups, topics);
    TakeIds(self, topics);
    if (Selection(self) != up::kNone) {
        Selection(self) = FindId(self, &key);
    } else if (Field<Dword>(self, up::kIds + up::kVecCount) != 0) {
        const Dword last = Field<Dword>(self, up::kIds + up::kVecCount) - 1;
        Selection(self) = last;
        key = IdAt(self, last);
        Field<std::uint8_t>(self, up::kChanged) = 1;
    }
    if (Selection(self) == up::kNone || !FetchText(self, key, text, lines)) {
        return;
    }
    alignas(4) std::uint8_t keyedText[4 + sizeof(String)];
    Field<Dword>(Addr(keyedText), 0) = key;
    CallThis(up::kStringCopy, Addr(keyedText) + 4, Addr(text), 0, up::kNone);
    CallThis(up::kDictInsert, self + up::kTexts, Addr(keyedText));
    Destroy(reinterpret_cast<String*>(keyedText + 4));
    alignas(4) std::uint8_t keyedLines[4 + up::kVecBytes];
    Field<Dword>(Addr(keyedLines), 0) = key;
    CallThis(up::kLinesCopy, Addr(keyedLines) + 4, lines.at());
    CallThis(up::kDictInsert, self + up::kLines, Addr(keyedLines));
    CallThis(up::kLinesDestroy, Addr(keyedLines) + 4);
    Dword& pending = Field<Dword>(self, up::kPendingId);
    if (pending != up::kNone) {
        Selection(self) = FindId(self, &pending);  // the field itself, as the original
        pending = up::kNone;
    }
    Field<std::uint8_t>(self, up::kChanged) = 1;
}

// 0x453d6a..0x454041.
void CollectChatMessages(std::uintptr_t self, Vector& messages) {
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
        bool take = (CallThis(fn::kGroupEquals, self + up::kChatGroup, Addr(group)) & 0xff) != 0;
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
            const std::uintptr_t log = self + up::kChatLog;
            CallThis(up::kChatLogInsertAt, log, Field<Dword>(log, up::kVecCount), again);
        }
    }
}

}  // namespace

std::uint32_t __fastcall CLobbyManager_Update(std::uintptr_t self, void* edx, Dword unused);
using UpdateFn = decltype(&CLobbyManager_Update);

S3RE_HOOK_UNVERIFIED(0x004532f0, CLobbyManager_Update, UpdateFn, Original_CLobbyManager_Update, CLobbyManager_Update);

// Purpose: The lobby manager's per-frame update: takes the server's group
// list and new chat messages, refreshes the groups of the current screen,
// fetches the message-of-the-day / savegame texts and collects the chat
// messages for the chat group.
std::uint32_t __fastcall CLobbyManager_Update(std::uintptr_t self, void*, Dword) {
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

    const Dword client = Field<Dword>(self, manager::kClient);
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
    Refresh(self, groups, self + up::kGroupState1);
    switch (Field<Dword>(self, manager::kState)) {
    case 1:
        UpdateSavegameTexts(self, groups, &text, lines);
        break;
    case 2:
        Refresh(self, groups, self + up::kGroupState2);
        Refresh(self, groups, self + up::kGroupState2b);
        break;
    case 3:
        Refresh(self, groups, self + up::kChatGroup);
        break;
    case 4:
        Refresh(self, groups, self + up::kGroupState4);
        for (Dword i = 0; i < Field<Dword>(self, up::kOptionsCount); ++i) {
            Refresh(self, groups, GroupAt(self + up::kOptions, Field<Dword>(self, up::kOptionsData), i));
        }
        break;
    case 5:
        Refresh(self, groups, self + up::kGameGroup);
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

}  // namespace s3re::game::ui
