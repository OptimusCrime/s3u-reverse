// The on-screen message lines and the chat input (re/logic_thread.md "Message lines and chat").

#include "game/logic/message_lines.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/tables.h"
#include "msvc6/characters.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kFeedbackMessage = 0x3d;  // the UI feedback ShowMessage pushes
constexpr std::int32_t kLifetime = 800;           // ticks a message stays
constexpr std::int32_t kLongLifetime = 1000000;   // kinds >= 250 (tutorial and system texts)
constexpr std::int32_t kLongLivedKinds = 250;
constexpr std::int32_t kHiddenKinds = 20;  // kinds below this don't keep the next line
constexpr std::uint32_t kKeyBackspace = 8;
constexpr std::uint32_t kKeyEnter = 13;

}  // namespace

// Shows a message on the screen (chat, notifications, tutorial texts) in the next line of the message area, for 800
// ticks (kinds from 250 on: 1,000,000). The lines are a ring filled backwards; for kinds below 20 (a player's colour)
// the line that comes next is emptied.
void CLogicThread_ShowMessage(CLogicThread* self, std::u16string text, std::int32_t kind) {
    self->PushUiFeedback(kFeedbackMessage);
    MessageLine& line = self->messages[self->message_index];
    line.text = text;
    MessageLine& current = self->messages[self->message_index];
    current.kind = kind;
    current.lifetime = kLifetime;
    current.dirty = 1;
    if (kind >= kLongLivedKinds) {
        current.lifetime = kLongLifetime;
    }
    const std::int32_t count = self->message_count;
    self->message_index = (count + self->message_index - 1) % count;
    if (kind < kHiddenKinds) {
        self->messages[self->message_index].lifetime = 0;
    }
}

// Handles a control key typed into the chat input: Backspace removes the last character (not the prompt), Enter is left
// to the caller (it sends the message).
std::uint32_t CLogicThread::ChatInputKey(std::uint32_t key) {
    if (key == kKeyEnter) {
        return 0;
    }
    if (key == kKeyBackspace && chat_text.size() > chat_prompt_length) {
        chat_text.pop_back();
    }
    chat_dirty = 1;
    return 1;
}

constexpr std::uint32_t kChatCharacters = 80;  // the chat text's limit (prompt included)

// Adds a typed character to the chat input (printable characters only, up to 80).
std::uint32_t CLogicThread::ChatInputChar(std::uint32_t character) {
    if (!msvc6::IsPrintable(static_cast<char16_t>(character))) {
        return 0;
    }
    if (chat_text.size() >= kChatCharacters) {
        return 1;
    }
    chat_text += static_cast<char16_t>(character);
    chat_dirty = 1;
    return 1;
}

// Copies a message line (text, time left, kind, redraw flag), e.g. into the draw data.
MessageLine* MessageLine_Assign(MessageLine* self, const MessageLine* x) {
    self->text = x->text;
    self->lifetime = x->lifetime;
    self->kind = x->kind;
    self->dirty = x->dirty;
    return self;
}

S3RE_FUNCTION(0x00523330, MessageLine_Assign);
S3RE_FUNCTION(0x0051e440, CLogicThread_ShowMessage);
S3RE_METHOD(0x0051e160, CLogicThread::ChatInputKey);
S3RE_METHOD(0x0051e2e0, CLogicThread::ChatInputChar);

}  // namespace s3re::game
