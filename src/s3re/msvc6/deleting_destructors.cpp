// Compiler-generated deleting destructors (MSVC 6.0) of several classes:
// the "scalar deleting destructor" that a vtable's slot 0 (or a `delete p`)
// calls with flags, and the complete-object destructors of classes with a
// virtual base. Each is a few instructions around the class's own
// destructor; ours call those through their S3.EXE addresses.
//
// Scalar deleting destructors (flags) ret 4, EAX = the object:
//   destructor(this); if (flags & 1) operator delete(this).
//     0x0044e300 String (called directly by menu constructors)  ~string 0x401b60
//     0x0044e320 a lobby class with a string at +8             0x441740
//     0x004639c0 a menu class with a string at +0x50           0x45f060
//     0x0046db20 CExecuteType / CAcknowledgeType (folded)      ~CExecuteType 0x49d980   
//     0x0041d990 CStaticControl                                0x41d9b0 (jmp ~CScreenElement)
//     0x004993d0 Watcom iterators (copy of 0x4281d0's slot)    ~WCIterExcept 0x499620
//     0x0049cb50 Lobby::CLM* messages (shared by 24 vtables)   0x434680 (jmp ~CLMGeneric)
//     0x004a5b20 Dirk::CMapFile                                ~CMapFile 0x4a5b50
//   and of the Watcom vectors (their destructors: watcom/vectors_*.cpp,
//   string_vector.cpp) and of Dirk::CTeam:
//     0x0040a1b0 WCValOrderedVector<String>                       0x409d50
//     0x00414390 WCValSortedVector<int>                           0x4143b0
//     0x004281f0 WCValOrderedVector<HFONT>                        0x427de0
//     0x00428210 WCValOrderedVector<CScreenElement*>              0x427e40
//     0x004375d0 WCValOrderedVector<Dirk::CPlayer>                0x4141a0
//     0x00437610 WCValOrderedVector<int>                          0x437570
//     0x0044cd70 WCValSortedVector<String>                        0x44c980
//     0x0044cd90 WCValOrderedVector<unsigned int>                 0x44caa0
//     0x0044cdf0 WCValOrderedVector<LobbyClient::CStatusMessage>  0x44cca0
//     0x00457d10 WCValSortedVector<unsigned int>                  0x457a10
//     0x00462b60 WCValOrderedVector<unsigned short>               0x462870
//     0x00462c50 WCPtrSortedVector<DirectX::CPlayer>              0x462b00
//     0x004724e0 WCPtrSortedVector<CExecuteType>                  0x4721c0
//     0x00472500 WCPtrOrderedVector<CRequestType>                 0x472240
//     0x00472520 WCPtrSortedVector<CAnnounceType>                 0x4722e0
//     0x00472540 WCPtrOrderedVector<CAcknowledgeType>             0x472360
//     0x004726c0 WCValSortedVector<unsigned long>                 0x472440
//     0x00499350 WCValOrderedVector<GameChunkDescription>         0x4990c0
//     0x004993b0 WCValOrderedVector<long>                         0x4992f0
//     0x004375f0 WCValSortedVector<Dirk::CTeam>                   0x414240
//     0x00414b90 Dirk::CTeam                                      0x4a04d0
//   and of the sound classes and their dictionaries:
//     0x005c23b0 DirectX::CSoundFile                            0x5c23d0
//     0x005c2780 DirectX::CMemorySoundFile (thunk to ~CSoundFile) 0x5c27a0
//     0x005c1810 DirectX::CDirectSoundException                 0x5c1830
//     0x005b88c0 DirectX::CAppNotActiveException                0x5b88e0
//     0x005c34b0 WCValSkipListDict<int, CSoundEffectBuffer>     0x5c33e0
//     0x005c34d0 WCSkipListBase<..int, CSoundEffectBuffer..>    0x5c3450
//     0x005ffb20 WCValSkipListDict<uint, CSoundEffect*>         0x5ffa60
//     0x005ffb40 WCSkipListBase<..uint, CSoundEffect*..>        0x5ffb60
//     0x005ffbc0 WCValSkipListDict<uint, uint>                  0x5ffac0
//     0x00614130 Win32::CMCIException                          0x614150
//     0x005ffbe0 WCSkipListBase<..uint, uint..>                 0x5ffc00
//   and (session 58, wip/framework-errors) of the other exception classes:
//     0x005b93a0 DirectX::CDirectInputException                0x5b94c0
//     0x005be3c0 DirectX::CDirectDrawException                 0x5be3e0
//     0x005bfff0 DirectX::CDirectPlayException                 0x5c0010
//     0x0060e590 Win32::CStructuredException                   0x60e490
//     0x0060e5b0 Win32::CRunTimeError                          0x5b93c0
//     0x00610810 Win32::CException                             0x610830
//     0x00612770 Win32::COutOfMemory                           0x612790
//     0x00612c60 Win32::CAssertmentFailed                      0x612d80
//     0x00613320 Win32::CHResult                               0x613340
//     0x00613bb0 Win32::CMMException                           0x613bd0
//     0x00614ee0 Win32::CProgrammingError                      0x612c80
//     0x00615150 Win32::CTimeout                               0x615170
//     0x006003e0 Lobby::priv::CDataError                       0x600400
//   and (ddraw-r13):
//     0x00600750 Lobby::priv::CSyncError                   0x600770
//     0x00600ac0 Lobby::priv::CReparseError                0x600ae0
//     0x005c0720 DirectX::CDirectPlay                      0x5c0740
//     0x005c0b90 DirectX::CPlayer                          0x5c0d20
//   and (lobbyclient-r14):
//     0x005c4d10 LobbyClient::priv::CLobbySession         0x5c4d30
//     0x005d9ba0 LobbyClient::CLobbyClientError           0x5d9bc0
//     0x005d9ea0 LobbyClient::CPlayer                     0x5da200
//     0x005da880 LobbyClient::CGroup                      0x5dac50
//     0x005dc550 LobbyClient::CPrivateChat                0x5dc6f0
//     0x005dca20 LobbyClient::CLobbyClient                0x5dca40
//     0x005e04c0 a class whose destructor is 0x411980 (string at +0x14) 0x411980
//   and (lobbydialogs-r15) of the lobby screens' classes:
//     0x0044ebe0 plain LobbyClient::CChatMessage            0x5dc350
//     0x00450bf0 plain Menus::priv::CLobbyManager           0x450c10
//     0x0044ec10 vbase Menus::priv::CCreatePlayerDialog     0x44ec50 +0x48c
//     0x0044ef80 vbase Menus::priv::CCreateGroupDialog      0x44efc0 +0x534
//     0x0044f300 vbase Menus::priv::CLogonDialog            0x44f340 +0x594
//     0x0044f6b0 vbase Menus::priv::CDownloadDialog         0x43d090 +0x10c
//     0x0044f740 vbase Menus::priv::CLogonStatusDialog      0x44f780 +0x224
//     0x0044f970 vbase Menus::priv::CLobbyDialog            0x441850 +0x60bc
//   and (wip/app-r4) of the DirectX / Win32 framework classes and their
//   containers in 0x5b5d10..0x61ab10 (27 plain ones; the "sub" ones below
//   are a second base at +4: CGameThread 0x5b6070, CGameDrawThread 0x5b6570,
//   CWin32Waitable 0x60bf90, CEvent 0x60ca00, CTimer 0x60cf70, CThread
//   0x60dfc0); the list with their destructors is the hook list below.
// Scalar deleting destructors of classes with the virtual base
// CScreenElement (reached through a thunk with `this` at the virtual base,
// at +offset of the object): destructor(this), ~CScreenElement 0x4156b0
// (this), then operator delete(this - offset) if (flags & 1); EAX = this -
// offset (the object).
//     0x0042a710 CScreen                       +0x98   ~CScreen 0x42a750
//     0x0042af60 CListBox                      +0x444  ~CListBox 0x421fc0
//     0x0042b340 CDropdown                     +0x66c  ~CDropdown 0x42b380
//     0x0049b610 Menus::priv::CLoadGameDialog  +0x914  0x49b650
// Scalar deleting destructors with the destructor inlined (it only stores
// the vtable): vtable = V; if (flags & 1) operator delete(this); EAX = this.
//     0x00405360 WCExcept      0x655438
//     0x004281d0 WCIterExcept  0x656a38
// Complete-object destructors of a member with a virtual base (no flags):
// p = this + offset; destructor(p); ~CScreenElement(p); EAX = what
// ~CScreenElement leaves in it (callers don't use it).
//     0x00421fa0 CListBox   +0x444  ~CListBox 0x421fc0
//     0x004816d0 CDropdown  +0x66c  ~CDropdown 0x42b380
//   and (session 57) of the other controls:
//     0x0041e270 CImageButton     +0x60  0x41b630
//     0x0041eff0 CVScrollBar      +0x2f4  0x41f010
//     0x00421f30 CEditControl     +0x70  0x421f50
//     0x00423850 CScreenGroup     +0x80  0x416da0
//     0x00439520 CTextButton      +0x74  0x42ab70
//     0x004416e0 CTextView        +0x434  0x42a380
//     0x00441700 CListView        +0x59c  0x423870
//     0x00441720 CAnimatedButton  +0x68  0x42a280
//     0x00476ef0 CButton          +0x50  0x41a900
//     0x00486930 CUpDown          +0x224  0x42b100
// Session 57 (wip/ui-controls), found by their bytes in 0x400000..0x4c0000
// (network and lobby classes left out): the three shapes above, "plain"
// (destructor(this)), "vbase" (+offset of the CScreenElement virtual base,
// as above) and "sub" (a second base at +4: destructor(this), operator
// delete(this - 4) if (flags & 1), EAX = this - 4 either way):
//     address    kind  class                                                        destructor
//     0x0041c560 plain CStaticText                                                  0x41c580
//     0x0041de80 plain CStaticSurface                                               0x41dea0
//     0x00428230 plain WCStack_CScreenElement_WCValSList_CScreenElement             0x427ea0
//     0x00428250 plain WCStack_bool_WCValSList_bool                                 0x427f10
//     0x00428270 plain WCQueue_MsgConsole_WCValSList_MsgConsole                     0x428290
//     0x00428320 plain WCValOrderedVector_CListView_CColumn                         0x427fe0
//     0x00428340 plain WCValOrderedVector_CListView_CLine                           0x428070
//     0x00428360 plain WCValSkipListDict_int_CScreenElement                         0x428120
//     0x00428380 plain WCSkipListBase_WCSkipListDictKeyVal_int_CScreenElement       0x4283a0
//     0x00429730 plain CListView::CColumn                                           0x4275e0
//     0x00429c30 vbase CProgressBar                                                 0x429c70 +0x10c
//     0x0042a060 vbase CDialog                                                      0x42a0a0 +0xc4
//     0x0042a250 vbase CAnimatedButton                                              0x42a280 +0x68
//     0x0042a340 vbase CTextView                                                    0x42a380 +0x434
//     0x0042a630 vbase CScreenGroup                                                 0x416da0 +0x80
//     0x0042a8c0 vbase CControl                                                     0x4180a0 +0x3c
//     0x0042a980 vbase CButton                                                      0x41a900 +0x50
//     0x0042aa60 vbase CImageButton                                                 0x41b630 +0x60
//     0x0042ab40 vbase CTextButton                                                  0x42ab70 +0x74
//     0x0042ad20 vbase CEditControl                                                 0x421f50 +0x70
//     0x0042ae10 vbase CGroupControl                                                0x41e210 +0xb8
//     0x0042b0c0 vbase CUpDown                                                      0x42b100 +0x224
//     0x0042b600 vbase CListView                                                    0x423870 +0x59c
//     0x0042b770 vbase CVScrollBar                                                  0x41f010 +0x2f4
//     0x0042c310 sub   CDrawThread                                                  0x42c340 +0x4
//     0x0042c9b0 plain CDrawer                                                      0x42ca00
//     0x00430440 plain CEventQueueOverflow                                          0x430460
//     0x004308b0 sub   CEventQueue                                                  0x4308e0 +0x4
//     0x00457d30 plain WCValSkipListDict_unsigned_int_String                        0x457a90
//     0x00457d50 plain WCSkipListBase_WCSkipListDictKeyVal_unsigned_int_String      0x457bb0
//     0x00457d70 plain WCValSkipListDict_unsigned_int_WCValOrderedVector_String     0x457d90
//     0x00457e80 plain WCSkipListBase_WCSkipListDictKeyVal_unsigned_int_WCValOrderedVector_String 0x457cb0
//     0x0045ad40 plain CSiedlerMainWindow                                           0x45ad60
//     0x0045d4e0 plain WCValSkipListDict_int_HICON                                  0x45d500
//     0x0045d560 plain WCSkipListBase_WCSkipListDictKeyVal_int_HICON                0x45d580
//     0x00462b80 plain WCPtrSList_Win32_CWin32Waitable                              0x4628f0
//     0x00462ba0 plain WCValSList_Win32_CWin32Waitable                              0x462bc0
//     0x004639a0 plain Win32::CWin32WaitableBag_Win32_CWin32Waitable                0x463020
//     0x00469050 plain Dirk::CMouseSurface                                          0x469070
//     0x00497e20 plain Menus::priv::CDrawer                                         0x497e40
//     0x00499370 plain WCValSkipListDict_int_String                                 0x499150
//     0x00499390 plain WCSkipListBase_WCSkipListDictKeyVal_int_String               0x499290
//     0x0049a190 vbase Menus::priv::CCampaignEndDialog                              0x49a1d0 +0x158
//     0x0049a4b0 vbase Menus::priv::CCreditsDialog                                  0x492620 +0x1a8
//     0x0049a630 vbase Menus::priv::CMessageBox                                     0x492c50 +0xf4
//     0x0049a7a0 vbase Menus::priv::CMainMenu                                       0x49a7e0 +0x96c
//     0x0049ab60 vbase Menus::priv::CGameSetupDialog                                0x486950 +0x32e4
//     0x0049acd0 vbase Menus::priv::CNationSelectDialog                             0x49ad10 +0xbe0
//     0x0049b180 vbase Menus::priv::CBriefingDialog                                 0x49b1c0 +0xaa4
//     0x0049b4a0 vbase Menus::priv::CCampaignDialog                                 0x4797e0 +0xaec
//     0x0049b9d0 vbase Menus::priv::CMapSelectDialog                                0x4816f0 +0x269c
//     0x0049bb40 vbase Menus::priv::CGameStatsDialog                                0x492270 +0x73c
//     0x0049bcb0 vbase Menus::priv::CGameLaunchDialog                               0x49bcf0 +0xcfc
//     0x0049da90 plain CEventFile                                                   0x49dab0
//     0x004a6c00 plain WCValSkipListDict_unsigned_int_int                           0x4a6a40
//     0x004a6c20 plain WCSkipListBase_WCSkipListDictKeyVal_unsigned_int_int         0x4a6c40
//     0x004a6ca0 plain WCValSkipListDict_unsigned_int_void                          0x4a6b40
//     0x004a6cc0 plain WCSkipListBase_WCSkipListDictKeyVal_unsigned_int_void        0x4a6ce0
//     0x004a7840 plain Dirk::CTextSurface                                           0x4a7860
//     0x004a8e70 plain WCValSkipListDict_int_HFONT                                  0x4a8e10
//     0x004a8e90 plain WCSkipListBase_WCSkipListDictKeyVal_int_HFONT                0x4a8eb0
// wip/watcom-r6: the Watcom containers' others (plain; most are the lobby's
// and the network's):
//     0x0044cd30 plain WCValSortedVector_LobbyClient_CPlayer                        0x44c4e0
//     0x0044cd50 plain WCValSortedVector_LobbyClient_CGroup                         0x44c580
//     0x0044cdb0 plain WCValOrderedVector_LobbyClient_CPrivateChat                  0x44cb20
//     0x0044cdd0 plain WCValOrderedVector_LobbyClient_CChatMessage                  0x44cbe0
//     0x00462c30 plain WCValSortedVector_DirectX_CRunningSession                    0x4629a0
//     0x00468310 plain WCValOrderedVector_DirectX_CConnectionShortcut               0x4627b0
//     0x004724a0 plain WCValSkipListDict_unsigned_long_WCPtrSortedVector_CExecuteType 0x472060
//     0x004724c0 plain WCSkipListBase_WCSkipListDictKeyVal_unsigned_long_WCPtrSortedVector_CExecuteType 0x472120
//     0x00472560 plain WCValSkipListDict_unsigned_long_CNetSession_CSyncInfo        0x472580
//     0x004725e0 plain WCSkipListBase_WCSkipListDictKeyVal_unsigned_long_CNetSession_CSyncInfo 0x472600
//     0x005416f0 plain WCValSortedVector_Lobby_CGamePlayerStatus                    0x541690
//     0x005bdc50 plain WCValSortedVector_DirectX_CGameNetSession_CPlayerIndex       0x5bdbd0
//     0x005ddcd0 plain WCValOrderedVector_Lobby_CImageDescription                   0x5dd760
//     0x005ddcf0 plain WCValOrderedVector_Lobby_CSocketAddress                      0x5dd8a0
//     0x005ddd10 plain WCValOrderedVector_Lobby_CLMLobbyServerList_CServerData      0x5dd9c0
//     0x005ddd30 plain WCQueue_LobbyClient_CStatusMessage_WCValSList_LobbyClient_CStatusMessage 0x5ddaf0
//     0x005ddd50 plain WCValSList_LobbyClient_CStatusMessage                        0x5ddd70
//     0x005ddde0 plain WCValSortedVector_LobbyClient_priv_CLobbyServer              0x5ddba0
//     0x005f3f20 plain WCPtrSortedVector_Lobby_CSocketAddress                       0x5f3de0
//     0x00609db0 plain WCValOrderedVector_Lobby_CLMGeneric                          0x609940
//     0x00609dd0 plain WCValSkipListDict_unsigned_int_Lobby_CLMMessageBlock         0x609aa0
//     0x00609df0 plain WCSkipListBase_WCSkipListDictKeyVal_unsigned_int_Lobby_CLMMessageBlock 0x609bb0
//     0x00609e10 plain WCValOrderedVector_Lobby_priv_CPlayerIndex                   0x609c40
//     0x00609e30 plain WCValOrderedVector_Lobby_CLMMessageBlock                     0x609d10

#include "game/call.h"
#include "game/class_types.h"
#include "game/framework/framework_layout.h"
#include "game/framework/directx_input_layout.h"
#include "game/framework/directx_sound_layout.h"
#include "game/graphics/draw_thread_layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/net/net_help_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/deleting_destructor_callees.h"
#include "msvc6/game_heap.h"
#include "msvc6/host_crt_iostream.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/except.h"
#include "watcom/value_skip_list.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <type_traits>
#include <vector>

// Shared code called here under the names of our aliases (S3RE_FOLDED).
namespace s3re::watcom {
void __fastcall WCIterExcept_Destroy(std::uint32_t* self, void*);       // watcom/list_iterators.cpp
void __fastcall WCSkipNonTempBase_Destroy(std::uint32_t* self, void*);  // watcom/list_iterators.cpp
}  // namespace s3re::watcom

namespace s3re::msvc6 {

void __cdecl AdjustorThunk_41b630();  // msvc6/thunks_adjustor.cpp
void __cdecl AdjustorThunk_42a280();  // msvc6/thunks_adjustor.cpp

namespace {

// The plain kind: `destructor` is the class's destructor (its first
// parameter takes `self`).
template <typename Object, typename Destructor>
Object* DeletingDestructor(Destructor destructor, Object* self, std::uint32_t flags) {
    destructor(self, nullptr);
    if ((flags & 1) != 0) {
        GameOperatorDelete(self);
    }
    return self;
}

// The virtual-base kind: `self` is the place of the object's CScreenElement
// virtual base.
template <typename Object, typename Destructor>
Object* VirtualBaseDeletingDestructor(Destructor destructor, game::ui::ElementThis<Object>* self, std::uint32_t flags) {
    Object* const object = game::ui::ObjectFromElement(self);
    destructor(self, nullptr);
    S3RE_CALL(0x004156b0, game::CScreenElement_Destroy)(&game::ui::CompleteElement(*object), nullptr);
    if ((flags & 1) != 0) {
        GameOperatorDelete(object);
    }
    return object;
}

// The "sub" kind: `self` is the object's second base, its CWin32Handle at +4.
template <typename Object, typename Destructor>
Object* SubobjectDeletingDestructor(Destructor destructor, game::framework::CWin32Handle* self, std::uint32_t flags) {
    destructor(self, nullptr);
    Object* const object = &static_cast<Object&>(*self);
    if ((flags & 1) != 0) {
        GameOperatorDelete(object);
    }
    return object;
}

// The classes whose destructor the original has only inlined.
template <typename Object>
Object* InlineDeletingDestructor(Object* self, std::uint32_t flags) {
    watcom::DestroyInPlace(self);
    if ((flags & 1) != 0) {
        GameOperatorDelete(self);
    }
    return self;
}

// The complete-object destructor of a member with the CScreenElement virtual
// base: its own destructor, then the base's.
template <typename Object, typename Destructor>
void VirtualBaseDestructor(Destructor destructor, Object* self) {
    destructor(game::ui::ElementPlace(self), nullptr);
    S3RE_CALL(0x004156b0, game::CScreenElement_Destroy)(&game::ui::CompleteElement(*self), nullptr);
}

// The same for the five that game/ui declares with a result (what
// ~CScreenElement leaves in EAX; no caller uses it).
template <typename Object, typename Destructor>
std::uint32_t VirtualBaseDestructorResult(Destructor destructor, Object* self) {
    destructor(game::ui::ElementPlace(self), nullptr);
    return S3RE_CALL_AS(0x004156b0, game::CScreenElement_Destroy, std::uint32_t(__fastcall*)(game::ui::CScreenElement*, void*))(
        &game::ui::CompleteElement(*self), nullptr);
}

// ~CImageButton (0x0041b630) and ~CAnimatedButton (0x0042a280) are ~CButton:
// the thunks move `this` from the place of the element in their class to its
// place in a CButton and jump there.
void __fastcall CImageButton_Destroy(game::ui::ElementThis<game::ui::CImageButton>* self, void*) {
    S3RE_CALL(0x0041a900, game::CButton_Destroy)(
        game::ui::ElementPlace<game::CButton>(game::ui::ObjectFromElement(self)), nullptr);
}
void __fastcall CAnimatedButton_Destroy(game::ui::ElementThis<game::ui::CAnimatedButton>* self, void*) {
    S3RE_CALL(0x0041a900, game::CButton_Destroy)(
        game::ui::ElementPlace<game::CButton>(game::ui::ObjectFromElement(self)), nullptr);
}
S3RE_FOLDED(0x0041b630, AdjustorThunk_41b630, CImageButton_Destroy);
S3RE_FOLDED(0x0042a280, AdjustorThunk_42a280, CAnimatedButton_Destroy);

// The library's exception bases, whose destructors (typed as words where they
// are defined, watcom/list_iterators.cpp) only store the vtables.
void __fastcall WCIterExcept_Destroy(watcom::WCIterExcept* self, void*) { watcom::DestroyInPlace(self); }
void __fastcall WCSkipNonTempBase_Destroy(watcom::WCSkipNonTempBase* self, void*) { watcom::DestroyInPlace(self); }
S3RE_FOLDED(0x00499620, watcom::WCIterExcept_Destroy, WCIterExcept_Destroy);
S3RE_FOLDED(0x00423a10, watcom::WCSkipNonTempBase_Destroy, WCSkipNonTempBase_Destroy);

}  // namespace

// Purpose: Destroys an object and frees it when asked (`delete p`, and
// slot 0 of the class's vtable); one per class.
s3re::msvc6::String* __fastcall ScalarDeletingDestructor_44e300(s3re::msvc6::String* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00401b60, String_Destroy), self, flags);
}
s3re::game::lobby::ImageDescription* __fastcall ScalarDeletingDestructor_44e320(s3re::game::lobby::ImageDescription* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00441740, game::DestroyStringMember08_441740), self, flags);
}
s3re::game::framework::CRunningSession* __fastcall ScalarDeletingDestructor_4639c0(s3re::game::framework::CRunningSession* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x0045f060, game::DestroyStringMember50_45f060), self, flags);
}
s3re::game::net::OwnedBlock* __fastcall ScalarDeletingDestructor_46db20(s3re::game::net::OwnedBlock* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x0049d980, game::CExecuteType_Destroy), self, flags);
}
s3re::game::ui::CStaticControl* __fastcall ScalarDeletingDestructor_41d990(s3re::game::ui::CStaticControl* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x0041d9b0, game::CScreenElement_Destroy), self, flags);
}
s3re::watcom::WCIterExcept* __fastcall ScalarDeletingDestructor_4993d0(s3re::watcom::WCIterExcept* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00499620, WCIterExcept_Destroy), self, flags);
}
s3re::game::framework::CLMGeneric* __fastcall ScalarDeletingDestructor_49cb50(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00434680, game::Lobby_CLMGeneric_Destroy), self, flags);
}
s3re::game::fileformats::CMapFile* __fastcall ScalarDeletingDestructor_4a5b20(s3re::game::fileformats::CMapFile* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x004a5b50, game::CMapFile_Destruct), self, flags);
}

// Purpose: The same for the Watcom vectors (the menus', the network's, the
// game settings') and the game settings' teams.
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_40a1b0(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00409d50, watcom::StringVectorDestructor_409d50), self, flags);
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_414390(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x004143b0, watcom::VectorDestructor_4143b0), self, flags);
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_4281f0(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00427de0, watcom::VectorDestructor_427de0), self, flags);
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_428210(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00427e40, watcom::VectorDestructor_427e40), self, flags);
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_4375d0(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x004141a0, watcom::VectorDestructor_4141a0), self, flags);
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_437610(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00437570, watcom::VectorDestructor_437570), self, flags);
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_44cd70(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x0044c980, watcom::StringVectorDestructor_44c980), self, flags);
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_44cd90(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x0044caa0, watcom::VectorDestructor_44caa0), self, flags);
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_44cdf0(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x0044cca0, watcom::VectorDestructor_44cca0), self, flags);
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_457d10(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00457a10, watcom::VectorDestructor_457a10), self, flags);
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_462b60(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00462870, watcom::VectorDestructor_462870), self, flags);
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_462c50(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00462b00, watcom::VectorDestructor_462b00), self, flags);
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_4724e0(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x004721c0, watcom::VectorDestructor_4721c0), self, flags);
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_472500(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00472240, watcom::VectorDestructor_472240), self, flags);
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_472520(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x004722e0, watcom::VectorDestructor_4722e0), self, flags);
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_472540(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00472360, watcom::VectorDestructor_472360), self, flags);
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_4726c0(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00472440, watcom::VectorDestructor_472440), self, flags);
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_499350(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x004990c0, watcom::VectorDestructor_4990c0), self, flags);
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_4993b0(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x004992f0, watcom::VectorDestructor_4992f0), self, flags);
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_4375f0(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00414240, watcom::VectorDestructor_414240), self, flags);
}
s3re::game::CTeam* __fastcall ScalarDeletingDestructor_414b90(s3re::game::CTeam* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x004a04d0, game::CTeam_Destroy), self, flags);
}
s3re::game::framework::CSoundFile* __fastcall ScalarDeletingDestructor_5c23b0(s3re::game::framework::CSoundFile* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005c23d0, game::DirectX_CSoundFile_Destroy), self, flags);
}
s3re::game::framework::CMemorySoundFile* __fastcall ScalarDeletingDestructor_5c2780(s3re::game::framework::CMemorySoundFile* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005c27a0, game::DirectX_CSoundFile_Destroy), self, flags);
}
s3re::game::framework::CDirectSoundException* __fastcall ScalarDeletingDestructor_5c1810(s3re::game::framework::CDirectSoundException* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005c1830, game::DirectX_CDirectSoundException_Destroy), self, flags);
}
s3re::game::framework::CAppNotActiveException* __fastcall ScalarDeletingDestructor_5b88c0(s3re::game::framework::CAppNotActiveException* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005b88e0, game::DirectX_CAppNotActiveException_Destroy), self, flags);
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_5c34b0(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005c33e0, watcom::SkipListDestructor_5c33e0), self, flags);
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_5c34d0(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005c3450, watcom::SkipListDestructor_5c3450), self, flags);
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_5ffb20(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005ffa60, watcom::SkipListDestructor_5ffa60), self, flags);
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_5ffb40(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005ffb60, watcom::SkipListDestructor_5ffb60), self, flags);
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_5ffbc0(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005ffac0, watcom::SkipListDestructor_5ffac0), self, flags);
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_5ffbe0(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005ffc00, watcom::SkipListDestructor_5ffc00), self, flags);
}
s3re::game::framework::CMCIException* __fastcall ScalarDeletingDestructor_614130(s3re::game::framework::CMCIException* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00614150, game::Win32_CMCIException_Destroy), self, flags);
}
// session 58 (wip/framework-errors): the other exception classes
s3re::game::framework::CDirectInputException* __fastcall ScalarDeletingDestructor_5b93a0(s3re::game::framework::CDirectInputException* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005b94c0, game::DirectX_CDirectInputException_Destroy), self, flags);
}
s3re::game::framework::CDirectDrawException* __fastcall ScalarDeletingDestructor_5be3c0(s3re::game::framework::CDirectDrawException* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005be3e0, game::DirectX_CDirectDrawException_Destroy), self, flags);
}
s3re::game::framework::CDirectPlayException* __fastcall ScalarDeletingDestructor_5bfff0(s3re::game::framework::CDirectPlayException* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005c0010, game::DirectX_CDirectPlayException_Destroy), self, flags);
}
s3re::game::framework::CStructuredException* __fastcall ScalarDeletingDestructor_60e590(s3re::game::framework::CStructuredException* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x0060e490, game::Win32_CStructuredException_Destroy), self, flags);
}
s3re::game::framework::CRunTimeError* __fastcall ScalarDeletingDestructor_60e5b0(s3re::game::framework::CRunTimeError* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005b93c0, game::Win32_CRunTimeError_Destroy), self, flags);
}
s3re::game::framework::CException* __fastcall ScalarDeletingDestructor_610810(s3re::game::framework::CException* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00610830, game::Win32_CException_Destroy), self, flags);
}
s3re::game::framework::COutOfMemory* __fastcall ScalarDeletingDestructor_612770(s3re::game::framework::COutOfMemory* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00612790, game::Win32_COutOfMemory_Destroy), self, flags);
}
s3re::game::framework::CAssertmentFailed* __fastcall ScalarDeletingDestructor_612c60(s3re::game::framework::CAssertmentFailed* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00612d80, game::Win32_CAssertmentFailed_Destroy), self, flags);
}
s3re::game::framework::CHResult* __fastcall ScalarDeletingDestructor_613320(s3re::game::framework::CHResult* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00613340, game::Win32_CHResult_Destroy), self, flags);
}
s3re::game::framework::CMMException* __fastcall ScalarDeletingDestructor_613bb0(s3re::game::framework::CMMException* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00613bd0, game::Win32_CMMException_Destroy), self, flags);
}
s3re::game::framework::CProgrammingError* __fastcall ScalarDeletingDestructor_614ee0(s3re::game::framework::CProgrammingError* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00612c80, game::Win32_CProgrammingError_Destroy), self, flags);
}
s3re::game::framework::CTimeout* __fastcall ScalarDeletingDestructor_615150(s3re::game::framework::CTimeout* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00615170, game::Win32_CTimeout_Destroy), self, flags);
}
s3re::game::lobby::CDataError* __fastcall ScalarDeletingDestructor_6003e0(s3re::game::lobby::CDataError* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00600400, game::Lobby_CDataError_Destroy), self, flags);
}
s3re::game::lobby::CSyncError* __fastcall ScalarDeletingDestructor_600750(s3re::game::lobby::CSyncError* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00600770, game::Lobby_CSyncError_Destroy), self, flags);
}
s3re::game::lobby::CReparseError* __fastcall ScalarDeletingDestructor_600ac0(s3re::game::lobby::CReparseError* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00600ae0, game::Lobby_CReparseError_Destroy), self, flags);
}
s3re::game::framework::CDirectPlay* __fastcall ScalarDeletingDestructor_5c0720(s3re::game::framework::CDirectPlay* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005c0740, game::DirectX_CDirectPlay_Destroy), self, flags);
}
s3re::game::framework::CPlayer* __fastcall ScalarDeletingDestructor_5c0b90(s3re::game::framework::CPlayer* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005c0d20, game::DirectX_CPlayer_Destroy), self, flags);
}
s3re::game::lobby::LobbySession* __fastcall ScalarDeletingDestructor_5c4d10(s3re::game::lobby::LobbySession* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005c4d30, game::LobbyClient_CLobbySession_Destroy), self, flags);
}
s3re::game::lobby::CLobbyClientError* __fastcall ScalarDeletingDestructor_5d9ba0(s3re::game::lobby::CLobbyClientError* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005d9bc0, game::LobbyClient_CLobbyClientError_Destroy), self, flags);
}
s3re::game::lobby::Player* __fastcall ScalarDeletingDestructor_5d9ea0(s3re::game::lobby::Player* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005da200, game::LobbyClient_CPlayer_Destroy), self, flags);
}
s3re::game::lobby::Group* __fastcall ScalarDeletingDestructor_5da880(s3re::game::lobby::Group* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005dac50, game::LobbyClient_CGroup_Destroy), self, flags);
}
s3re::game::lobby::PrivateChat* __fastcall ScalarDeletingDestructor_5dc550(s3re::game::lobby::PrivateChat* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005dc6f0, game::LobbyClient_CPrivateChat_Destroy), self, flags);
}
s3re::game::lobby::LobbyClient* __fastcall ScalarDeletingDestructor_5dca20(s3re::game::lobby::LobbyClient* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005dca40, game::LobbyClient_CLobbyClient_Destroy), self, flags);
}
s3re::game::lobby::SocketAddress* __fastcall ScalarDeletingDestructor_5e04c0(s3re::game::lobby::SocketAddress* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00411980, game::DestroyStringMember14_411980), self, flags);
}

// Purpose: The same for the screen classes with the virtual base
// CScreenElement (called with `this` at the virtual base).
s3re::game::ui::CScreen* __fastcall ScalarDeletingDestructor_42a710(s3re::game::ui::ElementThis<s3re::game::ui::CScreen>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x0042a750, game::CScreen_Destroy), self, flags);
}
s3re::game::ui::CListBox* __fastcall ScalarDeletingDestructor_42af60(s3re::game::ui::ElementThis<s3re::game::ui::CListBox>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x00421fc0, game::CListBox_Destroy), self, flags);
}
s3re::game::CDropdown* __fastcall ScalarDeletingDestructor_42b340(s3re::game::ui::ElementThis<s3re::game::CDropdown>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x0042b380, game::CDropdown_Destroy), self, flags);
}
s3re::game::CLoadGameDialog* __fastcall ScalarDeletingDestructor_49b610(s3re::game::ui::ElementThis<s3re::game::CLoadGameDialog>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x0049b650, game::CLoadGameDialog_Destroy), self, flags);
}

// Purpose: The same for the Watcom container library's exception base
// classes, whose destructors only store the vtable.
s3re::watcom::WCExcept* __fastcall ScalarDeletingDestructor_405360(s3re::watcom::WCExcept* self, void*, std::uint32_t flags) {
    return InlineDeletingDestructor(self, flags);
}
s3re::watcom::WCIterExcept* __fastcall ScalarDeletingDestructor_4281d0(s3re::watcom::WCIterExcept* self, void*, std::uint32_t flags) {
    return InlineDeletingDestructor(self, flags);
}

// Purpose: The same for the UI controls and menus, the Watcom lists, skip
// lists and stacks, and the draw and event-queue classes (session 57).
s3re::game::ui::CStaticText* __fastcall ScalarDeletingDestructor_41c560(s3re::game::ui::CStaticText* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x0041c580, game::CStaticText_Destroy), self, flags);  // CStaticText
}
s3re::game::ui::CStaticSurface* __fastcall ScalarDeletingDestructor_41de80(s3re::game::ui::CStaticSurface* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x0041dea0, game::CStaticSurface_Destroy), self, flags);  // CStaticSurface
}
s3re::watcom::IsvSList* __fastcall ScalarDeletingDestructor_428230(s3re::watcom::IsvSList* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00427ea0, watcom::SListDestructor_427ea0), self, flags);  // WCStack_CScreenElement_WCValSList_CScreenElement
}
s3re::watcom::IsvSList* __fastcall ScalarDeletingDestructor_428250(s3re::watcom::IsvSList* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00427f10, watcom::SListDestructor_427f10), self, flags);  // WCStack_bool_WCValSList_bool
}
s3re::watcom::IsvSList* __fastcall ScalarDeletingDestructor_428270(s3re::watcom::IsvSList* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00428290, watcom::SListDestructor_428290), self, flags);  // WCQueue_MsgConsole_WCValSList_MsgConsole
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_428320(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00427fe0, watcom::ElementVectorDestructor_427fe0), self, flags);  // WCValOrderedVector_CListView_CColumn
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_428340(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00428070, watcom::ElementVectorDestructor_428070), self, flags);  // WCValOrderedVector_CListView_CLine
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_428360(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00428120, watcom::SkipListDestructor_428120), self, flags);  // WCValSkipListDict_int_CScreenElement
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_428380(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x004283a0, watcom::SkipListDestructor_4283a0), self, flags);  // WCSkipListBase_WCSkipListDictKeyVal_int_CScreenElement
}
s3re::game::ListColumn* __fastcall ScalarDeletingDestructor_429730(s3re::game::ListColumn* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x004275e0, game::CColumn_Destroy), self, flags);  // CListView::CColumn
}
s3re::game::ui::CProgressBar* __fastcall ScalarDeletingDestructor_429c30(s3re::game::ui::ElementThis<s3re::game::ui::CProgressBar>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x00429c70, game::CProgressBar_Destroy), self, flags);  // CProgressBar
}
s3re::game::ui::CDialog* __fastcall ScalarDeletingDestructor_42a060(s3re::game::ui::ElementThis<s3re::game::ui::CDialog>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x0042a0a0, game::CDialog_Destroy), self, flags);  // CDialog
}
s3re::game::ui::CAnimatedButton* __fastcall ScalarDeletingDestructor_42a250(s3re::game::ui::ElementThis<s3re::game::ui::CAnimatedButton>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x0042a280, CAnimatedButton_Destroy), self, flags);  // CAnimatedButton
}
s3re::game::ui::CTextView* __fastcall ScalarDeletingDestructor_42a340(s3re::game::ui::ElementThis<s3re::game::ui::CTextView>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x0042a380, game::CTextView_Destroy), self, flags);  // CTextView
}
s3re::game::ui::CScreenGroup* __fastcall ScalarDeletingDestructor_42a630(s3re::game::ui::ElementThis<s3re::game::ui::CScreenGroup>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x00416da0, game::CScreenGroup_Destroy), self, flags);  // CScreenGroup
}
s3re::game::ui::CControl* __fastcall ScalarDeletingDestructor_42a8c0(s3re::game::ui::ElementThis<s3re::game::ui::CControl>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x004180a0, game::CControl_Destroy), self, flags);  // CControl
}
s3re::game::CButton* __fastcall ScalarDeletingDestructor_42a980(s3re::game::ui::ElementThis<s3re::game::CButton>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x0041a900, game::CButton_Destroy), self, flags);  // CButton
}
s3re::game::ui::CImageButton* __fastcall ScalarDeletingDestructor_42aa60(s3re::game::ui::ElementThis<s3re::game::ui::CImageButton>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x0041b630, CImageButton_Destroy), self, flags);  // CImageButton
}
s3re::game::ui::CTextButton* __fastcall ScalarDeletingDestructor_42ab40(s3re::game::ui::ElementThis<s3re::game::ui::CTextButton>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x0042ab70, game::CTextButton_Destroy), self, flags);  // CTextButton
}
s3re::game::ui::CEditControl* __fastcall ScalarDeletingDestructor_42ad20(s3re::game::ui::ElementThis<s3re::game::ui::CEditControl>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x00421f50, game::CEditControl_Destroy), self, flags);  // CEditControl
}
s3re::game::ui::CGroupControl* __fastcall ScalarDeletingDestructor_42ae10(s3re::game::ui::ElementThis<s3re::game::ui::CGroupControl>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x0041e210, game::CGroupControl_Destroy), self, flags);  // CGroupControl
}
s3re::game::CUpDown* __fastcall ScalarDeletingDestructor_42b0c0(s3re::game::ui::ElementThis<s3re::game::CUpDown>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x0042b100, game::CUpDown_Destroy), self, flags);  // CUpDown
}
s3re::game::ui::CListView* __fastcall ScalarDeletingDestructor_42b600(s3re::game::ui::ElementThis<s3re::game::ui::CListView>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x00423870, game::CListView_Destroy), self, flags);  // CListView
}
s3re::game::CVScrollBar* __fastcall ScalarDeletingDestructor_42b770(s3re::game::ui::ElementThis<s3re::game::CVScrollBar>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x0041f010, game::CVScrollBar_Destroy), self, flags);  // CVScrollBar
}
s3re::game::gfx::CDrawThread* __fastcall ScalarDeletingDestructor_42c310(s3re::game::framework::CWin32Handle* self, void*, std::uint32_t flags) {
    return SubobjectDeletingDestructor<s3re::game::gfx::CDrawThread>(S3RE_CALL(0x0042c340, game::DirectX_CGameDrawThread_Destroy), self, flags);  // CDrawThread
}
s3re::game::CDrawer* __fastcall ScalarDeletingDestructor_42c9b0(s3re::game::CDrawer* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x0042ca00, game::CDrawer_Destroy), self, flags);  // CDrawer
}
s3re::game::CEventQueueOverflow* __fastcall ScalarDeletingDestructor_430440(s3re::game::CEventQueueOverflow* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00430460, game::CEventQueueOverflow_Destroy), self, flags);  // CEventQueueOverflow
}
s3re::game::MessageQueue* __fastcall ScalarDeletingDestructor_4308b0(s3re::game::framework::CWin32Handle* self, void*, std::uint32_t flags) {
    return SubobjectDeletingDestructor<s3re::game::MessageQueue>(S3RE_CALL(0x004308e0, game::CEventQueue_Destroy), self, flags);  // CEventQueue
}
s3re::watcom::SkipListDict<s3re::msvc6::String>* __fastcall ScalarDeletingDestructor_457d30(s3re::watcom::SkipListDict<s3re::msvc6::String>* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00457a90, watcom::SkipListDestructor_457a90), self, flags);  // WCValSkipListDict_unsigned_int_String
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_457d50(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00457bb0, watcom::SkipListDestructor_457bb0), self, flags);  // WCSkipListBase_WCSkipListDictKeyVal_unsigned_int_String
}
s3re::watcom::SkipListDict<s3re::watcom::VectorBase>* __fastcall ScalarDeletingDestructor_457d70(s3re::watcom::SkipListDict<s3re::watcom::VectorBase>* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00457d90, watcom::SkipListDestructor_457d90), self, flags);  // WCValSkipListDict_unsigned_int_WCValOrderedVector_String
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_457e80(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00457cb0, watcom::SkipListDestructor_457cb0), self, flags);  // WCSkipListBase_WCSkipListDictKeyVal_unsigned_int_WCValOrderedVector_String
}
s3re::game::CSiedlerMainWindowFields* __fastcall ScalarDeletingDestructor_45ad40(s3re::game::CSiedlerMainWindowFields* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x0045ad60, game::CSiedlerMainWindow_Destroy), self, flags);  // CSiedlerMainWindow
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_45d4e0(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x0045d500, watcom::SkipListDestructor_45d500), self, flags);  // WCValSkipListDict_int_HICON
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_45d560(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x0045d580, watcom::SkipListDestructor_45d580), self, flags);  // WCSkipListBase_WCSkipListDictKeyVal_int_HICON
}
s3re::watcom::IsvSList* __fastcall ScalarDeletingDestructor_462b80(s3re::watcom::IsvSList* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x004628f0, watcom::SListDestructor_4628f0), self, flags);  // WCPtrSList_Win32_CWin32Waitable
}
s3re::watcom::IsvSList* __fastcall ScalarDeletingDestructor_462ba0(s3re::watcom::IsvSList* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00462bc0, watcom::SListDestructor_462bc0), self, flags);  // WCValSList_Win32_CWin32Waitable
}
s3re::game::framework::CWin32WaitableBag<s3re::game::framework::CWin32Waitable>* __fastcall ScalarDeletingDestructor_4639a0(s3re::game::framework::CWin32WaitableBag<s3re::game::framework::CWin32Waitable>* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00463020, game::Win32_CWin32WaitableBag_Waitable_Destructor), self, flags);  // Win32::CWin32WaitableBag_Win32_CWin32Waitable
}
s3re::game::gfx::CMouseSurface* __fastcall ScalarDeletingDestructor_469050(s3re::game::gfx::CMouseSurface* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00469070, game::CMouseSurface_Destroy), self, flags);  // Dirk::CMouseSurface
}
s3re::game::menus::CDrawer* __fastcall ScalarDeletingDestructor_497e20(s3re::game::menus::CDrawer* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00497e40, game::DirectX_CGameDrawer_Destroy), self, flags);  // Menus::priv::CDrawer
}
s3re::watcom::SkipListDict<s3re::msvc6::String>* __fastcall ScalarDeletingDestructor_499370(s3re::watcom::SkipListDict<s3re::msvc6::String>* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00499150, watcom::SkipListDestructor_499150), self, flags);  // WCValSkipListDict_int_String
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_499390(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00499290, watcom::SkipListDestructor_499290), self, flags);  // WCSkipListBase_WCSkipListDictKeyVal_int_String
}
s3re::game::CCampaignEndDialog* __fastcall ScalarDeletingDestructor_49a190(s3re::game::ui::ElementThis<s3re::game::CCampaignEndDialog>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x0049a1d0, game::CCampaignEndDialog_Destroy), self, flags);  // Menus::priv::CCampaignEndDialog
}
s3re::game::CCreditsDialog* __fastcall ScalarDeletingDestructor_49a4b0(s3re::game::ui::ElementThis<s3re::game::CCreditsDialog>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x00492620, game::CCreditsDialog_Destroy), self, flags);  // Menus::priv::CCreditsDialog
}
s3re::game::CMessageBox* __fastcall ScalarDeletingDestructor_49a630(s3re::game::ui::ElementThis<s3re::game::CMessageBox>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x00492c50, game::CMessageBox_Destroy), self, flags);  // Menus::priv::CMessageBox
}
s3re::game::CMainMenu* __fastcall ScalarDeletingDestructor_49a7a0(s3re::game::ui::ElementThis<s3re::game::CMainMenu>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x0049a7e0, game::CMainMenu_Destroy), self, flags);  // Menus::priv::CMainMenu
}
s3re::game::CGameSetupDialog* __fastcall ScalarDeletingDestructor_49ab60(s3re::game::ui::ElementThis<s3re::game::CGameSetupDialog>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x00486950, game::CGameSetupDialog_Destroy), self, flags);  // Menus::priv::CGameSetupDialog
}
s3re::game::CNationSelectDialog* __fastcall ScalarDeletingDestructor_49acd0(s3re::game::ui::ElementThis<s3re::game::CNationSelectDialog>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x0049ad10, game::CNationSelectDialog_Destroy), self, flags);  // Menus::priv::CNationSelectDialog
}
s3re::game::CBriefingDialog* __fastcall ScalarDeletingDestructor_49b180(s3re::game::ui::ElementThis<s3re::game::CBriefingDialog>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x0049b1c0, game::CBriefingDialog_Destroy), self, flags);  // Menus::priv::CBriefingDialog
}
s3re::game::CCampaignDialog* __fastcall ScalarDeletingDestructor_49b4a0(s3re::game::ui::ElementThis<s3re::game::CCampaignDialog>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x004797e0, game::CCampaignDialog_Destroy), self, flags);  // Menus::priv::CCampaignDialog
}
s3re::game::CMapSelectDialog* __fastcall ScalarDeletingDestructor_49b9d0(s3re::game::ui::ElementThis<s3re::game::CMapSelectDialog>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x004816f0, game::CMapSelectDialog_Destroy), self, flags);  // Menus::priv::CMapSelectDialog
}
s3re::game::CGameStatsDialog* __fastcall ScalarDeletingDestructor_49bb40(s3re::game::ui::ElementThis<s3re::game::CGameStatsDialog>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x00492270, game::CGameStatsDialog_Destroy), self, flags);  // Menus::priv::CGameStatsDialog
}
s3re::game::CGameLaunchDialog* __fastcall ScalarDeletingDestructor_49bcb0(s3re::game::ui::ElementThis<s3re::game::CGameLaunchDialog>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x0049bcf0, game::CGameLaunchDialog_Destroy), self, flags);  // Menus::priv::CGameLaunchDialog
}
s3re::game::net::CEventFile* __fastcall ScalarDeletingDestructor_49da90(s3re::game::net::CEventFile* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x0049dab0, game::CEventFile_Destroy), self, flags);  // CEventFile
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_4a6c00(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x004a6a40, watcom::SkipListDestructor_4a6a40), self, flags);  // WCValSkipListDict_unsigned_int_int
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_4a6c20(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x004a6c40, watcom::SkipListDestructor_4a6c40), self, flags);  // WCSkipListBase_WCSkipListDictKeyVal_unsigned_int_int
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_4a6ca0(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x004a6b40, watcom::SkipListDestructor_4a6b40), self, flags);  // WCValSkipListDict_unsigned_int_void
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_4a6cc0(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x004a6ce0, watcom::SkipListDestructor_4a6ce0), self, flags);  // WCSkipListBase_WCSkipListDictKeyVal_unsigned_int_void
}
s3re::game::CTextSurface* __fastcall ScalarDeletingDestructor_4a7840(s3re::game::CTextSurface* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x004a7860, game::CTextSurface_Destroy), self, flags);  // Dirk::CTextSurface
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_4a8e70(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x004a8e10, watcom::SkipListDestructor_4a8e10), self, flags);  // WCValSkipListDict_int_HFONT
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_4a8e90(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x004a8eb0, watcom::SkipListDestructor_4a8eb0), self, flags);  // WCSkipListBase_WCSkipListDictKeyVal_int_HFONT
}

// Purpose: The same for the DirectX and Win32 framework classes and their
// containers (wip/app-r4); the "sub" ones are a second base at +4.
s3re::game::framework::CGameMainWindow* __fastcall ScalarDeletingDestructor_5b5d10(s3re::game::framework::CGameMainWindow* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005b5d30, game::DirectX_CGameMainWindow_Destructor), self, flags);  // DirectX::CGameMainWindow
}
s3re::game::framework::CGameDrawer* __fastcall ScalarDeletingDestructor_5b6d50(s3re::game::framework::CGameDrawer* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005b6d70, game::DirectX_CGameDrawer_Destroy), self, flags);  // DirectX::CGameDrawer
}
s3re::watcom::IsvSList* __fastcall ScalarDeletingDestructor_5b7c70(s3re::watcom::IsvSList* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005b7950, watcom::SListDestructor_5b7950), self, flags);  // WCPtrSList_DirectX_CGameThread
}
s3re::watcom::IsvSList* __fastcall ScalarDeletingDestructor_5b7c90(s3re::watcom::IsvSList* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005b79c0, watcom::SListDestructor_5b79c0), self, flags);  // WCPtrSList_DirectX_CSurface
}
s3re::watcom::IsvSList* __fastcall ScalarDeletingDestructor_5b7cb0(s3re::watcom::IsvSList* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005b7a30, watcom::SListDestructor_5b7a30), self, flags);  // WCPtrSList_DirectX_CPalette
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_5b7cd0(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005b7ac0, watcom::ElementVectorDestructor_5b7ac0), self, flags);  // WCValOrderedVector_DirectX_CDirectDrawDevice
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_5b7cf0(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005b7c10, watcom::VectorDestructor_5b7c10), self, flags);  // WCValOrderedVector_DirectX_CDisplayMode
}
s3re::watcom::IsvSList* __fastcall ScalarDeletingDestructor_5b7d70(s3re::watcom::IsvSList* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005b7d90, watcom::SListDestructor_5b7d90), self, flags);  // WCValSList_DirectX_CSurface
}
s3re::watcom::IsvSList* __fastcall ScalarDeletingDestructor_5b7e30(s3re::watcom::IsvSList* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005b7e50, watcom::SListDestructor_5b7e50), self, flags);  // WCValSList_DirectX_CPalette
}
s3re::game::framework::CWin32WaitableBag<s3re::game::framework::CGameThread>* __fastcall ScalarDeletingDestructor_5b8440(s3re::game::framework::CWin32WaitableBag<s3re::game::framework::CGameThread>* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005b8460, game::Win32_CWin32WaitableBag_CGameThread_Destructor), self, flags);  // Win32::CWin32WaitableBag_DirectX_CGameThread
}
s3re::game::framework::DirectDrawDevice* __fastcall ScalarDeletingDestructor_5b8540(s3re::game::framework::DirectDrawDevice* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005b7670, game::DirectX_CDirectDrawDevice_Destroy), self, flags);  // DirectX::CDirectDrawDevice
}
s3re::game::framework::CMainWindow* __fastcall ScalarDeletingDestructor_5b8fe0(s3re::game::framework::CMainWindow* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x006100c0, game::Win32_CWindow_Destructor), self, flags);  // Win32::CMainWindow
}
s3re::game::framework::CDirectInputDevice* __fastcall ScalarDeletingDestructor_5b9e00(s3re::game::framework::CDirectInputDevice* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005b9e40, game::DirectX_CDirectInputDevice_Destroy), self, flags);  // DirectX::CDirectInputDevice
}
s3re::game::framework::CDirectInputErrorHandler* __fastcall ScalarDeletingDestructor_5b9e20(s3re::game::framework::CDirectInputErrorHandler* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005befd0, game::Win32_CObject_Destroy), self, flags);  // DirectX::CDirectInputErrorHandler
}
s3re::game::framework::CDIMouse* __fastcall ScalarDeletingDestructor_5ba1a0(s3re::game::framework::CDIMouse* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005ba1c0, game::DirectX_CDIMouse_Destroy), self, flags);  // DirectX::CDIMouse
}
s3re::watcom::WCSkipNonTempBase* __fastcall ScalarDeletingDestructor_60bc80(s3re::watcom::WCSkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00423a10, WCSkipNonTempBase_Destroy), self, flags);  // WCSkipNonTempBase
}
s3re::game::framework::CWin32Handle* __fastcall ScalarDeletingDestructor_60be90(s3re::game::framework::CWin32Handle* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x0060beb0, game::Win32_CWin32Handle_Destroy), self, flags);  // Win32::CWin32Handle
}
s3re::game::framework::CWindowBase* __fastcall ScalarDeletingDestructor_60f980(s3re::game::framework::CWindowBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x0060f9a0, game::Win32_CWindowBase_Destructor), self, flags);  // Win32::CWindowBase
}
s3re::game::framework::CWindow* __fastcall ScalarDeletingDestructor_60fe70(s3re::game::framework::CWindow* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x0060fe90, game::Win32_CWindow_Destructor), self, flags);  // Win32::CWindow
}
s3re::game::framework::CFileNotFound* __fastcall ScalarDeletingDestructor_612040(s3re::game::framework::CFileNotFound* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00612060, game::Win32_CFileNotFound_Destroy), self, flags);  // Win32::CFileNotFound
}
s3re::game::framework::CCDAudio* __fastcall ScalarDeletingDestructor_6154e0(s3re::game::framework::CCDAudio* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00615500, game::Win32_CCDAudio_Destroy), self, flags);  // Win32::CCDAudio
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_616110(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00616050, watcom::SkipListDestructor_616050), self, flags);  // WCValSkipListDict_HWND___Win32_CCDAudio
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_616130(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00616150, watcom::SkipListDestructor_616150), self, flags);  // WCSkipListBase_WCSkipListDictKeyVal_HWND___Win32_CCDAudio
}
s3re::game::framework::CRegistryValueInfo* __fastcall ScalarDeletingDestructor_616300(s3re::game::framework::CRegistryValueInfo* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00616320, game::Win32_CRegistryValueInfo_Destroy), self, flags);  // Win32::CRegistryValueInfo
}
s3re::game::framework::CRegistryKey* __fastcall ScalarDeletingDestructor_616440(s3re::game::framework::CRegistryKey* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00616490, game::Win32_CRegistryKey_Destroy), self, flags);  // Win32::CRegistryKey
}
s3re::game::framework::CFile* __fastcall ScalarDeletingDestructor_6195e0(s3re::game::framework::CFile* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00619600, game::Win32_CWin32Handle_Destroy), self, flags);  // Win32::CFile
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_61ab10(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x0061aab0, watcom::VectorDestructor_61aab0), self, flags);  // WCValOrderedVector_void
}
s3re::game::framework::CGameThread* __fastcall ScalarDeletingDestructor_5b6070(s3re::game::framework::CWin32Handle* self, void*, std::uint32_t flags) {
    return SubobjectDeletingDestructor<s3re::game::framework::CGameThread>(S3RE_CALL(0x005b60a0, game::DirectX_CGameThread_Destroy), self, flags);  // DirectX::CGameThread
}
s3re::game::framework::CGameDrawThread* __fastcall ScalarDeletingDestructor_5b6570(s3re::game::framework::CWin32Handle* self, void*, std::uint32_t flags) {
    return SubobjectDeletingDestructor<s3re::game::framework::CGameDrawThread>(S3RE_CALL(0x005b65a0, game::DirectX_CGameDrawThread_Destroy), self, flags);  // DirectX::CGameDrawThread
}
s3re::game::framework::CWin32Waitable* __fastcall ScalarDeletingDestructor_60bf90(s3re::game::framework::CWin32Handle* self, void*, std::uint32_t flags) {
    return SubobjectDeletingDestructor<s3re::game::framework::CWin32Waitable>(S3RE_CALL(0x0060bfe0, game::Win32_CWin32Waitable_Destroy), self, flags);  // Win32::CWin32Waitable
}
s3re::game::framework::CEvent* __fastcall ScalarDeletingDestructor_60ca00(s3re::game::framework::CWin32Handle* self, void*, std::uint32_t flags) {
    return SubobjectDeletingDestructor<s3re::game::framework::CEvent>(S3RE_CALL(0x0060c790, game::Win32_CWin32Waitable_Destroy), self, flags);  // Win32::CEvent
}
s3re::game::framework::CTimer* __fastcall ScalarDeletingDestructor_60cf70(s3re::game::framework::CWin32Handle* self, void*, std::uint32_t flags) {
    return SubobjectDeletingDestructor<s3re::game::framework::CTimer>(S3RE_CALL(0x0060cfa0, game::Win32_CTimer_Destroy), self, flags);  // Win32::CTimer
}
s3re::game::framework::CThread* __fastcall ScalarDeletingDestructor_60dfc0(s3re::game::framework::CWin32Handle* self, void*, std::uint32_t flags) {
    return SubobjectDeletingDestructor<s3re::game::framework::CThread>(S3RE_CALL(0x0060dff0, game::Win32_CThread_Destroy), self, flags);  // Win32::CThread
}

// Purpose: Destroys a list box or dropdown that is a member of a dialog
// (its own destructor, then its virtual base CScreenElement).
void __fastcall CompleteDestructor_421fa0(s3re::game::ui::CListBox* self, void*) {
    VirtualBaseDestructor(S3RE_CALL(0x00421fc0, game::CListBox_Destroy), self);
}
void __fastcall CompleteDestructor_4816d0(s3re::game::CDropdown* self, void*) {
    VirtualBaseDestructor(S3RE_CALL(0x0042b380, game::CDropdown_Destroy), self);
}
std::uint32_t __fastcall CompleteDestructor_41e270(s3re::game::ui::CImageButton* self, void*) {
    return VirtualBaseDestructorResult(S3RE_CALL(0x0041b630, CImageButton_Destroy), self);  // CImageButton
}
void __fastcall CompleteDestructor_41eff0(s3re::game::CVScrollBar* self, void*) {
    VirtualBaseDestructor(S3RE_CALL(0x0041f010, game::CVScrollBar_Destroy), self);  // CVScrollBar
}
std::uint32_t __fastcall CompleteDestructor_421f30(s3re::game::ui::CEditControl* self, void*) {
    return VirtualBaseDestructorResult(S3RE_CALL(0x00421f50, game::CEditControl_Destroy), self);  // CEditControl
}
void __fastcall CompleteDestructor_423850(s3re::game::ui::CScreenGroup* self, void*) {
    VirtualBaseDestructor(S3RE_CALL(0x00416da0, game::CScreenGroup_Destroy), self);  // CScreenGroup
}
std::uint32_t __fastcall CompleteDestructor_439520(s3re::game::ui::CTextButton* self, void*) {
    return VirtualBaseDestructorResult(S3RE_CALL(0x0042ab70, game::CTextButton_Destroy), self);  // CTextButton
}
std::uint32_t __fastcall CompleteDestructor_4416e0(s3re::game::ui::CTextView* self, void*) {
    return VirtualBaseDestructorResult(S3RE_CALL(0x0042a380, game::CTextView_Destroy), self);  // CTextView
}
void __fastcall CompleteDestructor_441700(s3re::game::ui::CListView* self, void*) {
    VirtualBaseDestructor(S3RE_CALL(0x00423870, game::CListView_Destroy), self);  // CListView
}
void __fastcall CompleteDestructor_441720(s3re::game::ui::CAnimatedButton* self, void*) {
    VirtualBaseDestructor(S3RE_CALL(0x0042a280, CAnimatedButton_Destroy), self);  // CAnimatedButton
}
std::uint32_t __fastcall CompleteDestructor_476ef0(s3re::game::CButton* self, void*) {
    return VirtualBaseDestructorResult(S3RE_CALL(0x0041a900, game::CButton_Destroy), self);  // CButton
}
void __fastcall CompleteDestructor_486930(s3re::game::CUpDown* self, void*) {
    VirtualBaseDestructor(S3RE_CALL(0x0042b100, game::CUpDown_Destroy), self);  // CUpDown
}

// Purpose: The same for the Watcom containers of the lobby, the network
// and the display code (wip/watcom-r6).
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_44cd30(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x0044c4e0, watcom::ElementVectorDestructor_44c4e0), self, flags);  // WCValSortedVector_LobbyClient_CPlayer
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_44cd50(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x0044c580, watcom::ElementVectorDestructor_44c580), self, flags);  // WCValSortedVector_LobbyClient_CGroup
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_44cdb0(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x0044cb20, watcom::ElementVectorDestructor_44cb20), self, flags);  // WCValOrderedVector_LobbyClient_CPrivateChat
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_44cdd0(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x0044cbe0, watcom::ElementVectorDestructor_44cbe0), self, flags);  // WCValOrderedVector_LobbyClient_CChatMessage
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_462c30(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x004629a0, watcom::ElementVectorDestructor_4629a0), self, flags);  // WCValSortedVector_DirectX_CRunningSession
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_468310(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x004627b0, watcom::ElementVectorDestructor_4627b0), self, flags);  // WCValOrderedVector_DirectX_CConnectionShortcut
}
s3re::watcom::SkipListDict<s3re::watcom::VectorBase>* __fastcall ScalarDeletingDestructor_4724a0(s3re::watcom::SkipListDict<s3re::watcom::VectorBase>* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00472060, watcom::SkipListDestructor_472060), self, flags);  // WCValSkipListDict_unsigned_long_WCPtrSortedVector_CExecuteType
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_4724c0(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00472120, watcom::SkipListDestructor_472120), self, flags);  // WCSkipListBase_WCSkipListDictKeyVal_unsigned_long_WCPtrSortedVector_CExecuteType
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_472560(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00472580, watcom::SkipListDestructor_472580), self, flags);  // WCValSkipListDict_unsigned_long_CNetSession_CSyncInfo
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_4725e0(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00472600, watcom::SkipListDestructor_472600), self, flags);  // WCSkipListBase_WCSkipListDictKeyVal_unsigned_long_CNetSession_CSyncInfo
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_5416f0(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00541690, watcom::VectorDestructor_541690), self, flags);  // WCValSortedVector_Lobby_CGamePlayerStatus
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_5bdc50(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005bdbd0, watcom::VectorDestructor_5bdbd0), self, flags);  // WCValSortedVector_DirectX_CGameNetSession_CPlayerIndex
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_5ddcd0(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005dd760, watcom::ElementVectorDestructor_5dd760), self, flags);  // WCValOrderedVector_Lobby_CImageDescription
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_5ddcf0(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005dd8a0, watcom::ElementVectorDestructor_5dd8a0), self, flags);  // WCValOrderedVector_Lobby_CSocketAddress
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_5ddd10(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005dd9c0, watcom::ElementVectorDestructor_5dd9c0), self, flags);  // WCValOrderedVector_Lobby_CLMLobbyServerList_CServerData
}
s3re::watcom::SListObject* __fastcall ScalarDeletingDestructor_5ddd30(s3re::watcom::SListObject* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005ddaf0, watcom::SListDestructor_5ddaf0), self, flags);  // WCQueue_LobbyClient_CStatusMessage_WCValSList_LobbyClient_CStatusMessage
}
s3re::watcom::IsvSList* __fastcall ScalarDeletingDestructor_5ddd50(s3re::watcom::IsvSList* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005ddd70, watcom::SListDestructor_5ddd70), self, flags);  // WCValSList_LobbyClient_CStatusMessage
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_5ddde0(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005ddba0, watcom::ElementVectorDestructor_5ddba0), self, flags);  // WCValSortedVector_LobbyClient_priv_CLobbyServer
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_5f3f20(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005f3de0, watcom::VectorDestructor_5f3de0), self, flags);  // WCPtrSortedVector_Lobby_CSocketAddress
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_609db0(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00609940, watcom::ElementVectorDestructor_609940), self, flags);  // WCValOrderedVector_Lobby_CLMGeneric
}
s3re::game::lobby_protocol::BlockDict* __fastcall ScalarDeletingDestructor_609dd0(s3re::game::lobby_protocol::BlockDict* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00609aa0, watcom::SkipListDestructor_609aa0), self, flags);  // WCValSkipListDict_unsigned_int_Lobby_CLMMessageBlock
}
s3re::watcom::SkipNonTempBase* __fastcall ScalarDeletingDestructor_609df0(s3re::watcom::SkipNonTempBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00609bb0, watcom::SkipListDestructor_609bb0), self, flags);  // WCSkipListBase_WCSkipListDictKeyVal_unsigned_int_Lobby_CLMMessageBlock
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_609e10(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00609c40, watcom::ElementVectorDestructor_609c40), self, flags);  // WCValOrderedVector_Lobby_priv_CPlayerIndex
}
s3re::watcom::VectorBase* __fastcall ScalarDeletingDestructor_609e30(s3re::watcom::VectorBase* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00609d10, watcom::ElementVectorDestructor_609d10), self, flags);  // WCValOrderedVector_Lobby_CLMMessageBlock
}

// lobbydialogs-r15: the lobby screens' classes.
s3re::game::lobby::ChatMessage* __fastcall ScalarDeletingDestructor_44ebe0(s3re::game::lobby::ChatMessage* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x005dc350, game::LobbyClient_CChatMessage_Destroy), self, flags);  // LobbyClient::CChatMessage
}
s3re::game::CLobbyManager* __fastcall ScalarDeletingDestructor_450bf0(s3re::game::CLobbyManager* self, void*, std::uint32_t flags) {
    return DeletingDestructor(S3RE_CALL(0x00450c10, game::ui::CLobbyManager_Destroy), self, flags);  // Menus::priv::CLobbyManager
}
s3re::game::CCreatePlayerDialog* __fastcall ScalarDeletingDestructor_44ec10(s3re::game::ui::ElementThis<s3re::game::CCreatePlayerDialog>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x0044ec50, game::ui::CCreatePlayerDialog_Destroy), self, flags);  // Menus::priv::CCreatePlayerDialog
}
s3re::game::CCreateGroupDialog* __fastcall ScalarDeletingDestructor_44ef80(s3re::game::ui::ElementThis<s3re::game::CCreateGroupDialog>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x0044efc0, game::ui::CCreateGroupDialog_Destroy), self, flags);  // Menus::priv::CCreateGroupDialog
}
s3re::game::CLogonDialog* __fastcall ScalarDeletingDestructor_44f300(s3re::game::ui::ElementThis<s3re::game::CLogonDialog>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x0044f340, game::ui::CLogonDialog_Destroy), self, flags);  // Menus::priv::CLogonDialog
}
s3re::game::CDownloadDialog* __fastcall ScalarDeletingDestructor_44f6b0(s3re::game::ui::ElementThis<s3re::game::CDownloadDialog>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x0043d090, game::ui::CDownloadDialog_Destroy), self, flags);  // Menus::priv::CDownloadDialog
}
s3re::game::CLogonStatusDialog* __fastcall ScalarDeletingDestructor_44f740(s3re::game::ui::ElementThis<s3re::game::CLogonStatusDialog>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x0044f780, game::ui::CLogonStatusDialog_Destroy), self, flags);  // Menus::priv::CLogonStatusDialog
}
s3re::game::CLobbyDialog* __fastcall ScalarDeletingDestructor_44f970(s3re::game::ui::ElementThis<s3re::game::CLobbyDialog>* self, void*, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(S3RE_CALL(0x00441850, game::CLobbyDialog_Destroy), self, flags);  // Menus::priv::CLobbyDialog
}

S3RE_HOOK(0x0044e300, ScalarDeletingDestructor_44e300, decltype(&ScalarDeletingDestructor_44e300),
          Original_ScalarDeletingDestructor_44e300, ScalarDeletingDestructor_44e300);
S3RE_HOOK(0x0044e320, ScalarDeletingDestructor_44e320, decltype(&ScalarDeletingDestructor_44e320),
          Original_ScalarDeletingDestructor_44e320, ScalarDeletingDestructor_44e320);
S3RE_HOOK(0x004639c0, ScalarDeletingDestructor_4639c0, decltype(&ScalarDeletingDestructor_4639c0),
          Original_ScalarDeletingDestructor_4639c0, ScalarDeletingDestructor_4639c0);
S3RE_HOOK(0x0046db20, ScalarDeletingDestructor_46db20, decltype(&ScalarDeletingDestructor_46db20),
          Original_ScalarDeletingDestructor_46db20, ScalarDeletingDestructor_46db20);
S3RE_HOOK(0x0041d990, ScalarDeletingDestructor_41d990, decltype(&ScalarDeletingDestructor_41d990),
          Original_ScalarDeletingDestructor_41d990, ScalarDeletingDestructor_41d990);
S3RE_HOOK(0x004993d0, ScalarDeletingDestructor_4993d0, decltype(&ScalarDeletingDestructor_4993d0),
          Original_ScalarDeletingDestructor_4993d0, ScalarDeletingDestructor_4993d0);
S3RE_HOOK(0x0049cb50, ScalarDeletingDestructor_49cb50, decltype(&ScalarDeletingDestructor_49cb50),
          Original_ScalarDeletingDestructor_49cb50, ScalarDeletingDestructor_49cb50);
S3RE_HOOK(0x004a5b20, ScalarDeletingDestructor_4a5b20, decltype(&ScalarDeletingDestructor_4a5b20),
          Original_ScalarDeletingDestructor_4a5b20, ScalarDeletingDestructor_4a5b20);
S3RE_HOOK(0x0042a710, ScalarDeletingDestructor_42a710, decltype(&ScalarDeletingDestructor_42a710),
          Original_ScalarDeletingDestructor_42a710, ScalarDeletingDestructor_42a710);
S3RE_HOOK(0x0042af60, ScalarDeletingDestructor_42af60, decltype(&ScalarDeletingDestructor_42af60),
          Original_ScalarDeletingDestructor_42af60, ScalarDeletingDestructor_42af60);
S3RE_HOOK(0x0042b340, ScalarDeletingDestructor_42b340, decltype(&ScalarDeletingDestructor_42b340),
          Original_ScalarDeletingDestructor_42b340, ScalarDeletingDestructor_42b340);
S3RE_HOOK(0x0049b610, ScalarDeletingDestructor_49b610, decltype(&ScalarDeletingDestructor_49b610),
          Original_ScalarDeletingDestructor_49b610, ScalarDeletingDestructor_49b610);
S3RE_HOOK(0x00405360, ScalarDeletingDestructor_405360, decltype(&ScalarDeletingDestructor_405360),
          Original_ScalarDeletingDestructor_405360, ScalarDeletingDestructor_405360);
S3RE_HOOK(0x004281d0, ScalarDeletingDestructor_4281d0, decltype(&ScalarDeletingDestructor_4281d0),
          Original_ScalarDeletingDestructor_4281d0, ScalarDeletingDestructor_4281d0);
S3RE_HOOK(0x0040a1b0, ScalarDeletingDestructor_40a1b0, decltype(&ScalarDeletingDestructor_40a1b0),
          Original_ScalarDeletingDestructor_40a1b0, ScalarDeletingDestructor_40a1b0);
S3RE_HOOK(0x00414390, ScalarDeletingDestructor_414390, decltype(&ScalarDeletingDestructor_414390),
          Original_ScalarDeletingDestructor_414390, ScalarDeletingDestructor_414390);
S3RE_HOOK(0x004281f0, ScalarDeletingDestructor_4281f0, decltype(&ScalarDeletingDestructor_4281f0),
          Original_ScalarDeletingDestructor_4281f0, ScalarDeletingDestructor_4281f0);
S3RE_HOOK(0x00428210, ScalarDeletingDestructor_428210, decltype(&ScalarDeletingDestructor_428210),
          Original_ScalarDeletingDestructor_428210, ScalarDeletingDestructor_428210);
S3RE_HOOK(0x004375d0, ScalarDeletingDestructor_4375d0, decltype(&ScalarDeletingDestructor_4375d0),
          Original_ScalarDeletingDestructor_4375d0, ScalarDeletingDestructor_4375d0);
S3RE_HOOK(0x00437610, ScalarDeletingDestructor_437610, decltype(&ScalarDeletingDestructor_437610),
          Original_ScalarDeletingDestructor_437610, ScalarDeletingDestructor_437610);
S3RE_HOOK(0x0044cd70, ScalarDeletingDestructor_44cd70, decltype(&ScalarDeletingDestructor_44cd70),
          Original_ScalarDeletingDestructor_44cd70, ScalarDeletingDestructor_44cd70);
S3RE_HOOK(0x0044cd90, ScalarDeletingDestructor_44cd90, decltype(&ScalarDeletingDestructor_44cd90),
          Original_ScalarDeletingDestructor_44cd90, ScalarDeletingDestructor_44cd90);
S3RE_HOOK(0x0044cdf0, ScalarDeletingDestructor_44cdf0, decltype(&ScalarDeletingDestructor_44cdf0),
          Original_ScalarDeletingDestructor_44cdf0, ScalarDeletingDestructor_44cdf0);
S3RE_HOOK(0x00457d10, ScalarDeletingDestructor_457d10, decltype(&ScalarDeletingDestructor_457d10),
          Original_ScalarDeletingDestructor_457d10, ScalarDeletingDestructor_457d10);
S3RE_HOOK(0x00462b60, ScalarDeletingDestructor_462b60, decltype(&ScalarDeletingDestructor_462b60),
          Original_ScalarDeletingDestructor_462b60, ScalarDeletingDestructor_462b60);
S3RE_HOOK(0x00462c50, ScalarDeletingDestructor_462c50, decltype(&ScalarDeletingDestructor_462c50),
          Original_ScalarDeletingDestructor_462c50, ScalarDeletingDestructor_462c50);
S3RE_HOOK(0x004724e0, ScalarDeletingDestructor_4724e0, decltype(&ScalarDeletingDestructor_4724e0),
          Original_ScalarDeletingDestructor_4724e0, ScalarDeletingDestructor_4724e0);
S3RE_HOOK(0x00472500, ScalarDeletingDestructor_472500, decltype(&ScalarDeletingDestructor_472500),
          Original_ScalarDeletingDestructor_472500, ScalarDeletingDestructor_472500);
S3RE_HOOK(0x00472520, ScalarDeletingDestructor_472520, decltype(&ScalarDeletingDestructor_472520),
          Original_ScalarDeletingDestructor_472520, ScalarDeletingDestructor_472520);
S3RE_HOOK(0x00472540, ScalarDeletingDestructor_472540, decltype(&ScalarDeletingDestructor_472540),
          Original_ScalarDeletingDestructor_472540, ScalarDeletingDestructor_472540);
S3RE_HOOK(0x004726c0, ScalarDeletingDestructor_4726c0, decltype(&ScalarDeletingDestructor_4726c0),
          Original_ScalarDeletingDestructor_4726c0, ScalarDeletingDestructor_4726c0);
S3RE_HOOK(0x00499350, ScalarDeletingDestructor_499350, decltype(&ScalarDeletingDestructor_499350),
          Original_ScalarDeletingDestructor_499350, ScalarDeletingDestructor_499350);
S3RE_HOOK(0x004993b0, ScalarDeletingDestructor_4993b0, decltype(&ScalarDeletingDestructor_4993b0),
          Original_ScalarDeletingDestructor_4993b0, ScalarDeletingDestructor_4993b0);
S3RE_HOOK(0x004375f0, ScalarDeletingDestructor_4375f0, decltype(&ScalarDeletingDestructor_4375f0),
          Original_ScalarDeletingDestructor_4375f0, ScalarDeletingDestructor_4375f0);
S3RE_HOOK(0x00414b90, ScalarDeletingDestructor_414b90, decltype(&ScalarDeletingDestructor_414b90),
          Original_ScalarDeletingDestructor_414b90, ScalarDeletingDestructor_414b90);
S3RE_HOOK(0x005c23b0, ScalarDeletingDestructor_5c23b0, decltype(&ScalarDeletingDestructor_5c23b0),
          Original_ScalarDeletingDestructor_5c23b0, ScalarDeletingDestructor_5c23b0);
S3RE_HOOK(0x005c2780, ScalarDeletingDestructor_5c2780, decltype(&ScalarDeletingDestructor_5c2780),
          Original_ScalarDeletingDestructor_5c2780, ScalarDeletingDestructor_5c2780);
S3RE_HOOK(0x005c1810, ScalarDeletingDestructor_5c1810, decltype(&ScalarDeletingDestructor_5c1810),
          Original_ScalarDeletingDestructor_5c1810, ScalarDeletingDestructor_5c1810);
S3RE_HOOK(0x005b88c0, ScalarDeletingDestructor_5b88c0, decltype(&ScalarDeletingDestructor_5b88c0),
          Original_ScalarDeletingDestructor_5b88c0, ScalarDeletingDestructor_5b88c0);
S3RE_HOOK(0x005c34b0, ScalarDeletingDestructor_5c34b0, decltype(&ScalarDeletingDestructor_5c34b0),
          Original_ScalarDeletingDestructor_5c34b0, ScalarDeletingDestructor_5c34b0);
S3RE_HOOK(0x005c34d0, ScalarDeletingDestructor_5c34d0, decltype(&ScalarDeletingDestructor_5c34d0),
          Original_ScalarDeletingDestructor_5c34d0, ScalarDeletingDestructor_5c34d0);
S3RE_HOOK(0x005ffb20, ScalarDeletingDestructor_5ffb20, decltype(&ScalarDeletingDestructor_5ffb20),
          Original_ScalarDeletingDestructor_5ffb20, ScalarDeletingDestructor_5ffb20);
S3RE_HOOK(0x005ffb40, ScalarDeletingDestructor_5ffb40, decltype(&ScalarDeletingDestructor_5ffb40),
          Original_ScalarDeletingDestructor_5ffb40, ScalarDeletingDestructor_5ffb40);
S3RE_HOOK(0x005ffbc0, ScalarDeletingDestructor_5ffbc0, decltype(&ScalarDeletingDestructor_5ffbc0),
          Original_ScalarDeletingDestructor_5ffbc0, ScalarDeletingDestructor_5ffbc0);
S3RE_HOOK(0x005ffbe0, ScalarDeletingDestructor_5ffbe0, decltype(&ScalarDeletingDestructor_5ffbe0),
          Original_ScalarDeletingDestructor_5ffbe0, ScalarDeletingDestructor_5ffbe0);
S3RE_HOOK(0x00614130, ScalarDeletingDestructor_614130, decltype(&ScalarDeletingDestructor_614130),
          Original_ScalarDeletingDestructor_614130, ScalarDeletingDestructor_614130);
S3RE_HOOK(0x005b93a0, ScalarDeletingDestructor_5b93a0, decltype(&ScalarDeletingDestructor_5b93a0),
          Original_ScalarDeletingDestructor_5b93a0, ScalarDeletingDestructor_5b93a0);
S3RE_HOOK(0x005be3c0, ScalarDeletingDestructor_5be3c0, decltype(&ScalarDeletingDestructor_5be3c0),
          Original_ScalarDeletingDestructor_5be3c0, ScalarDeletingDestructor_5be3c0);
S3RE_HOOK(0x005bfff0, ScalarDeletingDestructor_5bfff0, decltype(&ScalarDeletingDestructor_5bfff0),
          Original_ScalarDeletingDestructor_5bfff0, ScalarDeletingDestructor_5bfff0);
S3RE_HOOK(0x0060e590, ScalarDeletingDestructor_60e590, decltype(&ScalarDeletingDestructor_60e590),
          Original_ScalarDeletingDestructor_60e590, ScalarDeletingDestructor_60e590);
S3RE_HOOK(0x0060e5b0, ScalarDeletingDestructor_60e5b0, decltype(&ScalarDeletingDestructor_60e5b0),
          Original_ScalarDeletingDestructor_60e5b0, ScalarDeletingDestructor_60e5b0);
S3RE_HOOK(0x00610810, ScalarDeletingDestructor_610810, decltype(&ScalarDeletingDestructor_610810),
          Original_ScalarDeletingDestructor_610810, ScalarDeletingDestructor_610810);
S3RE_HOOK(0x00612770, ScalarDeletingDestructor_612770, decltype(&ScalarDeletingDestructor_612770),
          Original_ScalarDeletingDestructor_612770, ScalarDeletingDestructor_612770);
S3RE_HOOK(0x00612c60, ScalarDeletingDestructor_612c60, decltype(&ScalarDeletingDestructor_612c60),
          Original_ScalarDeletingDestructor_612c60, ScalarDeletingDestructor_612c60);
S3RE_HOOK(0x00613320, ScalarDeletingDestructor_613320, decltype(&ScalarDeletingDestructor_613320),
          Original_ScalarDeletingDestructor_613320, ScalarDeletingDestructor_613320);
S3RE_HOOK(0x00613bb0, ScalarDeletingDestructor_613bb0, decltype(&ScalarDeletingDestructor_613bb0),
          Original_ScalarDeletingDestructor_613bb0, ScalarDeletingDestructor_613bb0);
S3RE_HOOK(0x00614ee0, ScalarDeletingDestructor_614ee0, decltype(&ScalarDeletingDestructor_614ee0),
          Original_ScalarDeletingDestructor_614ee0, ScalarDeletingDestructor_614ee0);
S3RE_HOOK(0x00615150, ScalarDeletingDestructor_615150, decltype(&ScalarDeletingDestructor_615150),
          Original_ScalarDeletingDestructor_615150, ScalarDeletingDestructor_615150);
S3RE_HOOK(0x006003e0, ScalarDeletingDestructor_6003e0, decltype(&ScalarDeletingDestructor_6003e0),
          Original_ScalarDeletingDestructor_6003e0, ScalarDeletingDestructor_6003e0);
S3RE_HOOK(0x00600750, ScalarDeletingDestructor_600750, decltype(&ScalarDeletingDestructor_600750),
          Original_ScalarDeletingDestructor_600750, ScalarDeletingDestructor_600750);
S3RE_HOOK(0x00600ac0, ScalarDeletingDestructor_600ac0, decltype(&ScalarDeletingDestructor_600ac0),
          Original_ScalarDeletingDestructor_600ac0, ScalarDeletingDestructor_600ac0);
S3RE_HOOK(0x005c0720, ScalarDeletingDestructor_5c0720, decltype(&ScalarDeletingDestructor_5c0720),
          Original_ScalarDeletingDestructor_5c0720, ScalarDeletingDestructor_5c0720);
S3RE_HOOK(0x005c0b90, ScalarDeletingDestructor_5c0b90, decltype(&ScalarDeletingDestructor_5c0b90),
          Original_ScalarDeletingDestructor_5c0b90, ScalarDeletingDestructor_5c0b90);
S3RE_HOOK(0x005c4d10, ScalarDeletingDestructor_5c4d10, decltype(&ScalarDeletingDestructor_5c4d10),
          Original_ScalarDeletingDestructor_5c4d10, ScalarDeletingDestructor_5c4d10);
S3RE_HOOK(0x005d9ba0, ScalarDeletingDestructor_5d9ba0, decltype(&ScalarDeletingDestructor_5d9ba0),
          Original_ScalarDeletingDestructor_5d9ba0, ScalarDeletingDestructor_5d9ba0);
S3RE_HOOK(0x005d9ea0, ScalarDeletingDestructor_5d9ea0, decltype(&ScalarDeletingDestructor_5d9ea0),
          Original_ScalarDeletingDestructor_5d9ea0, ScalarDeletingDestructor_5d9ea0);
S3RE_HOOK(0x005da880, ScalarDeletingDestructor_5da880, decltype(&ScalarDeletingDestructor_5da880),
          Original_ScalarDeletingDestructor_5da880, ScalarDeletingDestructor_5da880);
S3RE_HOOK(0x005dc550, ScalarDeletingDestructor_5dc550, decltype(&ScalarDeletingDestructor_5dc550),
          Original_ScalarDeletingDestructor_5dc550, ScalarDeletingDestructor_5dc550);
S3RE_HOOK(0x005dca20, ScalarDeletingDestructor_5dca20, decltype(&ScalarDeletingDestructor_5dca20),
          Original_ScalarDeletingDestructor_5dca20, ScalarDeletingDestructor_5dca20);
S3RE_HOOK(0x005e04c0, ScalarDeletingDestructor_5e04c0, decltype(&ScalarDeletingDestructor_5e04c0),
          Original_ScalarDeletingDestructor_5e04c0, ScalarDeletingDestructor_5e04c0);
S3RE_HOOK(0x0044ebe0, ScalarDeletingDestructor_44ebe0, decltype(&ScalarDeletingDestructor_44ebe0),
          Original_ScalarDeletingDestructor_44ebe0, ScalarDeletingDestructor_44ebe0);
S3RE_HOOK(0x00450bf0, ScalarDeletingDestructor_450bf0, decltype(&ScalarDeletingDestructor_450bf0),
          Original_ScalarDeletingDestructor_450bf0, ScalarDeletingDestructor_450bf0);
S3RE_HOOK(0x0044ec10, ScalarDeletingDestructor_44ec10, decltype(&ScalarDeletingDestructor_44ec10),
          Original_ScalarDeletingDestructor_44ec10, ScalarDeletingDestructor_44ec10);
S3RE_HOOK(0x0044ef80, ScalarDeletingDestructor_44ef80, decltype(&ScalarDeletingDestructor_44ef80),
          Original_ScalarDeletingDestructor_44ef80, ScalarDeletingDestructor_44ef80);
S3RE_HOOK(0x0044f300, ScalarDeletingDestructor_44f300, decltype(&ScalarDeletingDestructor_44f300),
          Original_ScalarDeletingDestructor_44f300, ScalarDeletingDestructor_44f300);
S3RE_HOOK(0x0044f6b0, ScalarDeletingDestructor_44f6b0, decltype(&ScalarDeletingDestructor_44f6b0),
          Original_ScalarDeletingDestructor_44f6b0, ScalarDeletingDestructor_44f6b0);
S3RE_HOOK(0x0044f740, ScalarDeletingDestructor_44f740, decltype(&ScalarDeletingDestructor_44f740),
          Original_ScalarDeletingDestructor_44f740, ScalarDeletingDestructor_44f740);
S3RE_HOOK(0x0044f970, ScalarDeletingDestructor_44f970, decltype(&ScalarDeletingDestructor_44f970),
          Original_ScalarDeletingDestructor_44f970, ScalarDeletingDestructor_44f970);
S3RE_HOOK(0x00421fa0, CompleteDestructor_421fa0, decltype(&CompleteDestructor_421fa0), Original_CompleteDestructor_421fa0,
          CompleteDestructor_421fa0);
S3RE_HOOK(0x004816d0, CompleteDestructor_4816d0, decltype(&CompleteDestructor_4816d0), Original_CompleteDestructor_4816d0,
          CompleteDestructor_4816d0);
S3RE_HOOK(0x0041e270, CompleteDestructor_41e270, decltype(&CompleteDestructor_41e270), Original_CompleteDestructor_41e270,
          CompleteDestructor_41e270);
S3RE_HOOK(0x0041eff0, CompleteDestructor_41eff0, decltype(&CompleteDestructor_41eff0), Original_CompleteDestructor_41eff0,
          CompleteDestructor_41eff0);
S3RE_HOOK(0x00421f30, CompleteDestructor_421f30, decltype(&CompleteDestructor_421f30), Original_CompleteDestructor_421f30,
          CompleteDestructor_421f30);
S3RE_HOOK(0x00423850, CompleteDestructor_423850, decltype(&CompleteDestructor_423850), Original_CompleteDestructor_423850,
          CompleteDestructor_423850);
S3RE_HOOK(0x00439520, CompleteDestructor_439520, decltype(&CompleteDestructor_439520), Original_CompleteDestructor_439520,
          CompleteDestructor_439520);
S3RE_HOOK(0x004416e0, CompleteDestructor_4416e0, decltype(&CompleteDestructor_4416e0), Original_CompleteDestructor_4416e0,
          CompleteDestructor_4416e0);
S3RE_HOOK(0x00441700, CompleteDestructor_441700, decltype(&CompleteDestructor_441700), Original_CompleteDestructor_441700,
          CompleteDestructor_441700);
S3RE_HOOK(0x00441720, CompleteDestructor_441720, decltype(&CompleteDestructor_441720), Original_CompleteDestructor_441720,
          CompleteDestructor_441720);
S3RE_HOOK(0x00476ef0, CompleteDestructor_476ef0, decltype(&CompleteDestructor_476ef0), Original_CompleteDestructor_476ef0,
          CompleteDestructor_476ef0);
S3RE_HOOK(0x00486930, CompleteDestructor_486930, decltype(&CompleteDestructor_486930), Original_CompleteDestructor_486930,
          CompleteDestructor_486930);

S3RE_HOOK(0x0041c560, ScalarDeletingDestructor_41c560, decltype(&ScalarDeletingDestructor_41c560),
          Original_ScalarDeletingDestructor_41c560, ScalarDeletingDestructor_41c560);
S3RE_HOOK(0x0041de80, ScalarDeletingDestructor_41de80, decltype(&ScalarDeletingDestructor_41de80),
          Original_ScalarDeletingDestructor_41de80, ScalarDeletingDestructor_41de80);
S3RE_HOOK(0x00428230, ScalarDeletingDestructor_428230, decltype(&ScalarDeletingDestructor_428230),
          Original_ScalarDeletingDestructor_428230, ScalarDeletingDestructor_428230);
S3RE_HOOK(0x00428250, ScalarDeletingDestructor_428250, decltype(&ScalarDeletingDestructor_428250),
          Original_ScalarDeletingDestructor_428250, ScalarDeletingDestructor_428250);
S3RE_HOOK(0x00428270, ScalarDeletingDestructor_428270, decltype(&ScalarDeletingDestructor_428270),
          Original_ScalarDeletingDestructor_428270, ScalarDeletingDestructor_428270);
S3RE_HOOK(0x00428320, ScalarDeletingDestructor_428320, decltype(&ScalarDeletingDestructor_428320),
          Original_ScalarDeletingDestructor_428320, ScalarDeletingDestructor_428320);
S3RE_HOOK(0x00428340, ScalarDeletingDestructor_428340, decltype(&ScalarDeletingDestructor_428340),
          Original_ScalarDeletingDestructor_428340, ScalarDeletingDestructor_428340);
S3RE_HOOK(0x00428360, ScalarDeletingDestructor_428360, decltype(&ScalarDeletingDestructor_428360),
          Original_ScalarDeletingDestructor_428360, ScalarDeletingDestructor_428360);
S3RE_HOOK(0x00428380, ScalarDeletingDestructor_428380, decltype(&ScalarDeletingDestructor_428380),
          Original_ScalarDeletingDestructor_428380, ScalarDeletingDestructor_428380);
S3RE_HOOK(0x00429730, ScalarDeletingDestructor_429730, decltype(&ScalarDeletingDestructor_429730),
          Original_ScalarDeletingDestructor_429730, ScalarDeletingDestructor_429730);
S3RE_HOOK(0x00429c30, ScalarDeletingDestructor_429c30, decltype(&ScalarDeletingDestructor_429c30),
          Original_ScalarDeletingDestructor_429c30, ScalarDeletingDestructor_429c30);
S3RE_HOOK(0x0042a060, ScalarDeletingDestructor_42a060, decltype(&ScalarDeletingDestructor_42a060),
          Original_ScalarDeletingDestructor_42a060, ScalarDeletingDestructor_42a060);
S3RE_HOOK(0x0042a250, ScalarDeletingDestructor_42a250, decltype(&ScalarDeletingDestructor_42a250),
          Original_ScalarDeletingDestructor_42a250, ScalarDeletingDestructor_42a250);
S3RE_HOOK(0x0042a340, ScalarDeletingDestructor_42a340, decltype(&ScalarDeletingDestructor_42a340),
          Original_ScalarDeletingDestructor_42a340, ScalarDeletingDestructor_42a340);
S3RE_HOOK(0x0042a630, ScalarDeletingDestructor_42a630, decltype(&ScalarDeletingDestructor_42a630),
          Original_ScalarDeletingDestructor_42a630, ScalarDeletingDestructor_42a630);
S3RE_HOOK(0x0042a8c0, ScalarDeletingDestructor_42a8c0, decltype(&ScalarDeletingDestructor_42a8c0),
          Original_ScalarDeletingDestructor_42a8c0, ScalarDeletingDestructor_42a8c0);
S3RE_HOOK(0x0042a980, ScalarDeletingDestructor_42a980, decltype(&ScalarDeletingDestructor_42a980),
          Original_ScalarDeletingDestructor_42a980, ScalarDeletingDestructor_42a980);
S3RE_HOOK(0x0042aa60, ScalarDeletingDestructor_42aa60, decltype(&ScalarDeletingDestructor_42aa60),
          Original_ScalarDeletingDestructor_42aa60, ScalarDeletingDestructor_42aa60);
S3RE_HOOK(0x0042ab40, ScalarDeletingDestructor_42ab40, decltype(&ScalarDeletingDestructor_42ab40),
          Original_ScalarDeletingDestructor_42ab40, ScalarDeletingDestructor_42ab40);
S3RE_HOOK(0x0042ad20, ScalarDeletingDestructor_42ad20, decltype(&ScalarDeletingDestructor_42ad20),
          Original_ScalarDeletingDestructor_42ad20, ScalarDeletingDestructor_42ad20);
S3RE_HOOK(0x0042ae10, ScalarDeletingDestructor_42ae10, decltype(&ScalarDeletingDestructor_42ae10),
          Original_ScalarDeletingDestructor_42ae10, ScalarDeletingDestructor_42ae10);
S3RE_HOOK(0x0042b0c0, ScalarDeletingDestructor_42b0c0, decltype(&ScalarDeletingDestructor_42b0c0),
          Original_ScalarDeletingDestructor_42b0c0, ScalarDeletingDestructor_42b0c0);
S3RE_HOOK(0x0042b600, ScalarDeletingDestructor_42b600, decltype(&ScalarDeletingDestructor_42b600),
          Original_ScalarDeletingDestructor_42b600, ScalarDeletingDestructor_42b600);
S3RE_HOOK(0x0042b770, ScalarDeletingDestructor_42b770, decltype(&ScalarDeletingDestructor_42b770),
          Original_ScalarDeletingDestructor_42b770, ScalarDeletingDestructor_42b770);
S3RE_HOOK(0x0042c310, ScalarDeletingDestructor_42c310, decltype(&ScalarDeletingDestructor_42c310),
          Original_ScalarDeletingDestructor_42c310, ScalarDeletingDestructor_42c310);
S3RE_HOOK(0x0042c9b0, ScalarDeletingDestructor_42c9b0, decltype(&ScalarDeletingDestructor_42c9b0),
          Original_ScalarDeletingDestructor_42c9b0, ScalarDeletingDestructor_42c9b0);
S3RE_HOOK(0x00430440, ScalarDeletingDestructor_430440, decltype(&ScalarDeletingDestructor_430440),
          Original_ScalarDeletingDestructor_430440, ScalarDeletingDestructor_430440);
S3RE_HOOK(0x004308b0, ScalarDeletingDestructor_4308b0, decltype(&ScalarDeletingDestructor_4308b0),
          Original_ScalarDeletingDestructor_4308b0, ScalarDeletingDestructor_4308b0);
S3RE_HOOK(0x00457d30, ScalarDeletingDestructor_457d30, decltype(&ScalarDeletingDestructor_457d30),
          Original_ScalarDeletingDestructor_457d30, ScalarDeletingDestructor_457d30);
S3RE_HOOK(0x00457d50, ScalarDeletingDestructor_457d50, decltype(&ScalarDeletingDestructor_457d50),
          Original_ScalarDeletingDestructor_457d50, ScalarDeletingDestructor_457d50);
S3RE_HOOK(0x00457d70, ScalarDeletingDestructor_457d70, decltype(&ScalarDeletingDestructor_457d70),
          Original_ScalarDeletingDestructor_457d70, ScalarDeletingDestructor_457d70);
S3RE_HOOK(0x00457e80, ScalarDeletingDestructor_457e80, decltype(&ScalarDeletingDestructor_457e80),
          Original_ScalarDeletingDestructor_457e80, ScalarDeletingDestructor_457e80);
S3RE_HOOK(0x0045ad40, ScalarDeletingDestructor_45ad40, decltype(&ScalarDeletingDestructor_45ad40),
          Original_ScalarDeletingDestructor_45ad40, ScalarDeletingDestructor_45ad40);
S3RE_HOOK(0x0045d4e0, ScalarDeletingDestructor_45d4e0, decltype(&ScalarDeletingDestructor_45d4e0),
          Original_ScalarDeletingDestructor_45d4e0, ScalarDeletingDestructor_45d4e0);
S3RE_HOOK(0x0045d560, ScalarDeletingDestructor_45d560, decltype(&ScalarDeletingDestructor_45d560),
          Original_ScalarDeletingDestructor_45d560, ScalarDeletingDestructor_45d560);
S3RE_HOOK(0x00462b80, ScalarDeletingDestructor_462b80, decltype(&ScalarDeletingDestructor_462b80),
          Original_ScalarDeletingDestructor_462b80, ScalarDeletingDestructor_462b80);
S3RE_HOOK(0x00462ba0, ScalarDeletingDestructor_462ba0, decltype(&ScalarDeletingDestructor_462ba0),
          Original_ScalarDeletingDestructor_462ba0, ScalarDeletingDestructor_462ba0);
S3RE_HOOK(0x004639a0, ScalarDeletingDestructor_4639a0, decltype(&ScalarDeletingDestructor_4639a0),
          Original_ScalarDeletingDestructor_4639a0, ScalarDeletingDestructor_4639a0);
S3RE_HOOK(0x00469050, ScalarDeletingDestructor_469050, decltype(&ScalarDeletingDestructor_469050),
          Original_ScalarDeletingDestructor_469050, ScalarDeletingDestructor_469050);
S3RE_HOOK(0x00497e20, ScalarDeletingDestructor_497e20, decltype(&ScalarDeletingDestructor_497e20),
          Original_ScalarDeletingDestructor_497e20, ScalarDeletingDestructor_497e20);
S3RE_HOOK(0x00499370, ScalarDeletingDestructor_499370, decltype(&ScalarDeletingDestructor_499370),
          Original_ScalarDeletingDestructor_499370, ScalarDeletingDestructor_499370);
S3RE_HOOK(0x00499390, ScalarDeletingDestructor_499390, decltype(&ScalarDeletingDestructor_499390),
          Original_ScalarDeletingDestructor_499390, ScalarDeletingDestructor_499390);
S3RE_HOOK(0x0049a190, ScalarDeletingDestructor_49a190, decltype(&ScalarDeletingDestructor_49a190),
          Original_ScalarDeletingDestructor_49a190, ScalarDeletingDestructor_49a190);
S3RE_HOOK(0x0049a4b0, ScalarDeletingDestructor_49a4b0, decltype(&ScalarDeletingDestructor_49a4b0),
          Original_ScalarDeletingDestructor_49a4b0, ScalarDeletingDestructor_49a4b0);
S3RE_HOOK(0x0049a630, ScalarDeletingDestructor_49a630, decltype(&ScalarDeletingDestructor_49a630),
          Original_ScalarDeletingDestructor_49a630, ScalarDeletingDestructor_49a630);
S3RE_HOOK(0x0049a7a0, ScalarDeletingDestructor_49a7a0, decltype(&ScalarDeletingDestructor_49a7a0),
          Original_ScalarDeletingDestructor_49a7a0, ScalarDeletingDestructor_49a7a0);
S3RE_HOOK(0x0049ab60, ScalarDeletingDestructor_49ab60, decltype(&ScalarDeletingDestructor_49ab60),
          Original_ScalarDeletingDestructor_49ab60, ScalarDeletingDestructor_49ab60);
S3RE_HOOK(0x0049acd0, ScalarDeletingDestructor_49acd0, decltype(&ScalarDeletingDestructor_49acd0),
          Original_ScalarDeletingDestructor_49acd0, ScalarDeletingDestructor_49acd0);
S3RE_HOOK(0x0049b180, ScalarDeletingDestructor_49b180, decltype(&ScalarDeletingDestructor_49b180),
          Original_ScalarDeletingDestructor_49b180, ScalarDeletingDestructor_49b180);
S3RE_HOOK(0x0049b4a0, ScalarDeletingDestructor_49b4a0, decltype(&ScalarDeletingDestructor_49b4a0),
          Original_ScalarDeletingDestructor_49b4a0, ScalarDeletingDestructor_49b4a0);
S3RE_HOOK(0x0049b9d0, ScalarDeletingDestructor_49b9d0, decltype(&ScalarDeletingDestructor_49b9d0),
          Original_ScalarDeletingDestructor_49b9d0, ScalarDeletingDestructor_49b9d0);
S3RE_HOOK(0x0049bb40, ScalarDeletingDestructor_49bb40, decltype(&ScalarDeletingDestructor_49bb40),
          Original_ScalarDeletingDestructor_49bb40, ScalarDeletingDestructor_49bb40);
S3RE_HOOK(0x0049bcb0, ScalarDeletingDestructor_49bcb0, decltype(&ScalarDeletingDestructor_49bcb0),
          Original_ScalarDeletingDestructor_49bcb0, ScalarDeletingDestructor_49bcb0);
S3RE_HOOK(0x0049da90, ScalarDeletingDestructor_49da90, decltype(&ScalarDeletingDestructor_49da90),
          Original_ScalarDeletingDestructor_49da90, ScalarDeletingDestructor_49da90);
S3RE_HOOK(0x004a6c00, ScalarDeletingDestructor_4a6c00, decltype(&ScalarDeletingDestructor_4a6c00),
          Original_ScalarDeletingDestructor_4a6c00, ScalarDeletingDestructor_4a6c00);
S3RE_HOOK(0x004a6c20, ScalarDeletingDestructor_4a6c20, decltype(&ScalarDeletingDestructor_4a6c20),
          Original_ScalarDeletingDestructor_4a6c20, ScalarDeletingDestructor_4a6c20);
S3RE_HOOK(0x004a6ca0, ScalarDeletingDestructor_4a6ca0, decltype(&ScalarDeletingDestructor_4a6ca0),
          Original_ScalarDeletingDestructor_4a6ca0, ScalarDeletingDestructor_4a6ca0);
S3RE_HOOK(0x004a6cc0, ScalarDeletingDestructor_4a6cc0, decltype(&ScalarDeletingDestructor_4a6cc0),
          Original_ScalarDeletingDestructor_4a6cc0, ScalarDeletingDestructor_4a6cc0);
S3RE_HOOK(0x004a7840, ScalarDeletingDestructor_4a7840, decltype(&ScalarDeletingDestructor_4a7840),
          Original_ScalarDeletingDestructor_4a7840, ScalarDeletingDestructor_4a7840);
S3RE_HOOK(0x004a8e70, ScalarDeletingDestructor_4a8e70, decltype(&ScalarDeletingDestructor_4a8e70),
          Original_ScalarDeletingDestructor_4a8e70, ScalarDeletingDestructor_4a8e70);
S3RE_HOOK(0x004a8e90, ScalarDeletingDestructor_4a8e90, decltype(&ScalarDeletingDestructor_4a8e90),
          Original_ScalarDeletingDestructor_4a8e90, ScalarDeletingDestructor_4a8e90);
// wip/app-r4: the framework classes'
S3RE_HOOK(0x005b5d10, ScalarDeletingDestructor_5b5d10, decltype(&ScalarDeletingDestructor_5b5d10),
          Original_ScalarDeletingDestructor_5b5d10, ScalarDeletingDestructor_5b5d10);
S3RE_HOOK(0x005b6d50, ScalarDeletingDestructor_5b6d50, decltype(&ScalarDeletingDestructor_5b6d50),
          Original_ScalarDeletingDestructor_5b6d50, ScalarDeletingDestructor_5b6d50);
S3RE_HOOK(0x005b7c70, ScalarDeletingDestructor_5b7c70, decltype(&ScalarDeletingDestructor_5b7c70),
          Original_ScalarDeletingDestructor_5b7c70, ScalarDeletingDestructor_5b7c70);
S3RE_HOOK(0x005b7c90, ScalarDeletingDestructor_5b7c90, decltype(&ScalarDeletingDestructor_5b7c90),
          Original_ScalarDeletingDestructor_5b7c90, ScalarDeletingDestructor_5b7c90);
S3RE_HOOK(0x005b7cb0, ScalarDeletingDestructor_5b7cb0, decltype(&ScalarDeletingDestructor_5b7cb0),
          Original_ScalarDeletingDestructor_5b7cb0, ScalarDeletingDestructor_5b7cb0);
S3RE_HOOK(0x005b7cd0, ScalarDeletingDestructor_5b7cd0, decltype(&ScalarDeletingDestructor_5b7cd0),
          Original_ScalarDeletingDestructor_5b7cd0, ScalarDeletingDestructor_5b7cd0);
S3RE_HOOK(0x005b7cf0, ScalarDeletingDestructor_5b7cf0, decltype(&ScalarDeletingDestructor_5b7cf0),
          Original_ScalarDeletingDestructor_5b7cf0, ScalarDeletingDestructor_5b7cf0);
S3RE_HOOK(0x005b7d70, ScalarDeletingDestructor_5b7d70, decltype(&ScalarDeletingDestructor_5b7d70),
          Original_ScalarDeletingDestructor_5b7d70, ScalarDeletingDestructor_5b7d70);
S3RE_HOOK(0x005b7e30, ScalarDeletingDestructor_5b7e30, decltype(&ScalarDeletingDestructor_5b7e30),
          Original_ScalarDeletingDestructor_5b7e30, ScalarDeletingDestructor_5b7e30);
S3RE_HOOK(0x005b8440, ScalarDeletingDestructor_5b8440, decltype(&ScalarDeletingDestructor_5b8440),
          Original_ScalarDeletingDestructor_5b8440, ScalarDeletingDestructor_5b8440);
S3RE_HOOK(0x005b8540, ScalarDeletingDestructor_5b8540, decltype(&ScalarDeletingDestructor_5b8540),
          Original_ScalarDeletingDestructor_5b8540, ScalarDeletingDestructor_5b8540);
S3RE_HOOK(0x005b8fe0, ScalarDeletingDestructor_5b8fe0, decltype(&ScalarDeletingDestructor_5b8fe0),
          Original_ScalarDeletingDestructor_5b8fe0, ScalarDeletingDestructor_5b8fe0);
S3RE_HOOK(0x005b9e00, ScalarDeletingDestructor_5b9e00, decltype(&ScalarDeletingDestructor_5b9e00),
          Original_ScalarDeletingDestructor_5b9e00, ScalarDeletingDestructor_5b9e00);
S3RE_HOOK(0x005b9e20, ScalarDeletingDestructor_5b9e20, decltype(&ScalarDeletingDestructor_5b9e20),
          Original_ScalarDeletingDestructor_5b9e20, ScalarDeletingDestructor_5b9e20);
S3RE_HOOK(0x005ba1a0, ScalarDeletingDestructor_5ba1a0, decltype(&ScalarDeletingDestructor_5ba1a0),
          Original_ScalarDeletingDestructor_5ba1a0, ScalarDeletingDestructor_5ba1a0);
S3RE_HOOK(0x0060bc80, ScalarDeletingDestructor_60bc80, decltype(&ScalarDeletingDestructor_60bc80),
          Original_ScalarDeletingDestructor_60bc80, ScalarDeletingDestructor_60bc80);
S3RE_HOOK(0x0060be90, ScalarDeletingDestructor_60be90, decltype(&ScalarDeletingDestructor_60be90),
          Original_ScalarDeletingDestructor_60be90, ScalarDeletingDestructor_60be90);
S3RE_HOOK(0x0060f980, ScalarDeletingDestructor_60f980, decltype(&ScalarDeletingDestructor_60f980),
          Original_ScalarDeletingDestructor_60f980, ScalarDeletingDestructor_60f980);
S3RE_HOOK(0x0060fe70, ScalarDeletingDestructor_60fe70, decltype(&ScalarDeletingDestructor_60fe70),
          Original_ScalarDeletingDestructor_60fe70, ScalarDeletingDestructor_60fe70);
S3RE_HOOK(0x00612040, ScalarDeletingDestructor_612040, decltype(&ScalarDeletingDestructor_612040),
          Original_ScalarDeletingDestructor_612040, ScalarDeletingDestructor_612040);
S3RE_HOOK(0x006154e0, ScalarDeletingDestructor_6154e0, decltype(&ScalarDeletingDestructor_6154e0),
          Original_ScalarDeletingDestructor_6154e0, ScalarDeletingDestructor_6154e0);
S3RE_HOOK(0x00616110, ScalarDeletingDestructor_616110, decltype(&ScalarDeletingDestructor_616110),
          Original_ScalarDeletingDestructor_616110, ScalarDeletingDestructor_616110);
S3RE_HOOK(0x00616130, ScalarDeletingDestructor_616130, decltype(&ScalarDeletingDestructor_616130),
          Original_ScalarDeletingDestructor_616130, ScalarDeletingDestructor_616130);
S3RE_HOOK(0x00616300, ScalarDeletingDestructor_616300, decltype(&ScalarDeletingDestructor_616300),
          Original_ScalarDeletingDestructor_616300, ScalarDeletingDestructor_616300);
S3RE_HOOK(0x00616440, ScalarDeletingDestructor_616440, decltype(&ScalarDeletingDestructor_616440),
          Original_ScalarDeletingDestructor_616440, ScalarDeletingDestructor_616440);
S3RE_HOOK(0x006195e0, ScalarDeletingDestructor_6195e0, decltype(&ScalarDeletingDestructor_6195e0),
          Original_ScalarDeletingDestructor_6195e0, ScalarDeletingDestructor_6195e0);
S3RE_HOOK(0x0061ab10, ScalarDeletingDestructor_61ab10, decltype(&ScalarDeletingDestructor_61ab10),
          Original_ScalarDeletingDestructor_61ab10, ScalarDeletingDestructor_61ab10);
S3RE_HOOK(0x005b6070, ScalarDeletingDestructor_5b6070, decltype(&ScalarDeletingDestructor_5b6070),
          Original_ScalarDeletingDestructor_5b6070, ScalarDeletingDestructor_5b6070);
S3RE_HOOK(0x005b6570, ScalarDeletingDestructor_5b6570, decltype(&ScalarDeletingDestructor_5b6570),
          Original_ScalarDeletingDestructor_5b6570, ScalarDeletingDestructor_5b6570);
S3RE_HOOK(0x0060bf90, ScalarDeletingDestructor_60bf90, decltype(&ScalarDeletingDestructor_60bf90),
          Original_ScalarDeletingDestructor_60bf90, ScalarDeletingDestructor_60bf90);
S3RE_HOOK(0x0060ca00, ScalarDeletingDestructor_60ca00, decltype(&ScalarDeletingDestructor_60ca00),
          Original_ScalarDeletingDestructor_60ca00, ScalarDeletingDestructor_60ca00);
S3RE_HOOK(0x0060cf70, ScalarDeletingDestructor_60cf70, decltype(&ScalarDeletingDestructor_60cf70),
          Original_ScalarDeletingDestructor_60cf70, ScalarDeletingDestructor_60cf70);
S3RE_HOOK(0x0060dfc0, ScalarDeletingDestructor_60dfc0, decltype(&ScalarDeletingDestructor_60dfc0),
          Original_ScalarDeletingDestructor_60dfc0, ScalarDeletingDestructor_60dfc0);
S3RE_HOOK(0x0044cd30, ScalarDeletingDestructor_44cd30, decltype(&ScalarDeletingDestructor_44cd30),
          Original_ScalarDeletingDestructor_44cd30, ScalarDeletingDestructor_44cd30);
S3RE_HOOK(0x0044cd50, ScalarDeletingDestructor_44cd50, decltype(&ScalarDeletingDestructor_44cd50),
          Original_ScalarDeletingDestructor_44cd50, ScalarDeletingDestructor_44cd50);
S3RE_HOOK(0x0044cdb0, ScalarDeletingDestructor_44cdb0, decltype(&ScalarDeletingDestructor_44cdb0),
          Original_ScalarDeletingDestructor_44cdb0, ScalarDeletingDestructor_44cdb0);
S3RE_HOOK(0x0044cdd0, ScalarDeletingDestructor_44cdd0, decltype(&ScalarDeletingDestructor_44cdd0),
          Original_ScalarDeletingDestructor_44cdd0, ScalarDeletingDestructor_44cdd0);
S3RE_HOOK(0x00462c30, ScalarDeletingDestructor_462c30, decltype(&ScalarDeletingDestructor_462c30),
          Original_ScalarDeletingDestructor_462c30, ScalarDeletingDestructor_462c30);
S3RE_HOOK(0x00468310, ScalarDeletingDestructor_468310, decltype(&ScalarDeletingDestructor_468310),
          Original_ScalarDeletingDestructor_468310, ScalarDeletingDestructor_468310);
S3RE_HOOK(0x004724a0, ScalarDeletingDestructor_4724a0, decltype(&ScalarDeletingDestructor_4724a0),
          Original_ScalarDeletingDestructor_4724a0, ScalarDeletingDestructor_4724a0);
S3RE_HOOK(0x004724c0, ScalarDeletingDestructor_4724c0, decltype(&ScalarDeletingDestructor_4724c0),
          Original_ScalarDeletingDestructor_4724c0, ScalarDeletingDestructor_4724c0);
S3RE_HOOK(0x00472560, ScalarDeletingDestructor_472560, decltype(&ScalarDeletingDestructor_472560),
          Original_ScalarDeletingDestructor_472560, ScalarDeletingDestructor_472560);
S3RE_HOOK(0x004725e0, ScalarDeletingDestructor_4725e0, decltype(&ScalarDeletingDestructor_4725e0),
          Original_ScalarDeletingDestructor_4725e0, ScalarDeletingDestructor_4725e0);
S3RE_HOOK(0x005416f0, ScalarDeletingDestructor_5416f0, decltype(&ScalarDeletingDestructor_5416f0),
          Original_ScalarDeletingDestructor_5416f0, ScalarDeletingDestructor_5416f0);
S3RE_HOOK(0x005bdc50, ScalarDeletingDestructor_5bdc50, decltype(&ScalarDeletingDestructor_5bdc50),
          Original_ScalarDeletingDestructor_5bdc50, ScalarDeletingDestructor_5bdc50);
S3RE_HOOK(0x005ddcd0, ScalarDeletingDestructor_5ddcd0, decltype(&ScalarDeletingDestructor_5ddcd0),
          Original_ScalarDeletingDestructor_5ddcd0, ScalarDeletingDestructor_5ddcd0);
S3RE_HOOK(0x005ddcf0, ScalarDeletingDestructor_5ddcf0, decltype(&ScalarDeletingDestructor_5ddcf0),
          Original_ScalarDeletingDestructor_5ddcf0, ScalarDeletingDestructor_5ddcf0);
S3RE_HOOK(0x005ddd10, ScalarDeletingDestructor_5ddd10, decltype(&ScalarDeletingDestructor_5ddd10),
          Original_ScalarDeletingDestructor_5ddd10, ScalarDeletingDestructor_5ddd10);
S3RE_HOOK(0x005ddd30, ScalarDeletingDestructor_5ddd30, decltype(&ScalarDeletingDestructor_5ddd30),
          Original_ScalarDeletingDestructor_5ddd30, ScalarDeletingDestructor_5ddd30);
S3RE_HOOK(0x005ddd50, ScalarDeletingDestructor_5ddd50, decltype(&ScalarDeletingDestructor_5ddd50),
          Original_ScalarDeletingDestructor_5ddd50, ScalarDeletingDestructor_5ddd50);
S3RE_HOOK(0x005ddde0, ScalarDeletingDestructor_5ddde0, decltype(&ScalarDeletingDestructor_5ddde0),
          Original_ScalarDeletingDestructor_5ddde0, ScalarDeletingDestructor_5ddde0);
S3RE_HOOK(0x005f3f20, ScalarDeletingDestructor_5f3f20, decltype(&ScalarDeletingDestructor_5f3f20),
          Original_ScalarDeletingDestructor_5f3f20, ScalarDeletingDestructor_5f3f20);
S3RE_HOOK(0x00609db0, ScalarDeletingDestructor_609db0, decltype(&ScalarDeletingDestructor_609db0),
          Original_ScalarDeletingDestructor_609db0, ScalarDeletingDestructor_609db0);
S3RE_HOOK(0x00609dd0, ScalarDeletingDestructor_609dd0, decltype(&ScalarDeletingDestructor_609dd0),
          Original_ScalarDeletingDestructor_609dd0, ScalarDeletingDestructor_609dd0);
S3RE_HOOK(0x00609df0, ScalarDeletingDestructor_609df0, decltype(&ScalarDeletingDestructor_609df0),
          Original_ScalarDeletingDestructor_609df0, ScalarDeletingDestructor_609df0);
S3RE_HOOK(0x00609e10, ScalarDeletingDestructor_609e10, decltype(&ScalarDeletingDestructor_609e10),
          Original_ScalarDeletingDestructor_609e10, ScalarDeletingDestructor_609e10);
S3RE_HOOK(0x00609e30, ScalarDeletingDestructor_609e30, decltype(&ScalarDeletingDestructor_609e30),
          Original_ScalarDeletingDestructor_609e30, ScalarDeletingDestructor_609e30);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: each destructor with its callees (the class destructors and
// ~CScreenElement) replaced by recording stubs, on objects from the game's
// heap with random bytes, flags 0..3. Compared: the stub calls (`this`
// relative to the object), EAX relative to the object (the virtual-base
// destructors: as returned by the stub), and the object's first bytes when
// it is not freed.
// ---------------------------------------------------------------------------

namespace {

constexpr std::uint32_t kObjectBytes = 0x6100;  // more than the largest virtual-base offset (0x60bc)

// A deleting destructor called with `self` and the result as addresses (the
// tests' objects are random bytes), whatever its class.
using AddressCall = std::function<std::uintptr_t(std::uintptr_t self, std::uint32_t flags)>;

template <typename Result, typename Self>
AddressCall ByAddress(Result(__fastcall* function)(Self, void*, std::uint32_t)) {
    return [function](std::uintptr_t self, std::uint32_t flags) -> std::uintptr_t {
        Result result;
        if constexpr (std::is_pointer_v<Self>) {
            result = function(reinterpret_cast<Self>(self), nullptr, flags);
        } else {
            result = function(self, nullptr, flags);
        }
        if constexpr (std::is_pointer_v<Result>) {
            return reinterpret_cast<std::uintptr_t>(result);
        } else {
            return result;
        }
    };
}

struct DeletingCase {
    AddressCall original;
    AddressCall ours;
    std::uintptr_t callee;  // 0: the inline kind
    std::uint32_t offset;   // `this` inside the object
};

template <typename Original, typename Ours>
DeletingCase Case(Original original, Ours ours, std::uintptr_t callee, std::uint32_t offset) {
    return {ByAddress(original), ByAddress(ours), callee, offset};
}

// A function-local table (built on the first call, when the test runs): at
// namespace scope it would copy the Original_ pointers at DLL start-up,
// before the hooks are installed, i.e. the hooked addresses (ours).
const std::vector<DeletingCase>& DeletingCases() {
    static const std::vector<DeletingCase> table = {
        Case(Original_ScalarDeletingDestructor_44cd30, &ScalarDeletingDestructor_44cd30, 0x0044c4e0, 0),
        Case(Original_ScalarDeletingDestructor_44cd50, &ScalarDeletingDestructor_44cd50, 0x0044c580, 0),
        Case(Original_ScalarDeletingDestructor_44cdb0, &ScalarDeletingDestructor_44cdb0, 0x0044cb20, 0),
        Case(Original_ScalarDeletingDestructor_44cdd0, &ScalarDeletingDestructor_44cdd0, 0x0044cbe0, 0),
        Case(Original_ScalarDeletingDestructor_462c30, &ScalarDeletingDestructor_462c30, 0x004629a0, 0),
        Case(Original_ScalarDeletingDestructor_468310, &ScalarDeletingDestructor_468310, 0x004627b0, 0),
        Case(Original_ScalarDeletingDestructor_4724a0, &ScalarDeletingDestructor_4724a0, 0x00472060, 0),
        Case(Original_ScalarDeletingDestructor_4724c0, &ScalarDeletingDestructor_4724c0, 0x00472120, 0),
        Case(Original_ScalarDeletingDestructor_472560, &ScalarDeletingDestructor_472560, 0x00472580, 0),
        Case(Original_ScalarDeletingDestructor_4725e0, &ScalarDeletingDestructor_4725e0, 0x00472600, 0),
        Case(Original_ScalarDeletingDestructor_5416f0, &ScalarDeletingDestructor_5416f0, 0x00541690, 0),
        Case(Original_ScalarDeletingDestructor_5bdc50, &ScalarDeletingDestructor_5bdc50, 0x005bdbd0, 0),
        Case(Original_ScalarDeletingDestructor_5ddcd0, &ScalarDeletingDestructor_5ddcd0, 0x005dd760, 0),
        Case(Original_ScalarDeletingDestructor_5ddcf0, &ScalarDeletingDestructor_5ddcf0, 0x005dd8a0, 0),
        Case(Original_ScalarDeletingDestructor_5ddd10, &ScalarDeletingDestructor_5ddd10, 0x005dd9c0, 0),
        Case(Original_ScalarDeletingDestructor_5ddd30, &ScalarDeletingDestructor_5ddd30, 0x005ddaf0, 0),
        Case(Original_ScalarDeletingDestructor_5ddd50, &ScalarDeletingDestructor_5ddd50, 0x005ddd70, 0),
        Case(Original_ScalarDeletingDestructor_5ddde0, &ScalarDeletingDestructor_5ddde0, 0x005ddba0, 0),
        Case(Original_ScalarDeletingDestructor_5f3f20, &ScalarDeletingDestructor_5f3f20, 0x005f3de0, 0),
        Case(Original_ScalarDeletingDestructor_609db0, &ScalarDeletingDestructor_609db0, 0x00609940, 0),
        Case(Original_ScalarDeletingDestructor_609dd0, &ScalarDeletingDestructor_609dd0, 0x00609aa0, 0),
        Case(Original_ScalarDeletingDestructor_609df0, &ScalarDeletingDestructor_609df0, 0x00609bb0, 0),
        Case(Original_ScalarDeletingDestructor_609e10, &ScalarDeletingDestructor_609e10, 0x00609c40, 0),
        Case(Original_ScalarDeletingDestructor_609e30, &ScalarDeletingDestructor_609e30, 0x00609d10, 0),
        Case(Original_ScalarDeletingDestructor_44e300, &ScalarDeletingDestructor_44e300, 0x00401b60, 0),
        Case(Original_ScalarDeletingDestructor_44e320, &ScalarDeletingDestructor_44e320, 0x00441740, 0),
        Case(Original_ScalarDeletingDestructor_4639c0, &ScalarDeletingDestructor_4639c0, 0x0045f060, 0),
        Case(Original_ScalarDeletingDestructor_46db20, &ScalarDeletingDestructor_46db20, 0x0049d980, 0),
        Case(Original_ScalarDeletingDestructor_41d990, &ScalarDeletingDestructor_41d990, 0x0041d9b0, 0),
        Case(Original_ScalarDeletingDestructor_4993d0, &ScalarDeletingDestructor_4993d0, 0x00499620, 0),
        Case(Original_ScalarDeletingDestructor_49cb50, &ScalarDeletingDestructor_49cb50, 0x00434680, 0),
        Case(Original_ScalarDeletingDestructor_4a5b20, &ScalarDeletingDestructor_4a5b20, 0x004a5b50, 0),
        Case(Original_ScalarDeletingDestructor_42a710, &ScalarDeletingDestructor_42a710, 0x0042a750, 0x98),
        Case(Original_ScalarDeletingDestructor_42af60, &ScalarDeletingDestructor_42af60, 0x00421fc0, 0x444),
        Case(Original_ScalarDeletingDestructor_42b340, &ScalarDeletingDestructor_42b340, 0x0042b380, 0x66c),
        Case(Original_ScalarDeletingDestructor_49b610, &ScalarDeletingDestructor_49b610, 0x0049b650, 0x914),
        Case(Original_ScalarDeletingDestructor_40a1b0, &ScalarDeletingDestructor_40a1b0, 0x00409d50, 0),
        Case(Original_ScalarDeletingDestructor_414390, &ScalarDeletingDestructor_414390, 0x004143b0, 0),
        Case(Original_ScalarDeletingDestructor_4281f0, &ScalarDeletingDestructor_4281f0, 0x00427de0, 0),
        Case(Original_ScalarDeletingDestructor_428210, &ScalarDeletingDestructor_428210, 0x00427e40, 0),
        Case(Original_ScalarDeletingDestructor_4375d0, &ScalarDeletingDestructor_4375d0, 0x004141a0, 0),
        Case(Original_ScalarDeletingDestructor_437610, &ScalarDeletingDestructor_437610, 0x00437570, 0),
        Case(Original_ScalarDeletingDestructor_44cd70, &ScalarDeletingDestructor_44cd70, 0x0044c980, 0),
        Case(Original_ScalarDeletingDestructor_44cd90, &ScalarDeletingDestructor_44cd90, 0x0044caa0, 0),
        Case(Original_ScalarDeletingDestructor_44cdf0, &ScalarDeletingDestructor_44cdf0, 0x0044cca0, 0),
        Case(Original_ScalarDeletingDestructor_457d10, &ScalarDeletingDestructor_457d10, 0x00457a10, 0),
        Case(Original_ScalarDeletingDestructor_462b60, &ScalarDeletingDestructor_462b60, 0x00462870, 0),
        Case(Original_ScalarDeletingDestructor_462c50, &ScalarDeletingDestructor_462c50, 0x00462b00, 0),
        Case(Original_ScalarDeletingDestructor_4724e0, &ScalarDeletingDestructor_4724e0, 0x004721c0, 0),
        Case(Original_ScalarDeletingDestructor_472500, &ScalarDeletingDestructor_472500, 0x00472240, 0),
        Case(Original_ScalarDeletingDestructor_472520, &ScalarDeletingDestructor_472520, 0x004722e0, 0),
        Case(Original_ScalarDeletingDestructor_472540, &ScalarDeletingDestructor_472540, 0x00472360, 0),
        Case(Original_ScalarDeletingDestructor_4726c0, &ScalarDeletingDestructor_4726c0, 0x00472440, 0),
        Case(Original_ScalarDeletingDestructor_499350, &ScalarDeletingDestructor_499350, 0x004990c0, 0),
        Case(Original_ScalarDeletingDestructor_4993b0, &ScalarDeletingDestructor_4993b0, 0x004992f0, 0),
        Case(Original_ScalarDeletingDestructor_4375f0, &ScalarDeletingDestructor_4375f0, 0x00414240, 0),
        Case(Original_ScalarDeletingDestructor_414b90, &ScalarDeletingDestructor_414b90, 0x004a04d0, 0),
        Case(Original_ScalarDeletingDestructor_5c23b0, &ScalarDeletingDestructor_5c23b0, 0x005c23d0, 0),
        Case(Original_ScalarDeletingDestructor_5c2780, &ScalarDeletingDestructor_5c2780, 0x005c27a0, 0),
        Case(Original_ScalarDeletingDestructor_5c1810, &ScalarDeletingDestructor_5c1810, 0x005c1830, 0),
        Case(Original_ScalarDeletingDestructor_5b88c0, &ScalarDeletingDestructor_5b88c0, 0x005b88e0, 0),
        Case(Original_ScalarDeletingDestructor_5c34b0, &ScalarDeletingDestructor_5c34b0, 0x005c33e0, 0),
        Case(Original_ScalarDeletingDestructor_5c34d0, &ScalarDeletingDestructor_5c34d0, 0x005c3450, 0),
        Case(Original_ScalarDeletingDestructor_5ffb20, &ScalarDeletingDestructor_5ffb20, 0x005ffa60, 0),
        Case(Original_ScalarDeletingDestructor_5ffb40, &ScalarDeletingDestructor_5ffb40, 0x005ffb60, 0),
        Case(Original_ScalarDeletingDestructor_5ffbc0, &ScalarDeletingDestructor_5ffbc0, 0x005ffac0, 0),
        Case(Original_ScalarDeletingDestructor_5ffbe0, &ScalarDeletingDestructor_5ffbe0, 0x005ffc00, 0),
        Case(Original_ScalarDeletingDestructor_614130, &ScalarDeletingDestructor_614130, 0x00614150, 0),
        Case(Original_ScalarDeletingDestructor_5b93a0, &ScalarDeletingDestructor_5b93a0, 0x005b94c0, 0),
        Case(Original_ScalarDeletingDestructor_5be3c0, &ScalarDeletingDestructor_5be3c0, 0x005be3e0, 0),
        Case(Original_ScalarDeletingDestructor_5bfff0, &ScalarDeletingDestructor_5bfff0, 0x005c0010, 0),
        Case(Original_ScalarDeletingDestructor_60e590, &ScalarDeletingDestructor_60e590, 0x0060e490, 0),
        Case(Original_ScalarDeletingDestructor_60e5b0, &ScalarDeletingDestructor_60e5b0, 0x005b93c0, 0),
        Case(Original_ScalarDeletingDestructor_610810, &ScalarDeletingDestructor_610810, 0x00610830, 0),
        Case(Original_ScalarDeletingDestructor_612770, &ScalarDeletingDestructor_612770, 0x00612790, 0),
        Case(Original_ScalarDeletingDestructor_612c60, &ScalarDeletingDestructor_612c60, 0x00612d80, 0),
        Case(Original_ScalarDeletingDestructor_613320, &ScalarDeletingDestructor_613320, 0x00613340, 0),
        Case(Original_ScalarDeletingDestructor_613bb0, &ScalarDeletingDestructor_613bb0, 0x00613bd0, 0),
        Case(Original_ScalarDeletingDestructor_614ee0, &ScalarDeletingDestructor_614ee0, 0x00612c80, 0),
        Case(Original_ScalarDeletingDestructor_615150, &ScalarDeletingDestructor_615150, 0x00615170, 0),
        Case(Original_ScalarDeletingDestructor_6003e0, &ScalarDeletingDestructor_6003e0, 0x00600400, 0),
        Case(Original_ScalarDeletingDestructor_600750, &ScalarDeletingDestructor_600750, 0x00600770, 0),
        Case(Original_ScalarDeletingDestructor_600ac0, &ScalarDeletingDestructor_600ac0, 0x00600ae0, 0),
        Case(Original_ScalarDeletingDestructor_5c0720, &ScalarDeletingDestructor_5c0720, 0x005c0740, 0),
        Case(Original_ScalarDeletingDestructor_5c0b90, &ScalarDeletingDestructor_5c0b90, 0x005c0d20, 0),
        Case(Original_ScalarDeletingDestructor_5c4d10, &ScalarDeletingDestructor_5c4d10, 0x005c4d30, 0),
        Case(Original_ScalarDeletingDestructor_5d9ba0, &ScalarDeletingDestructor_5d9ba0, 0x005d9bc0, 0),
        Case(Original_ScalarDeletingDestructor_5d9ea0, &ScalarDeletingDestructor_5d9ea0, 0x005da200, 0),
        Case(Original_ScalarDeletingDestructor_5da880, &ScalarDeletingDestructor_5da880, 0x005dac50, 0),
        Case(Original_ScalarDeletingDestructor_5dc550, &ScalarDeletingDestructor_5dc550, 0x005dc6f0, 0),
        Case(Original_ScalarDeletingDestructor_5dca20, &ScalarDeletingDestructor_5dca20, 0x005dca40, 0),
        Case(Original_ScalarDeletingDestructor_5e04c0, &ScalarDeletingDestructor_5e04c0, 0x00411980, 0),
        Case(Original_ScalarDeletingDestructor_44ebe0, &ScalarDeletingDestructor_44ebe0, 0x005dc350, 0x0),
        Case(Original_ScalarDeletingDestructor_450bf0, &ScalarDeletingDestructor_450bf0, 0x00450c10, 0x0),
        Case(Original_ScalarDeletingDestructor_44ec10, &ScalarDeletingDestructor_44ec10, 0x0044ec50, 0x48c),
        Case(Original_ScalarDeletingDestructor_44ef80, &ScalarDeletingDestructor_44ef80, 0x0044efc0, 0x534),
        Case(Original_ScalarDeletingDestructor_44f300, &ScalarDeletingDestructor_44f300, 0x0044f340, 0x594),
        Case(Original_ScalarDeletingDestructor_44f6b0, &ScalarDeletingDestructor_44f6b0, 0x0043d090, 0x10c),
        Case(Original_ScalarDeletingDestructor_44f740, &ScalarDeletingDestructor_44f740, 0x0044f780, 0x224),
        Case(Original_ScalarDeletingDestructor_44f970, &ScalarDeletingDestructor_44f970, 0x00441850, 0x60bc),
        Case(Original_ScalarDeletingDestructor_405360, &ScalarDeletingDestructor_405360, 0, 0),
        Case(Original_ScalarDeletingDestructor_4281d0, &ScalarDeletingDestructor_4281d0, 0, 0),
        Case(Original_ScalarDeletingDestructor_41c560, &ScalarDeletingDestructor_41c560, 0x0041c580, 0x0),
        Case(Original_ScalarDeletingDestructor_41de80, &ScalarDeletingDestructor_41de80, 0x0041dea0, 0x0),
        Case(Original_ScalarDeletingDestructor_428230, &ScalarDeletingDestructor_428230, 0x00427ea0, 0x0),
        Case(Original_ScalarDeletingDestructor_428250, &ScalarDeletingDestructor_428250, 0x00427f10, 0x0),
        Case(Original_ScalarDeletingDestructor_428270, &ScalarDeletingDestructor_428270, 0x00428290, 0x0),
        Case(Original_ScalarDeletingDestructor_428320, &ScalarDeletingDestructor_428320, 0x00427fe0, 0x0),
        Case(Original_ScalarDeletingDestructor_428340, &ScalarDeletingDestructor_428340, 0x00428070, 0x0),
        Case(Original_ScalarDeletingDestructor_428360, &ScalarDeletingDestructor_428360, 0x00428120, 0x0),
        Case(Original_ScalarDeletingDestructor_428380, &ScalarDeletingDestructor_428380, 0x004283a0, 0x0),
        Case(Original_ScalarDeletingDestructor_429730, &ScalarDeletingDestructor_429730, 0x004275e0, 0x0),
        Case(Original_ScalarDeletingDestructor_429c30, &ScalarDeletingDestructor_429c30, 0x00429c70, 0x10c),
        Case(Original_ScalarDeletingDestructor_42a060, &ScalarDeletingDestructor_42a060, 0x0042a0a0, 0xc4),
        Case(Original_ScalarDeletingDestructor_42a250, &ScalarDeletingDestructor_42a250, 0x0042a280, 0x68),
        Case(Original_ScalarDeletingDestructor_42a340, &ScalarDeletingDestructor_42a340, 0x0042a380, 0x434),
        Case(Original_ScalarDeletingDestructor_42a630, &ScalarDeletingDestructor_42a630, 0x00416da0, 0x80),
        Case(Original_ScalarDeletingDestructor_42a8c0, &ScalarDeletingDestructor_42a8c0, 0x004180a0, 0x3c),
        Case(Original_ScalarDeletingDestructor_42a980, &ScalarDeletingDestructor_42a980, 0x0041a900, 0x50),
        Case(Original_ScalarDeletingDestructor_42aa60, &ScalarDeletingDestructor_42aa60, 0x0041b630, 0x60),
        Case(Original_ScalarDeletingDestructor_42ab40, &ScalarDeletingDestructor_42ab40, 0x0042ab70, 0x74),
        Case(Original_ScalarDeletingDestructor_42ad20, &ScalarDeletingDestructor_42ad20, 0x00421f50, 0x70),
        Case(Original_ScalarDeletingDestructor_42ae10, &ScalarDeletingDestructor_42ae10, 0x0041e210, 0xb8),
        Case(Original_ScalarDeletingDestructor_42b0c0, &ScalarDeletingDestructor_42b0c0, 0x0042b100, 0x224),
        Case(Original_ScalarDeletingDestructor_42b600, &ScalarDeletingDestructor_42b600, 0x00423870, 0x59c),
        Case(Original_ScalarDeletingDestructor_42b770, &ScalarDeletingDestructor_42b770, 0x0041f010, 0x2f4),
        Case(Original_ScalarDeletingDestructor_42c310, &ScalarDeletingDestructor_42c310, 0x0042c340, 0x4),
        Case(Original_ScalarDeletingDestructor_42c9b0, &ScalarDeletingDestructor_42c9b0, 0x0042ca00, 0x0),
        Case(Original_ScalarDeletingDestructor_430440, &ScalarDeletingDestructor_430440, 0x00430460, 0x0),
        Case(Original_ScalarDeletingDestructor_4308b0, &ScalarDeletingDestructor_4308b0, 0x004308e0, 0x4),
        Case(Original_ScalarDeletingDestructor_457d30, &ScalarDeletingDestructor_457d30, 0x00457a90, 0x0),
        Case(Original_ScalarDeletingDestructor_457d50, &ScalarDeletingDestructor_457d50, 0x00457bb0, 0x0),
        Case(Original_ScalarDeletingDestructor_457d70, &ScalarDeletingDestructor_457d70, 0x00457d90, 0x0),
        Case(Original_ScalarDeletingDestructor_457e80, &ScalarDeletingDestructor_457e80, 0x00457cb0, 0x0),
        Case(Original_ScalarDeletingDestructor_45ad40, &ScalarDeletingDestructor_45ad40, 0x0045ad60, 0x0),
        Case(Original_ScalarDeletingDestructor_45d4e0, &ScalarDeletingDestructor_45d4e0, 0x0045d500, 0x0),
        Case(Original_ScalarDeletingDestructor_45d560, &ScalarDeletingDestructor_45d560, 0x0045d580, 0x0),
        Case(Original_ScalarDeletingDestructor_462b80, &ScalarDeletingDestructor_462b80, 0x004628f0, 0x0),
        Case(Original_ScalarDeletingDestructor_462ba0, &ScalarDeletingDestructor_462ba0, 0x00462bc0, 0x0),
        Case(Original_ScalarDeletingDestructor_4639a0, &ScalarDeletingDestructor_4639a0, 0x00463020, 0x0),
        Case(Original_ScalarDeletingDestructor_469050, &ScalarDeletingDestructor_469050, 0x00469070, 0x0),
        Case(Original_ScalarDeletingDestructor_497e20, &ScalarDeletingDestructor_497e20, 0x00497e40, 0x0),
        Case(Original_ScalarDeletingDestructor_499370, &ScalarDeletingDestructor_499370, 0x00499150, 0x0),
        Case(Original_ScalarDeletingDestructor_499390, &ScalarDeletingDestructor_499390, 0x00499290, 0x0),
        Case(Original_ScalarDeletingDestructor_49a190, &ScalarDeletingDestructor_49a190, 0x0049a1d0, 0x158),
        Case(Original_ScalarDeletingDestructor_49a4b0, &ScalarDeletingDestructor_49a4b0, 0x00492620, 0x1a8),
        Case(Original_ScalarDeletingDestructor_49a630, &ScalarDeletingDestructor_49a630, 0x00492c50, 0xf4),
        Case(Original_ScalarDeletingDestructor_49a7a0, &ScalarDeletingDestructor_49a7a0, 0x0049a7e0, 0x96c),
        Case(Original_ScalarDeletingDestructor_49ab60, &ScalarDeletingDestructor_49ab60, 0x00486950, 0x32e4),
        Case(Original_ScalarDeletingDestructor_49acd0, &ScalarDeletingDestructor_49acd0, 0x0049ad10, 0xbe0),
        Case(Original_ScalarDeletingDestructor_49b180, &ScalarDeletingDestructor_49b180, 0x0049b1c0, 0xaa4),
        Case(Original_ScalarDeletingDestructor_49b4a0, &ScalarDeletingDestructor_49b4a0, 0x004797e0, 0xaec),
        Case(Original_ScalarDeletingDestructor_49b9d0, &ScalarDeletingDestructor_49b9d0, 0x004816f0, 0x269c),
        Case(Original_ScalarDeletingDestructor_49bb40, &ScalarDeletingDestructor_49bb40, 0x00492270, 0x73c),
        Case(Original_ScalarDeletingDestructor_49bcb0, &ScalarDeletingDestructor_49bcb0, 0x0049bcf0, 0xcfc),
        Case(Original_ScalarDeletingDestructor_49da90, &ScalarDeletingDestructor_49da90, 0x0049dab0, 0x0),
        Case(Original_ScalarDeletingDestructor_4a6c00, &ScalarDeletingDestructor_4a6c00, 0x004a6a40, 0x0),
        Case(Original_ScalarDeletingDestructor_4a6c20, &ScalarDeletingDestructor_4a6c20, 0x004a6c40, 0x0),
        Case(Original_ScalarDeletingDestructor_4a6ca0, &ScalarDeletingDestructor_4a6ca0, 0x004a6b40, 0x0),
        Case(Original_ScalarDeletingDestructor_4a6cc0, &ScalarDeletingDestructor_4a6cc0, 0x004a6ce0, 0x0),
        Case(Original_ScalarDeletingDestructor_4a7840, &ScalarDeletingDestructor_4a7840, 0x004a7860, 0x0),
        Case(Original_ScalarDeletingDestructor_4a8e70, &ScalarDeletingDestructor_4a8e70, 0x004a8e10, 0x0),
        Case(Original_ScalarDeletingDestructor_4a8e90, &ScalarDeletingDestructor_4a8e90, 0x004a8eb0, 0x0),
        // wip/app-r4: the framework classes'
        Case(Original_ScalarDeletingDestructor_5b5d10, &ScalarDeletingDestructor_5b5d10, 0x005b5d30, 0x0),
        Case(Original_ScalarDeletingDestructor_5b6d50, &ScalarDeletingDestructor_5b6d50, 0x005b6d70, 0x0),
        Case(Original_ScalarDeletingDestructor_5b7c70, &ScalarDeletingDestructor_5b7c70, 0x005b7950, 0x0),
        Case(Original_ScalarDeletingDestructor_5b7c90, &ScalarDeletingDestructor_5b7c90, 0x005b79c0, 0x0),
        Case(Original_ScalarDeletingDestructor_5b7cb0, &ScalarDeletingDestructor_5b7cb0, 0x005b7a30, 0x0),
        Case(Original_ScalarDeletingDestructor_5b7cd0, &ScalarDeletingDestructor_5b7cd0, 0x005b7ac0, 0x0),
        Case(Original_ScalarDeletingDestructor_5b7cf0, &ScalarDeletingDestructor_5b7cf0, 0x005b7c10, 0x0),
        Case(Original_ScalarDeletingDestructor_5b7d70, &ScalarDeletingDestructor_5b7d70, 0x005b7d90, 0x0),
        Case(Original_ScalarDeletingDestructor_5b7e30, &ScalarDeletingDestructor_5b7e30, 0x005b7e50, 0x0),
        Case(Original_ScalarDeletingDestructor_5b8440, &ScalarDeletingDestructor_5b8440, 0x005b8460, 0x0),
        Case(Original_ScalarDeletingDestructor_5b8540, &ScalarDeletingDestructor_5b8540, 0x005b7670, 0x0),
        Case(Original_ScalarDeletingDestructor_5b8fe0, &ScalarDeletingDestructor_5b8fe0, 0x006100c0, 0x0),
        Case(Original_ScalarDeletingDestructor_5b9e00, &ScalarDeletingDestructor_5b9e00, 0x005b9e40, 0x0),
        Case(Original_ScalarDeletingDestructor_5b9e20, &ScalarDeletingDestructor_5b9e20, 0x005befd0, 0x0),
        Case(Original_ScalarDeletingDestructor_5ba1a0, &ScalarDeletingDestructor_5ba1a0, 0x005ba1c0, 0x0),
        Case(Original_ScalarDeletingDestructor_60bc80, &ScalarDeletingDestructor_60bc80, 0x00423a10, 0x0),
        Case(Original_ScalarDeletingDestructor_60be90, &ScalarDeletingDestructor_60be90, 0x0060beb0, 0x0),
        Case(Original_ScalarDeletingDestructor_60f980, &ScalarDeletingDestructor_60f980, 0x0060f9a0, 0x0),
        Case(Original_ScalarDeletingDestructor_60fe70, &ScalarDeletingDestructor_60fe70, 0x0060fe90, 0x0),
        Case(Original_ScalarDeletingDestructor_612040, &ScalarDeletingDestructor_612040, 0x00612060, 0x0),
        Case(Original_ScalarDeletingDestructor_6154e0, &ScalarDeletingDestructor_6154e0, 0x00615500, 0x0),
        Case(Original_ScalarDeletingDestructor_616110, &ScalarDeletingDestructor_616110, 0x00616050, 0x0),
        Case(Original_ScalarDeletingDestructor_616130, &ScalarDeletingDestructor_616130, 0x00616150, 0x0),
        Case(Original_ScalarDeletingDestructor_616300, &ScalarDeletingDestructor_616300, 0x00616320, 0x0),
        Case(Original_ScalarDeletingDestructor_616440, &ScalarDeletingDestructor_616440, 0x00616490, 0x0),
        Case(Original_ScalarDeletingDestructor_6195e0, &ScalarDeletingDestructor_6195e0, 0x00619600, 0x0),
        Case(Original_ScalarDeletingDestructor_61ab10, &ScalarDeletingDestructor_61ab10, 0x0061aab0, 0x0),
        Case(Original_ScalarDeletingDestructor_5b6070, &ScalarDeletingDestructor_5b6070, 0x005b60a0, 0x4),
        Case(Original_ScalarDeletingDestructor_5b6570, &ScalarDeletingDestructor_5b6570, 0x005b65a0, 0x4),
        Case(Original_ScalarDeletingDestructor_60bf90, &ScalarDeletingDestructor_60bf90, 0x0060bfe0, 0x4),
        Case(Original_ScalarDeletingDestructor_60ca00, &ScalarDeletingDestructor_60ca00, 0x0060c790, 0x4),
        Case(Original_ScalarDeletingDestructor_60cf70, &ScalarDeletingDestructor_60cf70, 0x0060cfa0, 0x4),
        Case(Original_ScalarDeletingDestructor_60dfc0, &ScalarDeletingDestructor_60dfc0, 0x0060dff0, 0x4),
    };
    return table;
}

// A complete-object destructor called with `self` as an address.
using CompleteCall = std::function<std::uint32_t(std::uintptr_t self)>;

// (Most are void, but the EAX they leave is compared: ~CScreenElement's.)
template <typename Result, typename Self>
CompleteCall CompleteByAddress(Result(__fastcall* function)(Self*, void*)) {
    return [function](std::uintptr_t self) {
        return reinterpret_cast<std::uint32_t(__fastcall*)(std::uintptr_t, void*)>(function)(self, nullptr);
    };
}

struct CompleteCase {
    CompleteCall original;
    CompleteCall ours;
    std::uintptr_t callee;
    std::uint32_t offset;  // the member inside the object
};

// A function-local table (built on the first call, when the test runs): at
// namespace scope it would copy the Original_ pointers at DLL start-up,
// before the hooks are installed, i.e. the hooked addresses (ours).
const std::vector<CompleteCase>& CompleteCases() {
    static const std::vector<CompleteCase> table = {
        {CompleteByAddress(Original_CompleteDestructor_421fa0), CompleteByAddress(&CompleteDestructor_421fa0), 0x00421fc0, 0x444},
        {CompleteByAddress(Original_CompleteDestructor_4816d0), CompleteByAddress(&CompleteDestructor_4816d0), 0x0042b380, 0x66c},
        {CompleteByAddress(Original_CompleteDestructor_41e270), CompleteByAddress(&CompleteDestructor_41e270), 0x0041b630, 0x60},
        {CompleteByAddress(Original_CompleteDestructor_41eff0), CompleteByAddress(&CompleteDestructor_41eff0), 0x0041f010, 0x2f4},
        {CompleteByAddress(Original_CompleteDestructor_421f30), CompleteByAddress(&CompleteDestructor_421f30), 0x00421f50, 0x70},
        {CompleteByAddress(Original_CompleteDestructor_423850), CompleteByAddress(&CompleteDestructor_423850), 0x00416da0, 0x80},
        {CompleteByAddress(Original_CompleteDestructor_439520), CompleteByAddress(&CompleteDestructor_439520), 0x0042ab70, 0x74},
        {CompleteByAddress(Original_CompleteDestructor_4416e0), CompleteByAddress(&CompleteDestructor_4416e0), 0x0042a380, 0x434},
        {CompleteByAddress(Original_CompleteDestructor_441700), CompleteByAddress(&CompleteDestructor_441700), 0x00423870, 0x59c},
        {CompleteByAddress(Original_CompleteDestructor_441720), CompleteByAddress(&CompleteDestructor_441720), 0x0042a280, 0x68},
        {CompleteByAddress(Original_CompleteDestructor_476ef0), CompleteByAddress(&CompleteDestructor_476ef0), 0x0041a900, 0x50},
        {CompleteByAddress(Original_CompleteDestructor_486930), CompleteByAddress(&CompleteDestructor_486930), 0x0042b100, 0x224},
    };
    return table;
}

// Installs the stubs a case needs (its class destructor, ~CScreenElement).
// The stub of ~CScreenElement returns a value fixed by the call, so the
// complete-object destructors' EAX is comparable.
template <std::uintptr_t... Callees>
void InstallMatching(test::CalleeStubs& stubs, std::uintptr_t callee) {
    ((callee == Callees ? stubs.Install<0, Callees>() : void()), ...);
}

void InstallStubs(test::CalleeStubs& stubs, std::uintptr_t callee) {
    InstallMatching<0x00401b60, 0x00441740, 0x0045f060, 0x0049d980, 0x0041d9b0, 0x00499620,
                  0x00434680, 0x004a5b50, 0x0042a750, 0x00421fc0, 0x0042b380, 0x0049b650,
                  0x00409d50, 0x004143b0, 0x00427de0, 0x00427e40, 0x004141a0, 0x00437570,
                  0x0044c980, 0x0044caa0, 0x0044cca0, 0x00457a10, 0x00462870, 0x00462b00,
                  0x004721c0, 0x00472240, 0x004722e0, 0x00472360, 0x00472440, 0x004990c0,
                  0x004992f0, 0x004a04d0, 0x00414240, 0x005c23d0, 0x005c27a0, 0x005c1830, 0x005b88e0,
                  0x005c33e0, 0x005c3450, 0x005ffa60, 0x005ffb60, 0x005ffac0, 0x005ffc00, 0x00614150>(stubs, callee);
    InstallMatching<
                  0x00416da0, 0x004180a0, 0x0041a900, 0x0041b630, 0x0041c580, 0x0041dea0,
                  0x0041e210, 0x0041f010, 0x00421f50, 0x00423870, 0x004275e0, 0x00427ea0,
                  0x00427f10, 0x00427fe0, 0x00428070, 0x00428120, 0x00428290, 0x004283a0,
                  0x00429c70, 0x0042a0a0, 0x0042a280, 0x0042a380, 0x0042ab70, 0x0042b100,
                  0x0042c340, 0x0042ca00, 0x00430460, 0x004308e0, 0x00457a90, 0x00457bb0,
                  0x00457cb0, 0x00457d90, 0x0045ad60, 0x0045d500, 0x0045d580, 0x004628f0,
                  0x00462bc0, 0x00463020, 0x00469070, 0x004797e0, 0x004816f0, 0x00486950,
                  0x00492270, 0x00492620, 0x00492c50, 0x00497e40, 0x00499150, 0x00499290,
                  0x0049a1d0, 0x0049a7e0, 0x0049ad10, 0x0049b1c0, 0x0049bcf0, 0x0049dab0,
                  0x004a6a40, 0x004a6b40, 0x004a6c40, 0x004a6ce0, 0x004a7860, 0x004a8e10,
                  0x004a8eb0>(stubs, callee);
    // session 58 (wip/framework-errors): the other exception classes' destructors
    InstallMatching<0x005b94c0, 0x005be3e0, 0x005c0010, 0x0060e490, 0x005b93c0, 0x00610830, 0x00612790,
                    0x00612d80, 0x00613340, 0x00613bd0, 0x00612c80, 0x00615170, 0x00600400>(stubs, callee);
    // ddraw-r13: the lobby errors', CDirectPlay's and CPlayer's destructors
    InstallMatching<0x00600770, 0x00600ae0, 0x005c0740, 0x005c0d20>(stubs, callee);
    // lobbyclient-r14: the lobby client classes' destructors
    InstallMatching<0x005c4d30, 0x005d9bc0, 0x005da200, 0x005dac50, 0x005dc6f0, 0x005dca40, 0x00411980>(stubs, callee);
    // lobbydialogs-r15: the lobby screens' destructors
    InstallMatching<0x005dc350, 0x00450c10, 0x0044ec50, 0x0044efc0, 0x0044f340, 0x0043d090, 0x0044f780, 0x00441850>(stubs, callee);
    // wip/app-r4: the framework classes' destructors
    InstallMatching<0x005b5d30, 0x005b6d70, 0x005b7950, 0x005b79c0, 0x005b7a30, 0x005b7ac0, 0x005b7c10, 0x005b7d90, 0x005b7e50, 0x005b8460, 0x005b7670, 0x006100c0, 0x005b9e40, 0x005befd0, 0x005ba1c0, 0x00423a10, 0x0060beb0, 0x0060f9a0, 0x0060fe90, 0x00612060, 0x00615500, 0x00616050, 0x00616150, 0x00616320, 0x00616490, 0x00619600, 0x0061aab0, 0x005b60a0, 0x005b65a0, 0x0060bfe0, 0x0060c790, 0x0060cfa0, 0x0060dff0>(stubs, callee);
    // wip/watcom-r6: the Watcom containers' destructors
    InstallMatching<0x0044c4e0, 0x0044c580, 0x0044cb20, 0x0044cbe0, 0x004629a0, 0x004627b0, 0x00472060, 0x00472120, 0x00472580, 0x00472600, 0x00541690, 0x005bdbd0, 0x005dd760, 0x005dd8a0, 0x005dd9c0, 0x005ddaf0, 0x005ddd70, 0x005ddba0, 0x005f3de0, 0x00609940, 0x00609aa0, 0x00609bb0, 0x00609c40, 0x00609d10>(stubs, callee);
    stubs.Install<0, 0x004156b0>(  // ~CScreenElement
        [](game::CGameData*, std::uint32_t self, const std::uint32_t*) { return self * 7 + 1; });
}

struct Run {
    std::uintptr_t eax;  // relative to the object
    std::vector<test::StubCall> calls;
    std::uint8_t bytes[16];  // the object's first bytes (when not freed)
};

template <typename Call>
Run RunCase(std::uintptr_t callee, const std::uint8_t* initial, bool freed, Call call) {
    auto* object = static_cast<std::uint8_t*>(GameOperatorNew(kObjectBytes));
    std::memcpy(object, initial, kObjectBytes);
    Run run{};
    {
        test::CalleeStubs stubs;
        InstallStubs(stubs, callee);
        stubs.SetWorld(reinterpret_cast<game::CGameData*>(object));
        run.eax = call(reinterpret_cast<std::uintptr_t>(object)) - reinterpret_cast<std::uintptr_t>(object);
        run.calls = stubs.Take();
    }
    if (!freed) {
        std::memcpy(run.bytes, object, sizeof(run.bytes));
        GameOperatorDelete(object);
    }
    return run;
}

bool CompareDeleting(test::Context& ctx, const DeletingCase& c, int cases) {
    std::vector<std::uint8_t> initial(kObjectBytes);
    for (int i = 0; i < cases; ++i) {
        ctx.rng().Fill(initial.data(), initial.size());
        const std::uint32_t flags = ctx.rng().Below(4);
        const bool freed = (flags & 1) != 0;
        const Run a = RunCase(c.callee, initial.data(), freed, [&](std::uintptr_t object) {
            return c.original(object + c.offset, flags);
        });
        const Run b = RunCase(c.callee, initial.data(), freed, [&](std::uintptr_t object) {
            return c.ours(object + c.offset, flags);
        });
        if (!S3RE_EXPECT_EQ(a.eax, b.eax) || !S3RE_EXPECT(a.calls == b.calls) ||
            !S3RE_EXPECT_MEM_EQ(a.bytes, b.bytes, sizeof(a.bytes))) {
            ctx.Fail(__FILE__, __LINE__, "  callee 0x%x case %d: flags %u", c.callee, i, flags);
            return false;
        }
    }
    return true;
}

bool CompareComplete(test::Context& ctx, const CompleteCase& c, int cases) {
    std::vector<std::uint8_t> initial(kObjectBytes);
    for (int i = 0; i < cases; ++i) {
        ctx.rng().Fill(initial.data(), initial.size());
        const Run a = RunCase(c.callee, initial.data(), false,
                              [&](std::uintptr_t object) { return c.original(object); });
        const Run b = RunCase(c.callee, initial.data(), false,
                              [&](std::uintptr_t object) { return c.ours(object); });
        if (!S3RE_EXPECT_EQ(a.eax, b.eax) || !S3RE_EXPECT(a.calls == b.calls) ||
            !S3RE_EXPECT_MEM_EQ(a.bytes, b.bytes, sizeof(a.bytes))) {
            ctx.Fail(__FILE__, __LINE__, "  callee 0x%x case %d", c.callee, i);
            return false;
        }
    }
    return true;
}

// Wrong implementations.
std::uintptr_t __fastcall WrongVirtualBaseDeleting(std::uintptr_t self, void*, std::uint32_t flags) {
    ScalarDeletingDestructor_42b340(reinterpret_cast<game::ui::ElementThis<game::CDropdown>*>(self), nullptr, flags);
    return self;  // `this`, not the object
}
s3re::watcom::WCIterExcept* __fastcall WrongInline(s3re::watcom::WCIterExcept* self, void*, std::uint32_t flags) {
    return InlineDeletingDestructor(self, flags);  // 0x405360 stores WCExcept
}
game::framework::CWin32Handle* __fastcall WrongSubobject(game::framework::CWin32Handle* self, void*, std::uint32_t flags) {
    S3RE_CALL(0x0042c340, game::DirectX_CGameDrawThread_Destroy)(self, nullptr);
    if ((flags & 1) != 0) {
        GameOperatorDelete(self);  // frees `this`, not this - 4
    }
    return self;
}
void __fastcall WrongComplete(game::CDropdown* self, void*) {
    auto* const place = reinterpret_cast<std::uint8_t*>(self) + 0x444;  // the list box's offset
    S3RE_CALL(0x0042b380, game::CDropdown_Destroy)(reinterpret_cast<game::ui::ElementThis<game::CDropdown>*>(place), nullptr);
    S3RE_CALL(0x004156b0, game::CScreenElement_Destroy)(reinterpret_cast<game::ui::CScreenElement*>(place), nullptr);
}

}  // namespace

S3RE_TEST(DeletingDestructors_MatchOriginal) {
    for (const DeletingCase& c : DeletingCases()) {
        if (!CompareDeleting(ctx, c, 200)) {
            return;
        }
    }
    for (const CompleteCase& c : CompleteCases()) {
        if (!CompareComplete(ctx, c, 200)) {
            return;
        }
    }
}

S3RE_TEST(DeletingDestructors_ComparisonDetectsWrongImplementation) {
    const DeletingCase wrong[] = {
        Case(Original_ScalarDeletingDestructor_42b340, &WrongVirtualBaseDeleting, 0x0042b380, 0x66c),
        Case(Original_ScalarDeletingDestructor_405360, &WrongInline, 0, 0),
        Case(Original_ScalarDeletingDestructor_42c310, &WrongSubobject, 0x0042c340, 4),
    };
    for (const DeletingCase& c : wrong) {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareDeleting(probe, c, 50);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareComplete(probe, {CompleteByAddress(Original_CompleteDestructor_4816d0), CompleteByAddress(&WrongComplete), 0x0042b380, 0x66c}, 50);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

// ---------------------------------------------------------------------------
// The complete-object destructor of a local ofstream (0x00411520, console-r11,
// was App_sub_411520, then taken for ifstream's; the unwind action 0x630c2e of
// Dirk\ConsoleInit.cpp's code jumps to it): p = this + 8, the place of the
// ios; ofstream::~ofstream(p) (0x61cd79, MSVCIRT: it stores ofstream's
// vtable); ios::~ios(p) (0x61cb9e, the virtual base). EAX is what ~ios leaves
// (callers don't use it). The same shape as the virtual-base destructors
// above, with ios in place of CScreenElement.
// ---------------------------------------------------------------------------

void __fastcall OfstreamCompleteDestructor(old_ios::Ofstream* self, void*);
S3RE_HOOK(0x00411520, OfstreamCompleteDestructor, decltype(&OfstreamCompleteDestructor), Original_OfstreamCompleteDestructor,
          OfstreamCompleteDestructor);

// Purpose: destroys a local output file stream when an exception unwinds the
// console setup (the stream, then its ios virtual base).
void __fastcall OfstreamCompleteDestructor(old_ios::Ofstream* self, void*) {
    S3RE_CALL(0x0061cd79, old_ios::Host_Ofstream_Dtor)(old_ios::IosPlace(self), nullptr);
    S3RE_CALL(0x0061cb9e, old_ios::Host_Ios_Dtor)(old_ios::IosOfWhole(self), nullptr);
}

#if S3RE_WITH_TESTS
namespace {

using OfstreamDestructorFn = decltype(&OfstreamCompleteDestructor);

struct OfstreamRun {
    std::uintptr_t eax;
    std::vector<test::StubCall> calls;
    std::vector<std::uint8_t> bytes;
};

// Both runs use the same buffer (the stubs' results don't depend on it).
OfstreamRun RunOfstreamCase(const std::uint8_t* initial, OfstreamDestructorFn fn) {
    static std::uint8_t buffer[0x100];
    std::memcpy(buffer, initial, sizeof(buffer));
    std::uint8_t* const object = buffer;
    OfstreamRun run{};
    {
        test::CalleeStubs stubs;
        stubs.Install<0, 0x0061cd79>();
        stubs.Install<0, 0x0061cb9e>();
        stubs.SetWorld(reinterpret_cast<game::CGameData*>(object));
        // (void, but the EAX they leave is compared: ~ios's.)
        run.eax = reinterpret_cast<std::uint32_t(__fastcall*)(std::uint8_t*, void*)>(fn)(object, nullptr);
        run.calls = stubs.Take();
    }
    run.bytes.assign(object, object + sizeof(buffer));
    return run;
}

bool CompareOfstream(test::Context& ctx, OfstreamDestructorFn fn, int cases) {
    std::uint8_t initial[0x100];
    for (int i = 0; i < cases; ++i) {
        ctx.rng().Fill(initial, sizeof(initial));
        const OfstreamRun a = RunOfstreamCase(initial, Original_OfstreamCompleteDestructor);
        const OfstreamRun b = RunOfstreamCase(initial, fn);
        if (!S3RE_EXPECT_EQ(a.eax, b.eax) || !S3RE_EXPECT(a.calls == b.calls) || !S3RE_EXPECT(a.bytes == b.bytes)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            return false;
        }
    }
    return true;
}

// Wrong: the destructors in the other order.
void __fastcall WrongOfstreamDestructor(old_ios::Ofstream* self, void*) {
    S3RE_CALL(0x0061cb9e, old_ios::Host_Ios_Dtor)(old_ios::IosOfWhole(self), nullptr);
    S3RE_CALL(0x0061cd79, old_ios::Host_Ofstream_Dtor)(old_ios::IosPlace(self), nullptr);
}

}  // namespace

S3RE_TEST(OfstreamDestructor_MatchOriginal) {
    CompareOfstream(ctx, &OfstreamCompleteDestructor, 100);
}

S3RE_TEST(OfstreamDestructor_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(!CompareOfstream(probe, &WrongOfstreamDestructor, 20));
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
