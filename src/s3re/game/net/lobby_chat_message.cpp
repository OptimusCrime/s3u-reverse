// LobbyClient::CChatMessage's constructor and destructor (Dirk\
// lobbyclient.cpp; layout lobby::ChatMessage in lobby_client_layout.h).
// thiscall; names are ours.
//
// CChatMessage(unk04, unk08, const string& text, unk1c) (0x005dc210, was
//   CChatMessage_5dc210) ret 0x10: unk08, unk04; the text made empty
//   (allocator byte: the low byte of unk04, from its stack slot) and
//   assigned (inlined assign(text, 0, npos), as msvc6::String_AssignSubstr);
//   the vtable 0x657184; unk1c. No exception frame. EAX = this.
// ~CChatMessage (0x005dc350): the vtable; the text erased (inlined _Split
//   and erase(0, npos)) and released (inlined _Tidy(true)). EAX: that
//   _Tidy's (msvc6::detail::TidyFreeReturningEax). Unwinding (0x64b988,
//   state 0): _Tidy(true) 0x401d20 on the text.

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using lobby::ChatMessage;
using msvc6::String;

using ChatDestroyFn = std::uint32_t(__fastcall*)(s3re::game::lobby::ChatMessage* self, void* edx);

lobby::ChatMessage* __fastcall LobbyClient_CChatMessage_ConstructFull(s3re::game::lobby::ChatMessage* self, void* edx, std::uint32_t unk04,
                                                            std::uint32_t unk08, const String* text,
                                                            std::uint32_t unk1c);
void __fastcall LobbyClient_CChatMessage_Destroy(s3re::game::lobby::ChatMessage* self, void* edx);

namespace {

// The inlined string copy constructor (the 3 bytes after the allocator byte
// stay untouched).
void CopyText(String* to, const String* from, std::uint8_t allocator) {
    to->allocator = allocator;
    to->ptr = nullptr;
    to->len = 0;
    to->res = 0;
    msvc6::String_AssignSubstr(to, nullptr, from, 0, msvc6::detail::Npos());
}

void DestroyText(String* text) {
    msvc6::detail::Erase(text, 0, msvc6::detail::Npos());
    msvc6::detail::TidyFreeReturningEax(text);
}

}  // namespace

using ChatConstructFn = decltype(&LobbyClient_CChatMessage_ConstructFull);
S3RE_HOOK(0x005dc210, LobbyClient_CChatMessage_ConstructFull, ChatConstructFn,
          Original_LobbyClient_CChatMessage_ConstructFull, LobbyClient_CChatMessage_ConstructFull);
S3RE_HOOK(0x005dc350, LobbyClient_CChatMessage_Destroy, decltype(&LobbyClient_CChatMessage_Destroy), Original_LobbyClient_CChatMessage_Destroy,
          LobbyClient_CChatMessage_Destroy);

// Purpose: builds a lobby chat message record (a line of chat text and
// its sender/channel fields).
lobby::ChatMessage* __fastcall LobbyClient_CChatMessage_ConstructFull(s3re::game::lobby::ChatMessage* self, void* /*edx*/, std::uint32_t unk04,
                                                            std::uint32_t unk08, const String* text,
                                                            std::uint32_t unk1c) {
    msvc6::ConstructKeepingVtableWordOnThrow(
        self, [&] { ::new (self) lobby::ChatMessage(unk04, unk08, text, unk1c); });
    return self;
}

lobby::ChatMessage::ChatMessage(std::uint32_t unk04_, std::uint32_t unk08_, const String* text_,
                                std::uint32_t unk1c_) {
    S3RE_ORIGINAL_VTABLE(this, kCChatMessage);  // the original stores it after the text
    unk08 = unk08_;
    unk04 = unk04_;
    CopyText(&text, text_, static_cast<std::uint8_t>(unk04_));
    unk1c = unk1c_;
}

lobby::ChatMessage::ChatMessage(const ChatMessage& other, std::uint8_t allocator) {
    S3RE_ORIGINAL_VTABLE(this, kCChatMessage);  // the original stores it after the text
    unk04 = other.unk04;
    unk08 = other.unk08;
    CopyText(&text, &other.text, allocator);
    unk1c = other.unk1c;
}

lobby::ChatMessage::ChatMessage(std::uint8_t allocator) {
    S3RE_ORIGINAL_VTABLE(this, kCChatMessage);
    unk04 = 0;
    unk08 = 0;
    text.allocator = allocator;
    text.ptr = nullptr;
    text.len = 0;
    text.res = 0;
}

// Purpose: destroys a lobby chat message record.
void __fastcall LobbyClient_CChatMessage_Destroy(s3re::game::lobby::ChatMessage* self, void* /*edx*/) {
    self->ChatMessage::~ChatMessage();
}

lobby::ChatMessage::~ChatMessage() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCChatMessage);
    S3RE_TRY {
        DestroyText(&text);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            text.TidyFree();
        }
    } S3RE_END;
}

}  // namespace s3re::game
