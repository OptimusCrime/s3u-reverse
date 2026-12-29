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
#include "watcom/except.h"
#include "watcom/value_skip_list.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <type_traits>
#include <vector>

// Shared code called here under the names of our aliases (S3RE_FOLDED).
namespace s3re::watcom {
void WCIterExcept_Destroy(::s3re::watcom::WCIterExcept* self, void*);       // watcom/list_iterators.cpp
void WCSkipNonTempBase_Destroy(::s3re::watcom::WCExcept* self, void*);  // watcom/list_iterators.cpp
}  // namespace s3re::watcom

namespace s3re::msvc6 {

void AdjustorThunk_41b630();  // msvc6/thunks_adjustor.cpp
void AdjustorThunk_42a280();  // msvc6/thunks_adjustor.cpp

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

// The skip lists' base: its destructor (watcom/list_iterators.cpp, shared
// with every container's base WCExcept) only stores the vtable.
void WCSkipNonTempBase_Destroy(watcom::WCSkipNonTempBase* self, void*) { watcom::DestroyInPlace(self); }

}  // namespace

// Purpose: Destroys an object and frees it when asked (`delete p`, and
// slot 0 of the class's vtable); one per class.
s3re::msvc6::String* ScalarDeletingDestructor_44e300(s3re::msvc6::String* self, void*, std::uint32_t flags) {
    return DeletingDestructor(&String_Destroy, self, flags);
}
s3re::game::lobby::ImageDescription* ScalarDeletingDestructor_44e320(s3re::game::lobby::ImageDescription* self, void*, std::uint32_t flags) {
    return DeletingDestructor(&game::DestroyStringMember08_441740, self, flags);
}
s3re::game::framework::CRunningSession* ScalarDeletingDestructor_4639c0(s3re::game::framework::CRunningSession* self, void*, std::uint32_t flags) {
    return DeletingDestructor(&game::DestroyStringMember50_45f060, self, flags);
}
s3re::game::net::OwnedBlock* ScalarDeletingDestructor_46db20(s3re::game::net::OwnedBlock* self, void*, std::uint32_t flags) {
    return DeletingDestructor(&game::CExecuteType_Destroy, self, flags);
}

s3re::game::CTeam* ScalarDeletingDestructor_414b90(s3re::game::CTeam* self, void*, std::uint32_t flags) {
    return DeletingDestructor(&game::CTeam_Destroy, self, flags);
}
s3re::game::lobby::SocketAddress* ScalarDeletingDestructor_5e04c0(s3re::game::lobby::SocketAddress* self, void*, std::uint32_t flags) {
    return DeletingDestructor(&game::DestroyStringMember14_411980, self, flags);
}

s3re::game::ListColumn* ScalarDeletingDestructor_429730(s3re::game::ListColumn* self, void*, std::uint32_t flags) {
    return DeletingDestructor(&game::CColumn_Destroy, self, flags);  // CListView::CColumn
}

s3re::game::framework::DirectDrawDevice* ScalarDeletingDestructor_5b8540(s3re::game::framework::DirectDrawDevice* self, void*, std::uint32_t flags) {
    return DeletingDestructor(&game::DirectX_CDirectDrawDevice_Destroy, self, flags);  // DirectX::CDirectDrawDevice
}

S3RE_HOOK(0x0044e300, ScalarDeletingDestructor_44e300, decltype(&ScalarDeletingDestructor_44e300),
          Original_ScalarDeletingDestructor_44e300, ScalarDeletingDestructor_44e300);
S3RE_HOOK(0x0044e320, ScalarDeletingDestructor_44e320, decltype(&ScalarDeletingDestructor_44e320),
          Original_ScalarDeletingDestructor_44e320, ScalarDeletingDestructor_44e320);
S3RE_HOOK(0x004639c0, ScalarDeletingDestructor_4639c0, decltype(&ScalarDeletingDestructor_4639c0),
          Original_ScalarDeletingDestructor_4639c0, ScalarDeletingDestructor_4639c0);
S3RE_HOOK(0x0046db20, ScalarDeletingDestructor_46db20, decltype(&ScalarDeletingDestructor_46db20),
          Original_ScalarDeletingDestructor_46db20, ScalarDeletingDestructor_46db20);
S3RE_HOOK(0x00414b90, ScalarDeletingDestructor_414b90, decltype(&ScalarDeletingDestructor_414b90),
          Original_ScalarDeletingDestructor_414b90, ScalarDeletingDestructor_414b90);
S3RE_HOOK(0x005e04c0, ScalarDeletingDestructor_5e04c0, decltype(&ScalarDeletingDestructor_5e04c0),
          Original_ScalarDeletingDestructor_5e04c0, ScalarDeletingDestructor_5e04c0);

S3RE_HOOK(0x00429730, ScalarDeletingDestructor_429730, decltype(&ScalarDeletingDestructor_429730),
          Original_ScalarDeletingDestructor_429730, ScalarDeletingDestructor_429730);
// wip/app-r4: the framework classes'
S3RE_HOOK(0x005b8540, ScalarDeletingDestructor_5b8540, decltype(&ScalarDeletingDestructor_5b8540),
          Original_ScalarDeletingDestructor_5b8540, ScalarDeletingDestructor_5b8540);

// ---------------------------------------------------------------------------
// The complete-object destructor of a local ofstream (0x00411520, console-r11,
// was App_sub_411520, then taken for ifstream's; the unwind action 0x630c2e of
// Dirk\ConsoleInit.cpp's code jumps to it): p = this + 8, the place of the
// ios; ofstream::~ofstream(p) (0x61cd79, MSVCIRT: it stores ofstream's
// vtable); ios::~ios(p) (0x61cb9e, the virtual base). EAX is what ~ios leaves
// (callers don't use it). The same shape as the virtual-base destructors
// above, with ios in place of CScreenElement.
// ---------------------------------------------------------------------------

void OfstreamCompleteDestructor(old_ios::Ofstream* self, void*);
S3RE_HOOK(0x00411520, OfstreamCompleteDestructor, decltype(&OfstreamCompleteDestructor), Original_OfstreamCompleteDestructor,
          OfstreamCompleteDestructor);

// Purpose: destroys a local output file stream when an exception unwinds the
// console setup (the stream, then its ios virtual base).
void OfstreamCompleteDestructor(old_ios::Ofstream* self, void*) {
    old_ios::DestroyWholeStream(self, &old_ios::Host_Ofstream_Dtor,
                                &old_ios::Host_Ios_Dtor);
}

}  // namespace s3re::msvc6
