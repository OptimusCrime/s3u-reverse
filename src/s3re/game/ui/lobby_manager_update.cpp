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
#include "game/ui/game_settings_layout.h"
#include "game/call.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "game/ui/lobby_kit.h"
#include "game/ui/lobby_manager_layout.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/skip_list.h"

#include <cstring>
#include <vector>

// The functions called here.
namespace s3re::game {
std::uint32_t __fastcall Lobby_ZeroThreeDwords_5dc810(void* self, void*);  // 0x5dc810
}  // namespace s3re::game
namespace s3re::game::lobby {
struct Group;
struct GroupVector;
}  // namespace s3re::game::lobby
namespace s3re::game::ui {
struct LobbyKeyedText;
std::uint32_t __stdcall Lobby_RefreshGroupFromVector(s3re::game::lobby::GroupVector* groups, s3re::game::lobby::Group* group);  // 0x4524c0
s3re::game::ui::LobbyKeyedText* __fastcall LobbyKeyedText_Construct(s3re::game::ui::LobbyKeyedText* self, void*, const std::uint32_t* key, const s3re::msvc6::String* text);  // 0x458060
}  // namespace s3re::game::ui
namespace s3re::msvc6 {
struct String;
}  // namespace s3re::msvc6
namespace s3re::watcom {
struct KeyedStringVector;
struct VectorBase;
s3re::watcom::VectorBase* __fastcall StringVector_CopyConstruct(s3re::watcom::VectorBase* self, void*, const s3re::watcom::VectorBase* from);  // 0x409c40
std::uint32_t __fastcall StringVectorDestructor_409d50(s3re::watcom::VectorBase* self, void*);  // 0x409d50
std::uint32_t __fastcall StringVectorDestructor_40a280(s3re::watcom::VectorBase* self, void*);  // 0x40a280
std::uint32_t __fastcall StringVectorDestructor_414770(s3re::watcom::VectorBase* self, void*);  // 0x414770
std::uint32_t __fastcall ElementVectorDestructor_44d690(s3re::watcom::VectorBase* self, void*);  // 0x44d690
std::uint32_t __fastcall ElementVectorDestructor_44dd10(s3re::watcom::VectorBase* self, void*);  // 0x44dd10
std::uint32_t __fastcall ElementVectorDestructor_44de40(s3re::watcom::VectorBase* self, void*);  // 0x44de40
s3re::watcom::VectorBase* __fastcall VectorConstructor_457ea0(s3re::watcom::VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);  // 0x457ea0
s3re::watcom::VectorBase* __fastcall VectorConstructor_457f20(s3re::watcom::VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);  // 0x457f20
s3re::watcom::VectorBase* __fastcall VectorConstructor_457fb0(s3re::watcom::VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);  // 0x457fb0
s3re::watcom::KeyedStringVector* __fastcall KeyedStringVector_Construct(s3re::watcom::KeyedStringVector* self, void*, const std::uint32_t* key, const s3re::watcom::VectorBase* value);  // 0x4582b0
std::uint32_t __fastcall ElementVectorDestructor_458770(s3re::watcom::VectorBase* self, void*);  // 0x458770
}  // namespace s3re::watcom

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace up {
constexpr Dword kFindPosition = 1;
constexpr Dword kNone = 0xffffffffu;
constexpr Dword kSavegameIdFirst = 0x91;  // 0x91 + (language != 0)
constexpr std::int32_t kLanguages = 7;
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
S3RE_CODE_CONSTANT std::uint32_t kGetVectorD4 = S3RE_CODE(0x005db550, LobbyClient_CGroup_GetTextIds);
S3RE_CODE_CONSTANT std::uint32_t kGetVectorB8 = S3RE_CODE(0x005db540, LobbyClient_CGroup_GetGroups);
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

// WCValOrderedVector<String>.
using StringVector = watcom::VectorBase;

// A dictionary entry as it is inserted: the key and its value.
struct KeyedText {
    Dword key;
    String text;
};
struct KeyedLines {
    Dword key;
    StringVector lines;
};
static_assert(offsetof(KeyedText, text) == 4 && offsetof(KeyedLines, lines) == 4);

void Refresh(CLobbyManager* self, GroupVector& groups, Group* group) {
    CallThis(up::kRefresh, Addr(self), Addr(&groups), Addr(group));
}

Group* GroupAt(GroupVector& groups, Dword index) {
    Group* const elements = groups.Elements();
    return elements + groups.FixIndex(index);
}

ChatMessage* MessageAt(ChatMessageVector& messages, Dword index) {
    ChatMessage* const elements = messages.Elements();
    return elements + messages.FixIndex(index);
}

// target = source through resize(0) + assign, unless they are the same.
template <typename Vector>
void AssignVector(Vector& target, const Vector* source) {
    if (&target != source) {
        target.Resize(0);
        target.Assign(source);
    }
}

// The position of *key in the ids (find mode 1), or -1.
std::int32_t FindId(CLobbyManager* self, const void* key) {
    std::int32_t position = 0;
    if (self->entries.length != 0 &&
        watcom::VectorAt(self->entries).Find(key, up::kFindPosition, &position) != 0) {
        return position;
    }
    return -1;
}

Dword IdAt(CLobbyManager* self, std::int32_t index) {
    const Dword slot = self->entries.Index(index);
    return self->entries.Words()[slot];
}

void TakeIds(CLobbyManager* self, Group* group) {
    const watcom::VectorBase* const source = group->GetTextIds();
    if (Addr(&self->entries) != Addr(source)) {
        self->entries.ResizeClampLength(0);
        S3RE_CALL(up::kIdsAssign, watcom::DwordVector_Assign)(static_cast<s3re::watcom::VectorBase *>(&self->entries), nullptr, source);
    }
}

// The lookup shared by states 1 and 6: true when the texts of `key` are new
// and were fetched into text and lines.
bool FetchText(CLobbyManager* self, Dword key, String* text, StringVector& lines) {
    self->texts.lookup_key = key;
    if (watcom::SkipListOf(&self->texts)->BaseFind(&self->texts.lookup_key) != nullptr) {
        return false;
    }
    return (self->client->GetTextMessage(key, text, &lines) & 0xff) != 0;
}

// 0x4534f1..0x4536c1.
void UpdateSavegameTexts(CLobbyManager* self, GroupVector& groups, String* text, StringVector& lines) {
    Group* const group = self->lobby_group.get();
    Refresh(self, groups, group);
    if ((reinterpret_cast<const GameSettings*>(group)->IsSavegame() & 0xff) == 0) {
        return;
    }
    if (self->selected_index == -1) {
        TakeIds(self, group);
        if (self->entries.length != 0) {
            const Dword wanted = (self->language != 0 ? 1 : 0) + up::kSavegameIdFirst;
            const std::int32_t position = FindId(self, &wanted);
            self->selected_index = position == -1 ? 0 : position;
            self->selection_changed = 1;
        }
    }
    const Dword key = IdAt(self, self->selected_index);
    if (self->selected_index == -1 || !FetchText(self, key, text, lines)) {
        return;
    }
    KeyedText keyedText;
    S3RE_CALL(up::kKeyedText, LobbyKeyedText_Construct)(reinterpret_cast<ui::LobbyKeyedText*>(&keyedText), nullptr, &key, text);
    watcom::SkipListOf(&self->texts)->BaseInsert(&keyedText);
    EraseAndTidy(&keyedText.text);
    KeyedLines keyedLines;
    S3RE_CALL(up::kKeyedLines, watcom::KeyedStringVector_Construct)(reinterpret_cast<s3re::watcom::KeyedStringVector*>(&keyedLines), nullptr, &key, &lines);
    watcom::SkipListOf(&self->text_lists)->BaseInsert(&keyedLines);
    keyedLines.lines.vtable = up::kStringVectorVtable;
    S3RE_CALL(up::kStringsBareDestroyTemp, watcom::StringVectorDestructor_40a280)(&keyedLines.lines, nullptr);
    self->selection_changed = 1;
}

bool NameIs(Group* group, const char* name) {
    String groupName;
    const Dword got = reinterpret_cast<std::uintptr_t>(group->GetName(&groupName));
    const bool same = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(got))->CompareText(name) == 0;
    EraseAndTidy(&groupName);
    return same;
}

// SwitchGroup(theme, +0x940, ""); `theme` is called after the string is built.
template <typename Theme>
void SwitchToTheme(CLobbyManager* self, Theme theme) {
    String empty;
    BuildEmpty(&empty, EmptyStart::kTidy);
    self->SwitchGroup(theme(), self->group940.get(), &empty);
    EraseAndTidy(&empty);
}

// 0x453770..0x453d63.
void UpdateMessageThemes(CLobbyManager* self, GroupVector& groups, GroupVector& themeGroups, Group* english,
                         const char* const* themes, String* text, StringVector& lines) {
    Group* const parent = self->group824.get();
    Group* const themeGroup = self->group940.get();
    Refresh(self, groups, parent);
    Refresh(self, groups, themeGroup);
    if (parent->IsValid() && !themeGroup->IsValid()) {
        AssignVector(themeGroups,
                     static_cast<const GroupVector*>(parent->GetGroups()));
        if (themeGroups.length != 0) {
            for (Dword i = 0; i < themeGroups.length; ++i) {
                const auto language = static_cast<std::int32_t>(self->language);
                if (language < up::kLanguages) {
                    // A negative language: the original reads its frame below the names (see the header).
                    const char* const name = language >= 0 ? themes[language] : nullptr;
                    Group* const theme = GroupAt(themeGroups, i);
                    if (name != nullptr && NameIs(theme, name)) {
                        SwitchToTheme(self, [&] { return GroupAt(themeGroups, i); });
                    }
                }
                if (NameIs(GroupAt(themeGroups, i), texts::kMessageThemesEnglish)) {
                    english->Assign(GroupAt(themeGroups, i));
                }
            }
            if (!themeGroup->IsValid()) {
                SwitchToTheme(self, [&] { return english; });
            }
        }
    }
    Dword key = 0;  // a frame leftover in the original when the selection is -1 (not read then)
    if (self->selected_index != -1) {
        key = IdAt(self, self->selected_index);
    }
    Group* const topics = self->group_a5c.get();
    Refresh(self, groups, topics);
    TakeIds(self, topics);
    if (self->selected_index != -1) {
        self->selected_index = FindId(self, &key);
    } else if (self->entries.length != 0) {
        const auto last = static_cast<std::int32_t>(self->entries.length - 1);
        self->selected_index = last;
        key = IdAt(self, last);
        self->selection_changed = 1;
    }
    if (self->selected_index == -1 || !FetchText(self, key, text, lines)) {
        return;
    }
    KeyedText keyedText;
    keyedText.key = key;
    keyedText.text.FromSubstrDefault(text, 0, kAllChars);
    watcom::SkipListOf(&self->texts)->BaseInsert(&keyedText);
    Destroy(&keyedText.text);
    KeyedLines keyedLines;
    keyedLines.key = key;
    S3RE_CALL(up::kLinesCopy, watcom::StringVector_CopyConstruct)(&keyedLines.lines, nullptr, &lines);
    watcom::SkipListOf(&self->text_lists)->BaseInsert(&keyedLines);
    S3RE_CALL(up::kLinesDestroy, watcom::StringVectorDestructor_409d50)(&keyedLines.lines, nullptr);
    if (self->selected_key != -1) {
        self->selected_index = FindId(self, &self->selected_key);  // the field itself, as the original
        self->selected_key = -1;
    }
    self->selection_changed = 1;
}

// 0x453d6a..0x454041.
void CollectChatMessages(CLobbyManager* self, ChatMessageVector& messages) {
    for (Dword i = 0; i < messages.length; ++i) {
        String first, second;
        BuildEmpty(&first, EmptyStart::kTidy);
        BuildEmpty(&second, EmptyStart::kTidy);
        GroupRecord entry{};  // what CGroupEntry() leaves unset is a frame leftover in the original
        const GroupRecord* const builtEntry = entry.ConstructEntry();
        const Dword id = MessageAt(messages, i)->GetMember4();
        msvc6::ObjectBytes<Group> group;
        group->ConstructFull(id, 0, &second, &first, 0, builtEntry, 0, 0);
        bool take = self->chat_group->IsSame(group.get());
        if (!take) {
            take = MessageAt(messages, i)->GetMember8() == 0;
        }
        group->Destroy();
        EraseAndTidy(&entry.address->host);
        EraseAndTidy(&second);
        EraseAndTidy(&first);
        if (take) {
            const ChatMessage* const message = MessageAt(messages, i);
            CallThis(up::kChatLogInsertAt, Addr(&self->chat_messages), self->chat_messages.length, Addr(message));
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
    GroupVector groups;
    S3RE_CALL(up::kGroupVectorBase, watcom::VectorConstructor_457f20)(&groups, nullptr, static_cast<std::uint32_t>(up::kInitialCapacity), static_cast<std::uint32_t>(up::kGrowBy));
    groups.vtable = up::kGroupVectorVtable;
    ChatMessageVector messages;
    S3RE_CALL(up::kMessageVectorBase, watcom::VectorConstructor_457fb0)(&messages, nullptr, static_cast<std::uint32_t>(up::kInitialCapacity), static_cast<std::uint32_t>(up::kGrowBy));
    messages.vtable = up::kMessageVectorVtable;
    GroupVector themeGroups;
    S3RE_CALL(up::kGroupVectorBase, watcom::VectorConstructor_457f20)(&themeGroups, nullptr, static_cast<std::uint32_t>(up::kInitialCapacity), static_cast<std::uint32_t>(up::kGrowBy));
    themeGroups.vtable = up::kGroupVectorVtable;
    String text;
    text.allocator = 0;  // an uninitialized frame byte in the original
    msvc6::String_Tidy(&text, nullptr, 0);
    StringVector lines;
    S3RE_CALL(up::kStringVectorBase, watcom::VectorConstructor_457ea0)(&lines, nullptr, static_cast<std::uint32_t>(up::kInitialCapacity), static_cast<std::uint32_t>(up::kGrowBy));
    lines.vtable = up::kStringVectorVtable;
    StatusMessage unused;
    S3RE_CALL(up::kZeroThreeDwords, Lobby_ZeroThreeDwords_5dc810)(&unused, nullptr);
    msvc6::ObjectBytes<Group> english{};  // CGroup() leaves bytes unset: frame leftovers in the original
    english->Construct();
    const char* const themes[up::kLanguages] = {
        texts::kMessageThemesGerman,  texts::kMessageThemesEnglish, texts::kMessageThemesItalian,
        texts::kMessageThemesFrench,  texts::kMessageThemesPolish,  texts::kMessageThemesSpanish,
        texts::kMessageThemesKorean,
    };

    LobbyClient* const client = self->client;
    {
        GroupVector temporary;
        AssignVector(groups, client->GetGroups(&temporary));
        temporary.vtable = up::kGroupVectorBaseVtable;
        S3RE_CALL(up::kGroupsBareDestroy, watcom::ElementVectorDestructor_44d690)(&temporary, nullptr);
    }
    {
        ChatMessageVector temporary;
        AssignVector(messages, client->TakeChatMessages(&temporary));
        temporary.vtable = up::kMessageVectorBaseVtable;
        S3RE_CALL(up::kMessagesBareDestroy, watcom::ElementVectorDestructor_44de40)(&temporary, nullptr);
    }
    Refresh(self, groups, self->lobby_group.get());
    switch (self->state) {
    case 1:
        UpdateSavegameTexts(self, groups, &text, lines);
        break;
    case 2:
        Refresh(self, groups, self->group13c.get());
        Refresh(self, groups, self->group258.get());
        break;
    case 3:
        Refresh(self, groups, self->chat_group.get());
        break;
    case 4:
        Refresh(self, groups, self->group5ac.get());
        for (Dword i = 0; i < self->zone_groups.length; ++i) {
            Refresh(self, groups, GroupAt(self->zone_groups, i));
        }
        break;
    case 5:
        Refresh(self, groups, self->game_group.get());
        break;
    case 6:
        UpdateMessageThemes(self, groups, themeGroups, english.get(), themes, &text, lines);
        break;
    default:
        break;
    }
    CollectChatMessages(self, messages);

    english->Destroy();
    lines.vtable = up::kStringVectorBareVtable;
    S3RE_CALL(up::kStringsBareDestroy, watcom::StringVectorDestructor_414770)(&lines, nullptr);
    EraseAndTidy(&text);
    themeGroups.vtable = up::kGroupVectorBareVtable;
    S3RE_CALL(up::kGroupsBareDestroy2, watcom::ElementVectorDestructor_458770)(&themeGroups, nullptr);
    messages.vtable = up::kMessageVectorBareVtable;
    S3RE_CALL(up::kMessagesBareDestroy2, watcom::ElementVectorDestructor_44dd10)(&messages, nullptr);
    groups.vtable = up::kGroupVectorBaseVtable;
    S3RE_CALL(up::kGroupsBareDestroy, watcom::ElementVectorDestructor_44d690)(&groups, nullptr);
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

namespace up {
// CLobbyManager fields.
constexpr std::uint32_t kOptionsData = 0x6d0;
constexpr std::uint32_t kOptionsCount = 0x6dc;
constexpr std::uint32_t kChatLog = 0xdc4;  // CChatMessage vector
constexpr std::uint32_t kLanguage = 0xde0;
constexpr std::uint32_t kIds = 0xde4;      // sorted dword vector: data +8, count +0x14
constexpr std::uint32_t kSelection = 0xe00;
constexpr std::uint32_t kPendingId = 0xf28;
constexpr std::uint32_t kChanged = 0xf2c;
constexpr std::uint32_t kVecData = 8;
constexpr std::uint32_t kVecCount = 0x14;
constexpr std::uint32_t kVecBytes = 0x1c;
constexpr std::uint32_t kFindSlot = 0xc;  // virtual slot 3: find(key, mode, &position)
}  // namespace up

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
