// The on-screen message lines and the chat input of CLogicThread
// (Volker\LogicDraw.cpp; fields in logic_thread_layout.h, re/logic_thread.md
// "Message lines and chat").
//
// CLogicThread::ShowMessage (0x0051e440): (std::wstring text by value,
//   kind) thiscall, ret 0x14; 9 callers. PushUiFeedback(0x3d) first; the
//   current line (+0x414 + 0x1c * message_index) gets the text (an inlined
//   assign(text, 0, npos): a full copy shares the buffer when its count
//   byte is below 0xfe, otherwise _Grow(count, true) and a copy; the
//   self-assignment branch 0x51e499.. can't run, the text is a stack
//   argument), the kind, a lifetime of 800 ticks (1,000,000 for kinds >=
//   250) and the dirty flag. message_index moves back by one (signed,
//   (count + index - 1) % count; a count of 0 faults as in the original);
//   for kinds below 20 the new current line's lifetime becomes 0. Last the
//   argument is destroyed (inlined: a shared buffer loses a reference,
//   otherwise it is freed). EAX not used by the callers (one reads AL of
//   its own later).
// CLogicThread::ChatInputKey (0x0051e160): (key) thiscall, ret 4, AL. Enter
//   (13): returns 0 and changes nothing. Backspace (8) with more text than
//   the prompt (+0x400 > +0x40c): the chat text (+0x3f8) becomes its first
//   length - 1 characters (a local std::wstring whose allocator byte is the
//   key's low byte gets assign(chat, 0, length - 1) 0x428400; then the
//   inlined chat.assign(local, 0, npos) as in ShowMessage, the local
//   destroyed). Every key but Enter sets the dirty flag +0x410 and returns
//   1. Upper bytes of EAX are the caller's / a callee's in the original;
//   ours are 0.
// MessageLine::Assign (0x00523330; operator=, wip/logic-r4): (const
//   MessageLine& x) thiscall, ret 4, EAX = this: text = x.text (the inlined
//   assign(x, 0, npos), its self-assignment path included), then lifetime,
//   kind and dirty copied. Used by PrepareDrawData for the draw data's
//   message lines.
// CLogicThread::ChatInputChar (0x0051e2e0; wip/logic-r8): (character)
//   thiscall, ret 4, AL. A character that iswctype (0x61fe44) finds
//   printable (mask 0x157: alpha, digit, punctuation, blank) and not a
//   control character (0x20): with fewer than 80 characters in the chat
//   text, a local wstring (allocator byte = the character's low byte) gets
//   assign(1, c) (0x428610), the chat text becomes chat + it (operator+
//   0x429600, then the inlined assign(sum, 0, npos)), both temporaries are
//   destroyed (inlined) and the dirty flag set; returns 1 (also when the
//   text is full, unchanged). Other characters return 0. EAX's upper bytes
//   are left over in the original; callers read AL.
// The inlined assign(x, 0, npos) of all three is std::wstring::assign
// 0x428400's x != this path; ours calls that function (verified).

#include "game/call.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/tables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/wstring.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacement called here (S3RE_CALL, game/call.h).
// msvc6/host_crt_locale.cpp
std::int32_t __cdecl HostCrt_Iswctype(std::uint32_t wide, std::uint32_t mask);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).

namespace {

using msvc6::WString;

constexpr std::uintptr_t kPushUiFeedback = 0x0053f560;  // CLogicThread::PushUiFeedback(value)
constexpr std::uint32_t kFeedbackMessage = 0x3d;        // the UI feedback ShowMessage pushes
constexpr std::int32_t kLifetime = 800;                 // ticks a message stays
constexpr std::int32_t kLongLifetime = 1000000;         // kinds >= 250 (tutorial and system texts)
constexpr std::int32_t kLongLivedKinds = 250;
constexpr std::int32_t kHiddenKinds = 20;               // kinds below this don't keep the next line
constexpr std::uint32_t kKeyBackspace = 8;
constexpr std::uint32_t kKeyEnter = 13;
constexpr std::uint8_t kFrozen = 0xff;

WString* TextOf(MessageLine& line) {
    return &line.text;
}

void Assign(WString* self, const WString* x, std::uint32_t pos, std::uint32_t n) {
    self->AssignSubstr(x, pos, n);
}

// ~wstring as these functions inline it: one reference less of a shared
// buffer, else operator delete(ptr - 2).
void DestroyText(const WString& s) {
    if (s.ptr == nullptr) {
        return;
    }
    std::uint8_t& count = s.ReferenceCount();
    if (count != 0 && count != kFrozen) {
        count = static_cast<std::uint8_t>(count - 1);
    } else {
        msvc6::GameOperatorDelete(s.Block());
    }
}

}  // namespace

// Purpose: Shows a message on the screen (chat, notifications, tutorial
// texts) in the next line of the message area.
void __fastcall CLogicThread_ShowMessage(CLogicThread* self, void*, WString text, std::int32_t kind) {
    self->PushUiFeedback(kFeedbackMessage);
    MessageLine& line = self->messages[self->message_index];
    Assign(TextOf(line), &text, 0, g_wstringNpos);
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
    DestroyText(text);
}

// Purpose: Handles a control key typed into the chat input: Backspace
// removes the last character (not the prompt), Enter is left to the
// caller (it sends the message).
std::uint32_t __fastcall CLogicThread_ChatInputKey(CLogicThread* self, void*, std::uint32_t key) {
    if (key == kKeyEnter) {
        return 0;
    }
    if (key == kKeyBackspace && self->chat_text.len > self->chat_prompt_length) {
        WString shorter{};
        shorter.allocator = static_cast<std::uint8_t>(key);  // (the key argument's byte, as in the original)
        Assign(&shorter, &self->chat_text, 0, self->chat_text.len - 1);
        Assign(&self->chat_text, &shorter, 0, g_wstringNpos);
        DestroyText(shorter);
    }
    self->chat_dirty = 1;
    return 1;
}

S3RE_CODE_CONSTANT std::uintptr_t kIswctype = S3RE_CODE(0x0061fe44, HostCrt_Iswctype);      // the CRT's iswctype(c, mask)
constexpr std::uintptr_t kWideConcat = 0x00429600;    // operator+(const wstring&, const wstring&), cdecl
constexpr std::uint32_t kPrintable = 0x157;           // _ALPHA | _DIGIT | _PUNCT | _BLANK
constexpr std::uint32_t kControl = 0x20;              // _CONTROL
constexpr std::uint32_t kChatCharacters = 80;         // the chat text's limit (prompt included)

// Purpose: Adds a typed character to the chat input (printable characters
// only, up to 80).
std::uint32_t __fastcall CLogicThread_ChatInputChar(CLogicThread* self, void*, std::uint32_t character) {
    const auto hasKind = S3RE_CALL(kIswctype, msvc6::HostCrt_Iswctype);
    if (hasKind(character, kPrintable) == 0 || hasKind(character, kControl) != 0) {
        return 0;
    }
    if (self->chat_text.len >= kChatCharacters) {
        return 1;
    }
    WString typed{};
    typed.allocator = static_cast<std::uint8_t>(character);
    typed.AssignRepeat(1, character);
    WString joined;
    const WString* sum = S3RE_CALL(kWideConcat, msvc6::WString_Concat)(&joined, &self->chat_text, &typed);
    Assign(&self->chat_text, sum, 0, g_wstringNpos);
    DestroyText(joined);
    DestroyText(typed);
    self->chat_dirty = 1;
    return 1;
}

// Purpose: Copies a message line (text, time left, kind, redraw flag), e.g.
// into the draw data.
MessageLine* __fastcall MessageLine_Assign(MessageLine* self, void*, const MessageLine* x) {
    Assign(TextOf(*self), &x->text, 0, g_wstringNpos);
    self->lifetime = x->lifetime;
    self->kind = x->kind;
    self->dirty = x->dirty;
    return self;
}

using MessageLineAssignFn = decltype(&MessageLine_Assign);
S3RE_HOOK(0x00523330, MessageLine_Assign, MessageLineAssignFn, Original_MessageLine_Assign, MessageLine_Assign);
using ShowMessageFn = decltype(&CLogicThread_ShowMessage);
S3RE_HOOK(0x0051e440, CLogicThread_ShowMessage, ShowMessageFn, Original_CLogicThread_ShowMessage,
          CLogicThread_ShowMessage);
using ChatInputKeyFn = decltype(&CLogicThread_ChatInputKey);
S3RE_HOOK(0x0051e160, CLogicThread_ChatInputKey, ChatInputKeyFn, Original_CLogicThread_ChatInputKey,
          CLogicThread_ChatInputKey);
using ChatInputCharFn = decltype(&CLogicThread_ChatInputChar);
S3RE_HOOK(0x0051e2e0, CLogicThread_ChatInputChar, ChatInputCharFn, Original_CLogicThread_ChatInputChar,
          CLogicThread_ChatInputChar);

}  // namespace s3re::game
