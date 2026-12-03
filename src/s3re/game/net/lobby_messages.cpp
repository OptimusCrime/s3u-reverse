// Constructors of the lobby client's request messages (Lobby::CLM*,
// Dirk\Lobby.cpp): each builds a Lobby::CLMGeneric with its message id
// (0x601e80), stores its own vtable and appends its fields with the
// protocol's appenders (Dirk\protocol.cpp, called as the original's code):
//   AppendField 0x6027f0 (this, const void* p, n) ret 8: header size += n,
//     then the n bytes;
//   AppendDword 0x6038e0 (this, value) ret 4: AppendField(&value, 4);
//   AppendString 0x602830 (this, const string&) ret 4: the characters and
//     the terminating zero (the static empty string 0x6553a0 when the string
//     has no buffer).
// All thiscall, EAX = this. Fields in append order:
//   CLMLogon (0x005e1d50; id 7) (user, password, version, serial) ret 0x10:
//     dword 14, string user, string password, dword version, string serial.
//     (Argument names: probable; the logon request of the lobby client.)
//   CLMResult (0x005e1dd0; id 9) (a, b) ret 8: dword a, dword b.
//   CLMLogout (0x005e22d0; id 10) (): no fields, no exception frame.
//   CLMChatMessage2 (0x005e2ad0; id 30) (a, b, text, d) ret 0x10: dword a,
//     dword b, dword d, string text.
//   CLMChatCommand (0x005e2c80; id 34) (a, text, c) ret 0xc: dword a,
//     dword c, string text.
//   CLMRemoveGroupFromGroup (0x005e4900; id 16) and
//   CLMRemovePlayerFromGroup (0x005e7af0; id 13) (a, b) ret 8:
//     AppendField(&a, 4), AppendField(&b, 4) (the arguments' own bytes).
//   CLMCheckFileVersion (0x005e8380; id 17) (a, b, c) ret 0xc: three dwords.
//   CLMGetTextMessage (0x005ea2c0; id 22) and CLMGetImageList (0x005ebf50;
//     id 29) (a) ret 4: dword a.
// An exception while appending (out of memory) destroys the CLMGeneric
// (~CLMGeneric 0x602190) on the way out; ours does it in an SEH filter that
// lets the exception pass on (the original's unwinding does it a little
// later, before the catching handler runs either way).

#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <iterator>

namespace s3re::game {

std::uint32_t __fastcall Lobby_CLMGeneric_Construct(void* self, void* edx, std::uint32_t id);
std::uint32_t __fastcall Lobby_CLMGeneric_Destroy(void* self, void* edx);

namespace {

using msvc6::String;

constexpr std::uintptr_t kAppendField = 0x006027f0;
constexpr std::uintptr_t kAppendDword = 0x006038e0;
constexpr std::uintptr_t kAppendString = 0x00602830;

constexpr std::uint32_t kLogonFormat = 14;  // CLMLogon's first field (probably the request's format version)

enum LobbyMessageId : std::uint32_t {
    kIdLogon = 7,
    kIdResult = 9,
    kIdLogout = 10,
    kIdRemovePlayerFromGroup = 13,
    kIdRemoveGroupFromGroup = 16,
    kIdCheckFileVersion = 17,
    kIdGetTextMessage = 22,
    kIdGetImageList = 29,
    kIdChatMessage2 = 30,
    kIdChatCommand = 34,
};

void AppendField(void* self, const void* bytes, std::uint32_t size) {
    reinterpret_cast<void(__fastcall*)(void*, void*, const void*, std::uint32_t)>(kAppendField)(self, nullptr, bytes,
                                                                                               size);
}

void AppendDword(void* self, std::uint32_t value) {
    reinterpret_cast<void(__fastcall*)(void*, void*, std::uint32_t)>(kAppendDword)(self, nullptr, value);
}

void AppendString(void* self, const String* text) {
    reinterpret_cast<void(__fastcall*)(void*, void*, const String*)>(kAppendString)(self, nullptr, text);
}

int DestroyAndPass(void* self) {
    Lobby_CLMGeneric_Destroy(self, nullptr);
    return EXCEPTION_CONTINUE_SEARCH;
}

// The shared shape: CLMGeneric(id), the vtable, then `fields` under the
// exception frame that destroys the CLMGeneric.
template <typename Fields>
void* Build(void* self, std::uint32_t id, std::uint32_t vtable, Fields fields) {
    Lobby_CLMGeneric_Construct(self, nullptr, id);
    *static_cast<std::uint32_t*>(self) = vtable;
    __try {
        fields();
    } __except (DestroyAndPass(self)) {
    }
    return self;
}

}  // namespace

// Purpose: Builds the lobby logon request (user name, password, version and
// serial number, probably), sent when the player logs on to the lobby server.
void* __fastcall Lobby_CLMLogon_Construct(void* self, void*, const String* user, const String* password,
                                          std::uint32_t version, const String* serial) {
    return Build(self, kIdLogon, vtables::kCLMLogon, [&] {
        AppendDword(self, kLogonFormat);
        AppendString(self, user);
        AppendString(self, password);
        AppendDword(self, version);
        AppendString(self, serial);
    });
}

// Purpose: Builds the lobby's "result" message (two values).
void* __fastcall Lobby_CLMResult_Construct(void* self, void*, std::uint32_t a, std::uint32_t b) {
    return Build(self, kIdResult, vtables::kCLMResult, [&] {
        AppendDword(self, a);
        AppendDword(self, b);
    });
}

// Purpose: Builds the lobby logout request (no fields).
void* __fastcall Lobby_CLMLogout_Construct(void* self, void*) {
    Lobby_CLMGeneric_Construct(self, nullptr, kIdLogout);
    *static_cast<std::uint32_t*>(self) = vtables::kCLMLogout;
    return self;
}

// Purpose: Builds a lobby chat message (three values and the text).
void* __fastcall Lobby_CLMChatMessage2_Construct(void* self, void*, std::uint32_t a, std::uint32_t b,
                                                 const String* text, std::uint32_t d) {
    return Build(self, kIdChatMessage2, vtables::kCLMChatMessage2, [&] {
        AppendDword(self, a);
        AppendDword(self, b);
        AppendDword(self, d);
        AppendString(self, text);
    });
}

// Purpose: Builds a lobby chat command (two values and the command text).
void* __fastcall Lobby_CLMChatCommand_Construct(void* self, void*, std::uint32_t a, const String* text,
                                                std::uint32_t c) {
    return Build(self, kIdChatCommand, vtables::kCLMChatCommand, [&] {
        AppendDword(self, a);
        AppendDword(self, c);
        AppendString(self, text);
    });
}

// Purpose: Builds the request that removes a lobby group from another
// group (the two ids).
void* __fastcall Lobby_CLMRemoveGroupFromGroup_Construct(void* self, void*, std::uint32_t a, std::uint32_t b) {
    return Build(self, kIdRemoveGroupFromGroup, vtables::kCLMRemoveGroupFromGroup, [&] {
        AppendField(self, &a, sizeof(a));
        AppendField(self, &b, sizeof(b));
    });
}

// Purpose: Builds the request that removes a player from a lobby group
// (the two ids).
void* __fastcall Lobby_CLMRemovePlayerFromGroup_Construct(void* self, void*, std::uint32_t a, std::uint32_t b) {
    return Build(self, kIdRemovePlayerFromGroup, vtables::kCLMRemovePlayerFromGroup, [&] {
        AppendField(self, &a, sizeof(a));
        AppendField(self, &b, sizeof(b));
    });
}

// Purpose: Builds the request that checks a file's version with the lobby
// server (three values).
void* __fastcall Lobby_CLMCheckFileVersion_Construct(void* self, void*, std::uint32_t a, std::uint32_t b,
                                                     std::uint32_t c) {
    return Build(self, kIdCheckFileVersion, vtables::kCLMCheckFileVersion, [&] {
        AppendDword(self, a);
        AppendDword(self, b);
        AppendDword(self, c);
    });
}

// Purpose: Builds the request for a text message of the lobby server (its id).
void* __fastcall Lobby_CLMGetTextMessage_Construct(void* self, void*, std::uint32_t id) {
    return Build(self, kIdGetTextMessage, vtables::kCLMGetTextMessage, [&] { AppendDword(self, id); });
}

// Purpose: Builds the request for the lobby server's image list (one value).
void* __fastcall Lobby_CLMGetImageList_Construct(void* self, void*, std::uint32_t value) {
    return Build(self, kIdGetImageList, vtables::kCLMGetImageList, [&] { AppendDword(self, value); });
}

using LogonFn = void*(__fastcall*)(void*, void*, const String*, const String*, std::uint32_t, const String*);
using TwoFn = void*(__fastcall*)(void*, void*, std::uint32_t, std::uint32_t);
using NoneFn = void*(__fastcall*)(void*, void*);
using ChatMessageFn = void*(__fastcall*)(void*, void*, std::uint32_t, std::uint32_t, const String*, std::uint32_t);
using ChatCommandFn = void*(__fastcall*)(void*, void*, std::uint32_t, const String*, std::uint32_t);
using ThreeFn = void*(__fastcall*)(void*, void*, std::uint32_t, std::uint32_t, std::uint32_t);
using OneFn = void*(__fastcall*)(void*, void*, std::uint32_t);

S3RE_HOOK(0x005e1d50, Lobby_CLMLogon_Construct, LogonFn, Original_Lobby_CLMLogon_Construct, Lobby_CLMLogon_Construct);
S3RE_HOOK(0x005e1dd0, Lobby_CLMResult_Construct, TwoFn, Original_Lobby_CLMResult_Construct,
          Lobby_CLMResult_Construct);
S3RE_HOOK(0x005e22d0, Lobby_CLMLogout_Construct, NoneFn, Original_Lobby_CLMLogout_Construct,
          Lobby_CLMLogout_Construct);
S3RE_HOOK(0x005e2ad0, Lobby_CLMChatMessage2_Construct, ChatMessageFn, Original_Lobby_CLMChatMessage2_Construct,
          Lobby_CLMChatMessage2_Construct);
S3RE_HOOK(0x005e2c80, Lobby_CLMChatCommand_Construct, ChatCommandFn, Original_Lobby_CLMChatCommand_Construct,
          Lobby_CLMChatCommand_Construct);
S3RE_HOOK(0x005e4900, Lobby_CLMRemoveGroupFromGroup_Construct, TwoFn,
          Original_Lobby_CLMRemoveGroupFromGroup_Construct, Lobby_CLMRemoveGroupFromGroup_Construct);
S3RE_HOOK(0x005e7af0, Lobby_CLMRemovePlayerFromGroup_Construct, TwoFn,
          Original_Lobby_CLMRemovePlayerFromGroup_Construct, Lobby_CLMRemovePlayerFromGroup_Construct);
S3RE_HOOK(0x005e8380, Lobby_CLMCheckFileVersion_Construct, ThreeFn, Original_Lobby_CLMCheckFileVersion_Construct,
          Lobby_CLMCheckFileVersion_Construct);
S3RE_HOOK(0x005ea2c0, Lobby_CLMGetTextMessage_Construct, OneFn, Original_Lobby_CLMGetTextMessage_Construct,
          Lobby_CLMGetTextMessage_Construct);
S3RE_HOOK(0x005ebf50, Lobby_CLMGetImageList_Construct, OneFn, Original_Lobby_CLMGetImageList_Construct,
          Lobby_CLMGetImageList_Construct);

// ---------------------------------------------------------------------------
// Tests: each constructor run by the original and ours on objects with the
// same random bytes, with the same random dword arguments and strings
// (random texts, some empty without a buffer). Compared: EAX (the object),
// the object's vtable, reserved and used sizes and the message bytes; the
// message blocks are freed with ~CLMGeneric afterwards.
// ---------------------------------------------------------------------------

namespace {

struct Message {
    std::uint32_t vtable;
    std::uint8_t* data;
    std::uint32_t reserved;
    std::uint32_t used;
};
static_assert(sizeof(Message) == 0x10);
struct MessageObject {
    std::uint32_t vtable;
    Message block;
};
static_assert(sizeof(MessageObject) == 0x14);

struct Inputs {
    std::uint32_t d[4];
    String s[3];
};

String MakeText(test::Context& ctx, char* storage) {
    String text{};
    if (ctx.rng().Chance(1, 6)) {
        return text;  // no buffer: the static empty string is appended
    }
    const std::uint32_t length = ctx.rng().Below(40);
    for (std::uint32_t k = 0; k < length; ++k) {
        storage[k] = static_cast<char>(1 + ctx.rng().Below(255));
    }
    storage[length] = 0;
    text.ptr = storage;
    text.len = length;
    text.res = length;
    return text;
}

using Runner = void* (*)(bool original, void* self, const Inputs& in);

template <typename Fn>
Fn Pick(bool original, Fn originalFn, Fn ours) {
    return original ? originalFn : ours;
}

void* RunLogon(bool o, void* self, const Inputs& in) {
    return Pick<LogonFn>(o, Original_Lobby_CLMLogon_Construct, &Lobby_CLMLogon_Construct)(self, nullptr, &in.s[0],
                                                                                          &in.s[1], in.d[0], &in.s[2]);
}
void* RunResult(bool o, void* self, const Inputs& in) {
    return Pick<TwoFn>(o, Original_Lobby_CLMResult_Construct, &Lobby_CLMResult_Construct)(self, nullptr, in.d[0],
                                                                                         in.d[1]);
}
void* RunLogout(bool o, void* self, const Inputs&) {
    return Pick<NoneFn>(o, Original_Lobby_CLMLogout_Construct, &Lobby_CLMLogout_Construct)(self, nullptr);
}
void* RunChatMessage(bool o, void* self, const Inputs& in) {
    return Pick<ChatMessageFn>(o, Original_Lobby_CLMChatMessage2_Construct, &Lobby_CLMChatMessage2_Construct)(
        self, nullptr, in.d[0], in.d[1], &in.s[0], in.d[2]);
}
void* RunChatCommand(bool o, void* self, const Inputs& in) {
    return Pick<ChatCommandFn>(o, Original_Lobby_CLMChatCommand_Construct, &Lobby_CLMChatCommand_Construct)(
        self, nullptr, in.d[0], &in.s[0], in.d[1]);
}
void* RunRemoveGroup(bool o, void* self, const Inputs& in) {
    return Pick<TwoFn>(o, Original_Lobby_CLMRemoveGroupFromGroup_Construct,
                       &Lobby_CLMRemoveGroupFromGroup_Construct)(self, nullptr, in.d[0], in.d[1]);
}
void* RunRemovePlayer(bool o, void* self, const Inputs& in) {
    return Pick<TwoFn>(o, Original_Lobby_CLMRemovePlayerFromGroup_Construct,
                       &Lobby_CLMRemovePlayerFromGroup_Construct)(self, nullptr, in.d[0], in.d[1]);
}
void* RunCheckFileVersion(bool o, void* self, const Inputs& in) {
    return Pick<ThreeFn>(o, Original_Lobby_CLMCheckFileVersion_Construct, &Lobby_CLMCheckFileVersion_Construct)(
        self, nullptr, in.d[0], in.d[1], in.d[2]);
}
void* RunGetTextMessage(bool o, void* self, const Inputs& in) {
    return Pick<OneFn>(o, Original_Lobby_CLMGetTextMessage_Construct, &Lobby_CLMGetTextMessage_Construct)(
        self, nullptr, in.d[0]);
}
void* RunGetImageList(bool o, void* self, const Inputs& in) {
    return Pick<OneFn>(o, Original_Lobby_CLMGetImageList_Construct, &Lobby_CLMGetImageList_Construct)(self, nullptr,
                                                                                                       in.d[0]);
}

const Runner kRunners[] = {&RunLogon,       &RunResult,       &RunLogout,           &RunChatMessage,
                           &RunChatCommand, &RunRemoveGroup,  &RunRemovePlayer,     &RunCheckFileVersion,
                           &RunGetTextMessage, &RunGetImageList};

int CompareMessages(test::Context& ctx, const Runner* runners, int count, int cases) {
    int failures = 0;
    char texts[3][48];
    for (int i = 0; i < cases && failures < 3; ++i) {
        const int which = static_cast<int>(ctx.rng().Below(static_cast<std::uint32_t>(count)));
        Inputs in{};
        for (std::uint32_t& d : in.d) {
            d = ctx.rng().Next32();
        }
        for (int k = 0; k < 3; ++k) {
            in.s[k] = MakeText(ctx, texts[k]);
        }
        MessageObject a{}, b{};
        ctx.rng().Fill(&a, sizeof(a));
        b = a;
        void* ra = kRunners[which](true, &a, in);
        void* rb = runners[which](false, &b, in);
        bool same = S3RE_EXPECT(ra == &a && rb == &b);
        same &= S3RE_EXPECT_EQ(a.vtable, b.vtable);
        same &= S3RE_EXPECT_EQ(a.block.vtable, b.block.vtable);
        same &= S3RE_EXPECT_EQ(a.block.reserved, b.block.reserved);
        same &= S3RE_EXPECT_EQ(a.block.used, b.block.used);
        if (same && a.block.used != 0) {
            same &= S3RE_EXPECT_MEM_EQ(a.block.data, b.block.data, a.block.used);
        }
        Lobby_CLMGeneric_Destroy(&a, nullptr);
        Lobby_CLMGeneric_Destroy(&b, nullptr);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, constructor %d", i, which);
            ++failures;
        }
    }
    return failures;
}

// Wrong: CLMChatCommand appends the text before the second value.
void* RunWrongChatCommand(bool, void* self, const Inputs& in) {
    return Build(self, kIdChatCommand, vtables::kCLMChatCommand, [&] {
        AppendDword(self, in.d[0]);
        AppendString(self, &in.s[0]);
        AppendDword(self, in.d[1]);
    });
}

}  // namespace

S3RE_TEST(LobbyMessages_MatchOriginal) {
    CompareMessages(ctx, kRunners, static_cast<int>(std::size(kRunners)), 6000);
}

S3RE_TEST(LobbyMessages_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Runner runners[std::size(kRunners)];
    std::copy(std::begin(kRunners), std::end(kRunners), runners);
    runners[4] = &RunWrongChatCommand;
    S3RE_EXPECT(CompareMessages(probe, runners, static_cast<int>(std::size(runners)), 3000) > 0);
}

}  // namespace s3re::game
