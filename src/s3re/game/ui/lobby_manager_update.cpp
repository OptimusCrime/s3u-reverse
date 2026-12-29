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
#include "game/ui/lobby_keyed_text.h"
#include "game/ui/game_settings_layout.h"
#include "game/call.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "game/ui/lobby_kit.h"
#include "game/ui/lobby_manager_layout.h"
#include "hooks.h"
#include "watcom/skip_list.h"
#include "watcom/skip_list_nodes.h"
#include "watcom/vector_lifetime.h"

#include <cstring>
#include <vector>

// The functions called here.
namespace s3re::game {
::s3re::game::lobby::StatusMessage* __fastcall LobbyClient_CStatusMessage_ConstructEmpty(::s3re::game::lobby::StatusMessage* self, void*);  // 0x5dc810
std::uint32_t __fastcall ChatMessageVector_InsertAt(watcom::VectorBase* self, void* edx, std::int32_t index,
                                                    const lobby::ChatMessage* value);  // 0x458ad0
}  // namespace s3re::game
namespace s3re::game::lobby {
struct Group;
struct GroupVector;
}  // namespace s3re::game::lobby
namespace s3re::game::ui {
std::uint32_t __fastcall CLobbyManager_RefreshGroupFromVector(s3re::game::CLobbyManager* self, void* edx, s3re::game::lobby::GroupVector* groups, s3re::game::lobby::Group* group);  // 0x4524c0
}  // namespace s3re::game::ui
namespace s3re::msvc6 {
struct String;
}  // namespace s3re::msvc6
namespace s3re::watcom {
struct VectorBase;
s3re::watcom::VectorBase* __fastcall StringVector_CopyConstruct(s3re::watcom::VectorBase* self, void*, const s3re::watcom::VectorBase* from);  // 0x409c40
std::uint32_t __fastcall StringVectorDestructor_409d50(s3re::watcom::VectorBase* self, void*);  // 0x409d50
std::uint32_t __fastcall StringVectorDestructor_40a280(s3re::watcom::VectorBase* self, void*);  // 0x40a280
std::uint32_t __fastcall StringVectorDestructor_414770(s3re::watcom::VectorBase* self, void*);  // 0x414770
s3re::watcom::VectorBase* __fastcall VectorConstructor_457ea0(s3re::watcom::VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);  // 0x457ea0
s3re::watcom::KeyedStringVector* __fastcall KeyedStringVector_Construct(s3re::watcom::KeyedStringVector* self, void*, const std::uint32_t* key, const s3re::watcom::VectorBase* value);  // 0x4582b0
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

// Callees.
S3RE_CODE_CONSTANT std::uintptr_t kZeroThreeDwords = S3RE_CODE(0x005dc810, LobbyClient_CStatusMessage_ConstructEmpty);
S3RE_CODE_CONSTANT std::uintptr_t kGetGroups = S3RE_CODE(0x005dd3d0, LobbyClient_CLobbyClient_GetGroups);
S3RE_CODE_CONSTANT std::uintptr_t kTakeChatMessages = S3RE_CODE(0x005dd4c0, LobbyClient_CLobbyClient_TakeChatMessages);
S3RE_CODE_CONSTANT std::uintptr_t kGroupsResize = S3RE_CODE(0x0044e400, LobbyGroupVector_Resize);
S3RE_CODE_CONSTANT std::uintptr_t kGroupsAssign = S3RE_CODE(0x0044e3c0, LobbyGroupVector_Assign);
S3RE_CODE_CONSTANT std::uintptr_t kMessagesResize = S3RE_CODE(0x0044e4c0, LobbyChatMessageVector_Resize);
S3RE_CODE_CONSTANT std::uintptr_t kMessagesAssign = S3RE_CODE(0x0044e480, LobbyChatMessageVector_Assign);
S3RE_CODE_CONSTANT std::uintptr_t kRefresh = S3RE_CODE(0x004524c0, CLobbyManager_RefreshGroupFromVector);   // CLobbyManager_RefreshGroupFromVector(groups, group)
S3RE_CODE_CONSTANT std::uintptr_t kIsSavegame = S3RE_CODE(0x004373c0, GameSettings_IsSavegame);
S3RE_CODE_CONSTANT std::uintptr_t kGetVectorD4 = S3RE_CODE(0x005db550, LobbyClient_CGroup_GetTextIds);
S3RE_CODE_CONSTANT std::uintptr_t kGetVectorB8 = S3RE_CODE(0x005db540, LobbyClient_CGroup_GetGroups);
S3RE_CODE_CONSTANT std::uintptr_t kIdsResize = S3RE_CODE(0x00437fe0, PtrVector_ResizeClampLength);
S3RE_CODE_CONSTANT std::uintptr_t kIdsAssign = S3RE_CODE(0x00463ab0, DwordVector_Assign);
S3RE_CODE_CONSTANT std::uintptr_t kIdsIndex = S3RE_CODE(0x00428ee0, PtrVector_Index);
S3RE_CODE_CONSTANT std::uintptr_t kDictFind = S3RE_CODE(0x0060bab0, WCSkipNonTempBase_BaseFind);
S3RE_CODE_CONSTANT std::uintptr_t kDictInsert = S3RE_CODE(0x0060bbe0, WCSkipNonTempBase_BaseInsert);
S3RE_CODE_CONSTANT std::uintptr_t kGetTextMessage = S3RE_CODE(0x005dd6e0, LobbyClient_CLobbyClient_GetTextMessage);
S3RE_CODE_CONSTANT std::uintptr_t kKeyedText = S3RE_CODE(0x00458060, LobbyKeyedText_Construct);
S3RE_CODE_CONSTANT std::uintptr_t kKeyedLines = S3RE_CODE(0x004582b0, KeyedStringVector_Construct);
S3RE_CODE_CONSTANT std::uintptr_t kGroupSlot = S3RE_CODE(0x0044d600, LobbyGroupVector_FixIndex);
S3RE_CODE_CONSTANT std::uintptr_t kGroupName = S3RE_CODE(0x005db130, LobbyClient_CGroup_GetName);
S3RE_CODE_CONSTANT std::uintptr_t kCompareChars = S3RE_CODE(0x0040a0e0, String_CompareText);
S3RE_CODE_CONSTANT std::uintptr_t kSwitchGroup = S3RE_CODE(0x00452120, CLobbyManager_SwitchGroup);
S3RE_CODE_CONSTANT std::uintptr_t kStringCopy = S3RE_CODE(0x00408cc0, String_FromSubstrDefault);
S3RE_CODE_CONSTANT std::uintptr_t kLinesCopy = S3RE_CODE(0x00409c40, StringVector_CopyConstruct);
S3RE_CODE_CONSTANT std::uintptr_t kLinesDestroy = S3RE_CODE(0x00409d50, StringVectorDestructor_409d50);
S3RE_CODE_CONSTANT std::uintptr_t kMessageSlot = S3RE_CODE(0x0044ddb0, LobbyChatMessageVector_FixIndex);
S3RE_CODE_CONSTANT std::uintptr_t kChatLogInsertAt = S3RE_CODE(0x00458ad0, ChatMessageVector_InsertAt);
}  // namespace up

// WCValOrderedVector<String>.
using StringVector = watcom::VectorBase;

void Refresh(CLobbyManager* self, GroupVector& groups, Group* group) {
    self->RefreshGroupFromVector(&groups, group);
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
    if (&self->entries != source) {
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
    if (!group->IsJoined()) {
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
    LobbyKeyedText keyedText;
    S3RE_CALL(up::kKeyedText, LobbyKeyedText_Construct)(&keyedText, nullptr, &key, text);
    watcom::SkipListOf(&self->texts)->BaseInsert(&keyedText);
    EraseAndTidy(&keyedText.text);
    watcom::KeyedStringVector keyedLines;  // an entry of `text_lists`
    S3RE_CALL(up::kKeyedLines, watcom::KeyedStringVector_Construct)(&keyedLines, nullptr, &key, &lines);
    watcom::SkipListOf(&self->text_lists)->BaseInsert(&keyedLines);
    watcom::DestroyVectorOf<watcom::WCValOrderedVector<msvc6::String>>(&keyedLines.value);
    self->selection_changed = 1;
}

bool NameIs(Group* group, const char* name) {
    String groupName;
    const bool same = group->GetName(&groupName)->CompareText(name) == 0;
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
    LobbyKeyedText keyedText;
    keyedText.key = key;
    keyedText.text.FromSubstrDefault(text, 0, kAllChars);
    watcom::SkipListOf(&self->texts)->BaseInsert(&keyedText);
    Destroy(&keyedText.text);
    watcom::KeyedStringVector keyedLines;  // an entry of `text_lists`
    keyedLines.key = key;
    S3RE_CALL(up::kLinesCopy, watcom::StringVector_CopyConstruct)(&keyedLines.value, nullptr, &lines);
    watcom::SkipListOf(&self->text_lists)->BaseInsert(&keyedLines);
    S3RE_CALL(up::kLinesDestroy, watcom::StringVectorDestructor_409d50)(&keyedLines.value, nullptr);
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
            S3RE_CALL(up::kChatLogInsertAt, ChatMessageVector_InsertAt)(
                &self->chat_messages, nullptr, static_cast<std::int32_t>(self->chat_messages.length), message);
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
    watcom::ConstructVectorOf<watcom::WCValSortedVector<lobby::Group>>(&groups, up::kInitialCapacity, up::kGrowBy);
    ChatMessageVector messages;
    watcom::ConstructVectorOf<watcom::WCValOrderedVector<lobby::ChatMessage>>(&messages, up::kInitialCapacity, up::kGrowBy);
    GroupVector themeGroups;
    watcom::ConstructVectorOf<watcom::WCValSortedVector<lobby::Group>>(&themeGroups, up::kInitialCapacity, up::kGrowBy);
    String text;
    text.allocator = 0;  // an uninitialized frame byte in the original
    msvc6::String_Tidy(&text, nullptr, 0);
    StringVector lines;
    watcom::ConstructVectorOf<watcom::WCValOrderedVector<msvc6::String>>(&lines, up::kInitialCapacity, up::kGrowBy);
    StatusMessage unused;
    S3RE_CALL(up::kZeroThreeDwords, LobbyClient_CStatusMessage_ConstructEmpty)(&unused, nullptr);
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
        watcom::DestroyVectorOf<watcom::WCValSortedVector<lobby::Group>>(&temporary);
    }
    {
        ChatMessageVector temporary;
        AssignVector(messages, client->TakeChatMessages(&temporary));
        watcom::DestroyVectorOf<watcom::WCValOrderedVector<lobby::ChatMessage>>(&temporary);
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
    watcom::DestroyVectorOf<watcom::WCValOrderedVector<msvc6::String>>(&lines);
    EraseAndTidy(&text);
    watcom::DestroyVectorOf<watcom::WCValSortedVector<lobby::Group>>(&themeGroups);
    watcom::DestroyVectorOf<watcom::WCValOrderedVector<lobby::ChatMessage>>(&messages);
    watcom::DestroyVectorOf<watcom::WCValSortedVector<lobby::Group>>(&groups);
    return 0;
}

}  // namespace s3re::game::ui
