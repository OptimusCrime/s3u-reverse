// Functions that only adjust `this` (ECX) and jump to another function
// (final round s3, 2026-12-09). The compiler made them; each is 5..8 bytes
// followed by int 3 or nop padding, which Detours uses (CLAUDE.md "Detours
// and tiny functions"). The jump is a tail call: the target returns to our
// caller with the stack arguments popped. Ours are the same instructions
// as naked functions (the thunk macros of msvc6/thunks.h, round s2): they
// jump through a pointer to the target's S3.EXE address (reaching our
// replacement there, which is installed for every target), so the target
// gets ECX, EDX, the flags and the stack exactly as from the original
// thunk, and its caller gets every register the target leaves (fix
// wip/l3, 2026-12-09; round s3 had C++ calls, which return only EAX).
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

#include "game/call.h"
#include "hooks.h"
#include "msvc6/thunks.h"
#include "test/difftest.h"
#include "test/raw_call.h"

#include <cstdint>

namespace s3re::game {

namespace {

S3RE_CODE_CONSTANT std::uintptr_t kConsoleThreadDeletingDestructor = S3RE_CODE(0x0040a820, CConsoleThread_ScalarDeletingDestructor);
S3RE_CODE_CONSTANT std::uintptr_t kFtpThreadDeletingDestructor = S3RE_CODE(0x00466240, CFTPThread_ScalarDeletingDestructor);
S3RE_CODE_CONSTANT std::uintptr_t kGameAppDeletingDestructor = S3RE_CODE(0x005b8760, DirectX_CGameApp_DeletingDestructor);
S3RE_CODE_CONSTANT std::uintptr_t kGameAppDrawDeletingDestructor = S3RE_CODE(0x005b8830, DirectX_CGameAppDraw_DeletingDestructor);
S3RE_CODE_CONSTANT std::uintptr_t kDirectXApplicationDeletingDestructor = S3RE_CODE(0x005b9100, DirectX_CApplication_DeletingDestructor);
S3RE_CODE_CONSTANT std::uintptr_t kHelperThreadDeletingDestructor = S3RE_CODE(0x005e1690, LobbyClient_CHelperThread_DeletingDestructor);
S3RE_CODE_CONSTANT std::uintptr_t kWin32ApplicationDeletingDestructor = S3RE_CODE(0x006101a0, Win32_CApplication_DeletingDestructor);
S3RE_CODE_CONSTANT std::uintptr_t kMessagedThreadDeletingDestructor = S3RE_CODE(0x00610210, Win32_CMessagedThread_DeletingDestructor);
S3RE_CODE_CONSTANT std::uintptr_t kWindowedAppDeletingDestructor = S3RE_CODE(0x006102b0, Win32_CWindowedApp_DeletingDestructor);
S3RE_CODE_CONSTANT std::uintptr_t kWin32HandleDestructor = S3RE_CODE(0x0060beb0, Win32_CWin32Handle_Destroy);
S3RE_CODE_CONSTANT std::uintptr_t kSoundBufferDestructor = S3RE_CODE(0x005c1fe0, DirectX_CDirectSoundBuffer_Destroy);
S3RE_CODE_CONSTANT std::uintptr_t kFoldedGetMember4 = S3RE_CODE(0x00618250, Folded_GetMember4);
S3RE_CODE_CONSTANT std::uintptr_t kMessageBlockDestructor = S3RE_CODE(0x006014b0, Lobby_CLMMessageBlock_Destroy);
S3RE_CODE_CONSTANT std::uintptr_t kNetThreadBaseOnStart = S3RE_CODE(0x0046a090, CNetThreadBase_OnStart);
S3RE_CODE_CONSTANT std::uintptr_t kOffscreenRestoreIfLost = S3RE_CODE(0x005bfb80, DirectX_COffscreenSurface_RestoreIfLost);

}  // namespace

// Purpose (the vtordisp thunks): Deletes the object when it is deleted
// through its CThread / CMessageQueue part (the virtual base): back to the
// overriding class's `this` by the vtordisp, then its deleting destructor:
// the console thread (the application object), the menu's FTP download
// thread, a DirectX game application, a drawing one, a DirectX
// application, the lobby client's helper thread, a Win32 application, a
// thread with a message queue, a windowed application. (8: the vtordisp
// field is the dword 8 bytes before the pointer the thunk gets.)
S3RE_THUNK_VTORDISP(CConsoleThread_DeletingDestructorThunk, 8, kConsoleThreadDeletingDestructor)
S3RE_THUNK_VTORDISP(CFTPThread_DeletingDestructorThunk, 8, kFtpThreadDeletingDestructor)
S3RE_THUNK_VTORDISP(CGameApp_DeletingDestructorThunk, 8, kGameAppDeletingDestructor)
S3RE_THUNK_VTORDISP(CGameAppDraw_DeletingDestructorThunk, 8, kGameAppDrawDeletingDestructor)
S3RE_THUNK_VTORDISP(DirectXApplication_DeletingDestructorThunk, 8, kDirectXApplicationDeletingDestructor)
S3RE_THUNK_VTORDISP(CHelperThread_DeletingDestructorThunk, 8, kHelperThreadDeletingDestructor)
S3RE_THUNK_VTORDISP(Win32Application_DeletingDestructorThunk, 8, kWin32ApplicationDeletingDestructor)
S3RE_THUNK_VTORDISP(CMessagedThread_DeletingDestructorThunk, 8, kMessagedThreadDeletingDestructor)
S3RE_THUNK_VTORDISP(CWindowedApp_DeletingDestructorThunk, 8, kWindowedAppDeletingDestructor)

// Purpose: Destroys a Windows handle member at +4 while an exception
// unwinds (probably a file of a savegame object).
S3RE_THUNK_ADJUST(Win32Handle_DestroyMemberAt4, add, 4, kWin32HandleDestructor)

// Purpose: Destroys the DirectSound buffer at +4 of a sound effect entry
// when the skip list of sound effect buffers removes it.
S3RE_THUNK_ADJUST(SoundEffectList_DestroyBufferAt4, add, 4, kSoundBufferDestructor)

// Purpose: Reads the dword at +8 of a lobby object (the getter of its part
// at +4).
S3RE_THUNK_ADJUST(Lobby_GetMemberOfPartAt4, add, 4, kFoldedGetMember4)

// Purpose: Destroys a lobby message block that is the part at +4 of
// another object.
S3RE_THUNK_ADJUST(Lobby_DestroyMessageBlockAt4, add, 4, kMessageBlockDestructor)

// Purpose: Starts the network bounce thread (the single player echo of the
// command messages): the network threads' common start.
S3RE_THUNK_JUMP(CNetBounceThread_OnStart, kNetThreadBaseOnStart)

// Purpose: Restores the landscape surface after DirectDraw lost it (the
// offscreen surfaces' common code).
S3RE_THUNK_JUMP(CLandscapeSurface_RestoreIfLost, kOffscreenRestoreIfLost)

S3RE_HOOK_NAKED(0x0040a810, CConsoleThread_DeletingDestructorThunk, msvc6::ThunkFn,
                Original_CConsoleThread_DeletingDestructorThunk, CConsoleThread_DeletingDestructorThunk);
S3RE_HOOK_NAKED(0x00466230, CFTPThread_DeletingDestructorThunk, msvc6::ThunkFn,
                Original_CFTPThread_DeletingDestructorThunk, CFTPThread_DeletingDestructorThunk);
S3RE_HOOK_NAKED(0x005b8750, CGameApp_DeletingDestructorThunk, msvc6::ThunkFn,
                Original_CGameApp_DeletingDestructorThunk, CGameApp_DeletingDestructorThunk);
S3RE_HOOK_NAKED(0x005b8820, CGameAppDraw_DeletingDestructorThunk, msvc6::ThunkFn,
                Original_CGameAppDraw_DeletingDestructorThunk, CGameAppDraw_DeletingDestructorThunk);
S3RE_HOOK_NAKED(0x005b90f0, DirectXApplication_DeletingDestructorThunk, msvc6::ThunkFn,
                Original_DirectXApplication_DeletingDestructorThunk, DirectXApplication_DeletingDestructorThunk);
S3RE_HOOK_NAKED(0x005e1680, CHelperThread_DeletingDestructorThunk, msvc6::ThunkFn,
                Original_CHelperThread_DeletingDestructorThunk, CHelperThread_DeletingDestructorThunk);
S3RE_HOOK_NAKED(0x00610190, Win32Application_DeletingDestructorThunk, msvc6::ThunkFn,
                Original_Win32Application_DeletingDestructorThunk, Win32Application_DeletingDestructorThunk);
S3RE_HOOK_NAKED(0x00610200, CMessagedThread_DeletingDestructorThunk, msvc6::ThunkFn,
                Original_CMessagedThread_DeletingDestructorThunk, CMessagedThread_DeletingDestructorThunk);
S3RE_HOOK_NAKED(0x006102a0, CWindowedApp_DeletingDestructorThunk, msvc6::ThunkFn,
                Original_CWindowedApp_DeletingDestructorThunk, CWindowedApp_DeletingDestructorThunk);
S3RE_HOOK_NAKED(0x004a5b40, Win32Handle_DestroyMemberAt4, msvc6::ThunkFn, Original_Win32Handle_DestroyMemberAt4,
                Win32Handle_DestroyMemberAt4);
S3RE_HOOK_NAKED(0x005c3730, SoundEffectList_DestroyBufferAt4, msvc6::ThunkFn,
                Original_SoundEffectList_DestroyBufferAt4, SoundEffectList_DestroyBufferAt4);
S3RE_HOOK_NAKED(0x00601500, Lobby_GetMemberOfPartAt4, msvc6::ThunkFn, Original_Lobby_GetMemberOfPartAt4,
                Lobby_GetMemberOfPartAt4);
S3RE_HOOK_NAKED(0x0060b2d0, Lobby_DestroyMessageBlockAt4, msvc6::ThunkFn, Original_Lobby_DestroyMessageBlockAt4,
                Lobby_DestroyMessageBlockAt4);
S3RE_HOOK_NAKED(0x0046f6a0, CNetBounceThread_OnStart, msvc6::ThunkFn, Original_CNetBounceThread_OnStart,
                CNetBounceThread_OnStart);
S3RE_HOOK_NAKED(0x0054cbc0, CLandscapeSurface_RestoreIfLost, msvc6::ThunkFn,
                Original_CLandscapeSurface_RestoreIfLost, CLandscapeSurface_RestoreIfLost);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: each target is a recording stub (test/raw_call.h CompareForwarder);
// compared are the stub's ECX and arguments, EAX and the bytes popped.
// (The thunks are naked: the registers besides ECX and the flags reach the
// target untouched by construction.)
// ---------------------------------------------------------------------------

// Wrong: reads the vtordisp 4 bytes before the pointer.
S3RE_THUNK_VTORDISP(ForwardingThunks_WrongVtordisp, 4, kConsoleThreadDeletingDestructor)

// Wrong: the part at +8.
S3RE_THUNK_ADJUST(ForwardingThunks_WrongAdjustor, add, 8, kWin32HandleDestructor)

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
        vtordisp, "wrong vtordisp", Original_CConsoleThread_DeletingDestructorThunk, &ForwardingThunks_WrongVtordisp);
    S3RE_EXPECT(vtordisp.failures() > 0);
    test::Context adjustor(ctx.name(), 2, /*quiet=*/true);
    test::CompareForwarder<kWin32HandleDestructor, 0>(adjustor, "wrong adjustor", Original_Win32Handle_DestroyMemberAt4,
                                                      &ForwardingThunks_WrongAdjustor);
    S3RE_EXPECT(adjustor.failures() > 0);
    // A wrong target: the original reaches 0x60beb0, this one 0x618250 (a
    // getter, harmless on the test buffer).
    test::Context target(ctx.name(), 3, /*quiet=*/true);
    test::CompareForwarder<kWin32HandleDestructor, 0>(target, "wrong target", Original_Win32Handle_DestroyMemberAt4,
                                                      &Lobby_GetMemberOfPartAt4);
    S3RE_EXPECT(target.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
