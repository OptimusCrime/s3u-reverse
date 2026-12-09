// Functions that only adjust `this` (ECX) and jump to another function
// (final round s3, 2026-12-09). The compiler made them; each is 5..8 bytes
// followed by int 3 or nop padding, which Detours uses (CLAUDE.md "Detours
// and tiny functions"). The jump is a tail call: the target returns to our
// caller with the stack arguments popped, so ours call the target at its
// S3.EXE address (reaching our replacement there, which is installed for
// every target) and return its EAX unchanged.
//
// vtordisp thunks, `sub ecx, [ecx-8]; jmp target`: slot 0 (the deleting
// destructor, (flags) ret 4 -> this) of a virtual base's vtable in a class
// that overrides the destructor. The dword 8 bytes before the pointer the
// thunk gets is the vtordisp, the distance by which the virtual base was
// moved from where the overriding class expects it; the thunk subtracts it
// and continues in the class's deleting destructor, which is `target`, the
// function right after the thunk:
//   0x0040a810 CConsoleThread              -> 0x40a820
//   0x00466230 Menus::priv::CFTPThread     -> 0x466240
//   0x005b8750 DirectX::CGameApp           -> 0x5b8760
//   0x005b8820 DirectX::CGameAppDraw       -> 0x5b8830
//   0x005b90f0 DirectX::CApplication       -> 0x5b9100
//   0x005e1680 LobbyClient::priv::CHelperThread -> 0x5e1690
//   0x00610190 Win32::CApplication         -> 0x6101a0
//   0x00610200 Win32::CMessagedThread      -> 0x610210
//   0x006102a0 Win32::CWindowedApp         -> 0x6102b0
// Adjustor thunks, `add ecx, 4; jmp target`: a member or base at +4 handled
// by a function of its own class (no stack arguments):
//   0x004a5b40 -> Win32::CWin32Handle::~CWin32Handle 0x60beb0 (called from
//              the unwind funclets 0x6416d6 / 0x641706: a handle member at +4)
//   0x005c3730 -> DirectX::CDirectSoundBuffer::~CDirectSoundBuffer 0x5c1fe0
//              (the Watcom skip list of sound effect buffers, 0x5c35d1)
//   0x00601500 -> Folded_GetMember4 0x618250: the dword at +8 (0x5cbb06,
//              0x609ce5, 0x609cf0)
//   0x0060b2d0 -> Lobby::CLMMessageBlock::~CLMMessageBlock 0x6014b0 (0x60a771
//              and unwind funclets)
// Plain jumps, `jmp target`: a vtable slot whose code is another class's:
//   0x0046f6a0 CNetBounceThread::OnStart (slot 4) -> CNetThreadBase::OnStart
//              0x46a090 (was CNetBounceThread::vf04)
//   0x0054cbc0 CLandscapeSurface::RestoreIfLost (slot 2) ->
//              DirectX::COffscreenSurface::RestoreIfLost 0x5bfb80 (was
//              CLandscapeSurface::vf02)

#include "hooks.h"
#include "test/difftest.h"
#include "test/raw_call.h"

#include <cstdint>

namespace s3re::game {

namespace {

using DeletingDestructorFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t flags);
using NoArgumentFn = std::uint32_t(__fastcall*)(void* self, void* edx);

// The vtordisp: the dword 8 bytes before the pointer a vtordisp thunk gets.
std::int32_t Vtordisp(const std::uint8_t* self) {
    return reinterpret_cast<const std::int32_t*>(self)[-2];  // raw-ok: the compiler's vtordisp slot
}

// The vtordisp thunks' work: back to the overriding class's `this`, then its
// deleting destructor at `target`.
std::uint32_t CallThroughVtordisp(std::uintptr_t target, std::uint8_t* self, std::uint32_t flags) {
    return reinterpret_cast<DeletingDestructorFn>(target)(self - Vtordisp(self), nullptr, flags);
}

// The adjustor thunks' work: the function at `target` on the part at +4.
std::uint32_t CallOnPartAt4(std::uintptr_t target, std::uint8_t* self) {
    return reinterpret_cast<NoArgumentFn>(target)(self + 4, nullptr);
}

constexpr std::uintptr_t kConsoleThreadDeletingDestructor = 0x0040a820;
constexpr std::uintptr_t kFtpThreadDeletingDestructor = 0x00466240;
constexpr std::uintptr_t kGameAppDeletingDestructor = 0x005b8760;
constexpr std::uintptr_t kGameAppDrawDeletingDestructor = 0x005b8830;
constexpr std::uintptr_t kDirectXApplicationDeletingDestructor = 0x005b9100;
constexpr std::uintptr_t kHelperThreadDeletingDestructor = 0x005e1690;
constexpr std::uintptr_t kWin32ApplicationDeletingDestructor = 0x006101a0;
constexpr std::uintptr_t kMessagedThreadDeletingDestructor = 0x00610210;
constexpr std::uintptr_t kWindowedAppDeletingDestructor = 0x006102b0;
constexpr std::uintptr_t kWin32HandleDestructor = 0x0060beb0;
constexpr std::uintptr_t kSoundBufferDestructor = 0x005c1fe0;
constexpr std::uintptr_t kFoldedGetMember4 = 0x00618250;
constexpr std::uintptr_t kMessageBlockDestructor = 0x006014b0;
constexpr std::uintptr_t kNetThreadBaseOnStart = 0x0046a090;
constexpr std::uintptr_t kOffscreenRestoreIfLost = 0x005bfb80;

}  // namespace

// Purpose: Deletes the console thread (the application object) when it is
// deleted through its CThread / CMessageQueue part.
std::uint32_t __fastcall CConsoleThread_DeletingDestructorThunk(std::uint8_t* self, void*, std::uint32_t flags) {
    return CallThroughVtordisp(kConsoleThreadDeletingDestructor, self, flags);
}

// Purpose: Deletes the menu's FTP download thread when it is deleted
// through its CThread part.
std::uint32_t __fastcall CFTPThread_DeletingDestructorThunk(std::uint8_t* self, void*, std::uint32_t flags) {
    return CallThroughVtordisp(kFtpThreadDeletingDestructor, self, flags);
}

// Purpose: Deletes a DirectX game application through its CThread part.
std::uint32_t __fastcall CGameApp_DeletingDestructorThunk(std::uint8_t* self, void*, std::uint32_t flags) {
    return CallThroughVtordisp(kGameAppDeletingDestructor, self, flags);
}

// Purpose: Deletes a drawing DirectX game application through its CThread
// part.
std::uint32_t __fastcall CGameAppDraw_DeletingDestructorThunk(std::uint8_t* self, void*, std::uint32_t flags) {
    return CallThroughVtordisp(kGameAppDrawDeletingDestructor, self, flags);
}

// Purpose: Deletes a DirectX application through its CThread part.
std::uint32_t __fastcall DirectXApplication_DeletingDestructorThunk(std::uint8_t* self, void*, std::uint32_t flags) {
    return CallThroughVtordisp(kDirectXApplicationDeletingDestructor, self, flags);
}

// Purpose: Deletes the lobby client's helper thread through its CThread
// part.
std::uint32_t __fastcall CHelperThread_DeletingDestructorThunk(std::uint8_t* self, void*, std::uint32_t flags) {
    return CallThroughVtordisp(kHelperThreadDeletingDestructor, self, flags);
}

// Purpose: Deletes a Win32 application through its CThread part.
std::uint32_t __fastcall Win32Application_DeletingDestructorThunk(std::uint8_t* self, void*, std::uint32_t flags) {
    return CallThroughVtordisp(kWin32ApplicationDeletingDestructor, self, flags);
}

// Purpose: Deletes a thread with a message queue through its CThread part.
std::uint32_t __fastcall CMessagedThread_DeletingDestructorThunk(std::uint8_t* self, void*, std::uint32_t flags) {
    return CallThroughVtordisp(kMessagedThreadDeletingDestructor, self, flags);
}

// Purpose: Deletes a windowed application through its CThread part.
std::uint32_t __fastcall CWindowedApp_DeletingDestructorThunk(std::uint8_t* self, void*, std::uint32_t flags) {
    return CallThroughVtordisp(kWindowedAppDeletingDestructor, self, flags);
}

// Purpose: Destroys a Windows handle member at +4 while an exception
// unwinds (probably a file of a savegame object).
std::uint32_t __fastcall Win32Handle_DestroyMemberAt4(std::uint8_t* self, void*) {
    return CallOnPartAt4(kWin32HandleDestructor, self);
}

// Purpose: Destroys the DirectSound buffer at +4 of a sound effect entry
// when the skip list of sound effect buffers removes it.
std::uint32_t __fastcall SoundEffectList_DestroyBufferAt4(std::uint8_t* self, void*) {
    return CallOnPartAt4(kSoundBufferDestructor, self);
}

// Purpose: Reads the dword at +8 of a lobby object (the getter of its part
// at +4).
std::uint32_t __fastcall Lobby_GetMemberOfPartAt4(std::uint8_t* self, void*) {
    return CallOnPartAt4(kFoldedGetMember4, self);
}

// Purpose: Destroys a lobby message block that is the part at +4 of
// another object.
std::uint32_t __fastcall Lobby_DestroyMessageBlockAt4(std::uint8_t* self, void*) {
    return CallOnPartAt4(kMessageBlockDestructor, self);
}

// Purpose: Starts the network bounce thread (the single player echo of the
// command messages): the network threads' common start.
std::uint32_t __fastcall CNetBounceThread_OnStart(void* self, void*) {
    return reinterpret_cast<NoArgumentFn>(kNetThreadBaseOnStart)(self, nullptr);
}

// Purpose: Restores the landscape surface after DirectDraw lost it (the
// offscreen surfaces' common code).
std::uint32_t __fastcall CLandscapeSurface_RestoreIfLost(void* self, void*) {
    return reinterpret_cast<NoArgumentFn>(kOffscreenRestoreIfLost)(self, nullptr);
}

using VtordispThunkFn = std::uint32_t(__fastcall*)(std::uint8_t* self, void* edx, std::uint32_t flags);
using AdjustorThunkFn = std::uint32_t(__fastcall*)(std::uint8_t* self, void* edx);
using JumpThunkFn = std::uint32_t(__fastcall*)(void* self, void* edx);

S3RE_HOOK(0x0040a810, CConsoleThread_DeletingDestructorThunk, VtordispThunkFn,
          Original_CConsoleThread_DeletingDestructorThunk, CConsoleThread_DeletingDestructorThunk);
S3RE_HOOK(0x00466230, CFTPThread_DeletingDestructorThunk, VtordispThunkFn,
          Original_CFTPThread_DeletingDestructorThunk, CFTPThread_DeletingDestructorThunk);
S3RE_HOOK(0x005b8750, CGameApp_DeletingDestructorThunk, VtordispThunkFn, Original_CGameApp_DeletingDestructorThunk,
          CGameApp_DeletingDestructorThunk);
S3RE_HOOK(0x005b8820, CGameAppDraw_DeletingDestructorThunk, VtordispThunkFn,
          Original_CGameAppDraw_DeletingDestructorThunk, CGameAppDraw_DeletingDestructorThunk);
S3RE_HOOK(0x005b90f0, DirectXApplication_DeletingDestructorThunk, VtordispThunkFn,
          Original_DirectXApplication_DeletingDestructorThunk, DirectXApplication_DeletingDestructorThunk);
S3RE_HOOK(0x005e1680, CHelperThread_DeletingDestructorThunk, VtordispThunkFn,
          Original_CHelperThread_DeletingDestructorThunk, CHelperThread_DeletingDestructorThunk);
S3RE_HOOK(0x00610190, Win32Application_DeletingDestructorThunk, VtordispThunkFn,
          Original_Win32Application_DeletingDestructorThunk, Win32Application_DeletingDestructorThunk);
S3RE_HOOK(0x00610200, CMessagedThread_DeletingDestructorThunk, VtordispThunkFn,
          Original_CMessagedThread_DeletingDestructorThunk, CMessagedThread_DeletingDestructorThunk);
S3RE_HOOK(0x006102a0, CWindowedApp_DeletingDestructorThunk, VtordispThunkFn,
          Original_CWindowedApp_DeletingDestructorThunk, CWindowedApp_DeletingDestructorThunk);
S3RE_HOOK(0x004a5b40, Win32Handle_DestroyMemberAt4, AdjustorThunkFn, Original_Win32Handle_DestroyMemberAt4,
          Win32Handle_DestroyMemberAt4);
S3RE_HOOK(0x005c3730, SoundEffectList_DestroyBufferAt4, AdjustorThunkFn, Original_SoundEffectList_DestroyBufferAt4,
          SoundEffectList_DestroyBufferAt4);
S3RE_HOOK(0x00601500, Lobby_GetMemberOfPartAt4, AdjustorThunkFn, Original_Lobby_GetMemberOfPartAt4,
          Lobby_GetMemberOfPartAt4);
S3RE_HOOK(0x0060b2d0, Lobby_DestroyMessageBlockAt4, AdjustorThunkFn, Original_Lobby_DestroyMessageBlockAt4,
          Lobby_DestroyMessageBlockAt4);
S3RE_HOOK(0x0046f6a0, CNetBounceThread_OnStart, JumpThunkFn, Original_CNetBounceThread_OnStart,
          CNetBounceThread_OnStart);
S3RE_HOOK(0x0054cbc0, CLandscapeSurface_RestoreIfLost, JumpThunkFn, Original_CLandscapeSurface_RestoreIfLost,
          CLandscapeSurface_RestoreIfLost);

// ---------------------------------------------------------------------------
// Tests: each target is a recording stub (test/raw_call.h CompareForwarder);
// compared are the stub's ECX and arguments, EAX and the bytes popped.
// ---------------------------------------------------------------------------

namespace {

// Wrong: reads the vtordisp 4 bytes before the pointer.
std::uint32_t __fastcall WrongVtordispThunk(std::uint8_t* self, void*, std::uint32_t flags) {
    const std::int32_t displacement = reinterpret_cast<const std::int32_t*>(self)[-1];  // raw-ok: deliberately wrong
    return reinterpret_cast<DeletingDestructorFn>(kConsoleThreadDeletingDestructor)(self - displacement, nullptr, flags);
}

// Wrong: the part at +8.
std::uint32_t __fastcall WrongAdjustorThunk(std::uint8_t* self, void*) {
    return reinterpret_cast<NoArgumentFn>(kWin32HandleDestructor)(self + 8, nullptr);
}

}  // namespace

S3RE_TEST(ForwardingThunks_MatchOriginal) {
    using test::CompareForwarder;
    CompareForwarder<kConsoleThreadDeletingDestructor, 1>(ctx, "CConsoleThread", Original_CConsoleThread_DeletingDestructorThunk,
                                                          &CConsoleThread_DeletingDestructorThunk);
    CompareForwarder<kFtpThreadDeletingDestructor, 1>(ctx, "CFTPThread", Original_CFTPThread_DeletingDestructorThunk,
                                                      &CFTPThread_DeletingDestructorThunk);
    CompareForwarder<kGameAppDeletingDestructor, 1>(ctx, "CGameApp", Original_CGameApp_DeletingDestructorThunk,
                                                    &CGameApp_DeletingDestructorThunk);
    CompareForwarder<kGameAppDrawDeletingDestructor, 1>(ctx, "CGameAppDraw",
                                                        Original_CGameAppDraw_DeletingDestructorThunk,
                                                        &CGameAppDraw_DeletingDestructorThunk);
    CompareForwarder<kDirectXApplicationDeletingDestructor, 1>(ctx, "DirectX::CApplication",
                                                               Original_DirectXApplication_DeletingDestructorThunk,
                                                               &DirectXApplication_DeletingDestructorThunk);
    CompareForwarder<kHelperThreadDeletingDestructor, 1>(ctx, "CHelperThread",
                                                         Original_CHelperThread_DeletingDestructorThunk,
                                                         &CHelperThread_DeletingDestructorThunk);
    CompareForwarder<kWin32ApplicationDeletingDestructor, 1>(ctx, "Win32::CApplication",
                                                             Original_Win32Application_DeletingDestructorThunk,
                                                             &Win32Application_DeletingDestructorThunk);
    CompareForwarder<kMessagedThreadDeletingDestructor, 1>(ctx, "CMessagedThread",
                                                           Original_CMessagedThread_DeletingDestructorThunk,
                                                           &CMessagedThread_DeletingDestructorThunk);
    CompareForwarder<kWindowedAppDeletingDestructor, 1>(ctx, "CWindowedApp",
                                                        Original_CWindowedApp_DeletingDestructorThunk,
                                                        &CWindowedApp_DeletingDestructorThunk);
    CompareForwarder<kWin32HandleDestructor, 0>(ctx, "Win32Handle_DestroyMemberAt4",
                                                Original_Win32Handle_DestroyMemberAt4, &Win32Handle_DestroyMemberAt4);
    CompareForwarder<kSoundBufferDestructor, 0>(ctx, "SoundEffectList_DestroyBufferAt4",
                                                Original_SoundEffectList_DestroyBufferAt4,
                                                &SoundEffectList_DestroyBufferAt4);
    CompareForwarder<kFoldedGetMember4, 0>(ctx, "Lobby_GetMemberOfPartAt4", Original_Lobby_GetMemberOfPartAt4,
                                           &Lobby_GetMemberOfPartAt4);
    CompareForwarder<kMessageBlockDestructor, 0>(ctx, "Lobby_DestroyMessageBlockAt4",
                                                 Original_Lobby_DestroyMessageBlockAt4, &Lobby_DestroyMessageBlockAt4);
    CompareForwarder<kNetThreadBaseOnStart, 0>(ctx, "CNetBounceThread_OnStart", Original_CNetBounceThread_OnStart,
                                               &CNetBounceThread_OnStart);
    CompareForwarder<kOffscreenRestoreIfLost, 0>(ctx, "CLandscapeSurface_RestoreIfLost",
                                                 Original_CLandscapeSurface_RestoreIfLost,
                                                 &CLandscapeSurface_RestoreIfLost);
}

S3RE_TEST(ForwardingThunks_ComparisonDetectsWrongImplementation) {
    test::Context vtordisp(ctx.name(), 1, /*quiet=*/true);
    test::CompareForwarder<kConsoleThreadDeletingDestructor, 1>(
        vtordisp, "wrong vtordisp", Original_CConsoleThread_DeletingDestructorThunk, &WrongVtordispThunk);
    S3RE_EXPECT(vtordisp.failures() > 0);
    test::Context adjustor(ctx.name(), 2, /*quiet=*/true);
    test::CompareForwarder<kWin32HandleDestructor, 0>(adjustor, "wrong adjustor", Original_Win32Handle_DestroyMemberAt4,
                                                      &WrongAdjustorThunk);
    S3RE_EXPECT(adjustor.failures() > 0);
    // A wrong target: the original reaches 0x60beb0, this one 0x618250 (a
    // getter, harmless on the test buffer).
    test::Context target(ctx.name(), 3, /*quiet=*/true);
    test::CompareForwarder<kWin32HandleDestructor, 0>(target, "wrong target", Original_Win32Handle_DestroyMemberAt4,
                                                      &Lobby_GetMemberOfPartAt4);
    S3RE_EXPECT(target.failures() > 0);
}

}  // namespace s3re::game
