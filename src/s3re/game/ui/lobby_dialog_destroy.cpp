// Menus::priv::CLobbyDialog::~CLobbyDialog (0x00441850; Dirk\LobbyDialogs.cpp;
// r20-part1; was "ctor_or_dtor_441850"): the destructor of the lobby's main
// screen (the chat rooms, players and games of the online lobby). Like the
// other dialogs' destructors (lobby_dialog_destructors.cpp,
// menu_dialog_destructors_large.cpp) "this" is the address the virtual
// base's thunk passes (its only caller is the scalar deleting destructor
// 0x44f970); the object starts at this - 0x60bc and every member lies below
// "this" (offsets this - X). thiscall, no arguments; EAX = ~CControl's.
//
//   1. The vtables restored (the object's 0x656ff8, its CScreenGroup part's
//      0x656fec at +0x38, the CScreenElement virtual base's 0x656f68
//      through the vbptr at +4, and its vtordisp).
//   2. The lobby lists emptied: the four WCValVector<LobbyClient::CGroup>
//      at 0x330, 0x314, 0x2f8, 0x2dc (bare_resize(0) 0x44d4e0), the
//      players' at 0x2c0 (0x44d0d0) and the private chats' at 0x2a4
//      (0x44d9e0), each length (+0x14) set to 0 after its resize.
//   3. The six sub-dialogs at 0x5ff0, 0x5f50, 0x5eb0, 0x5e10, 0x5d70,
//      0x5cd0 (each with a vbptr at +4) hidden: CScreenGroup::ShowChild(0,
//      their element) on the dialog's group part (0x6084).
//   4. When the byte at 0x218 is set (probably "logged on to the lobby"):
//      under the shared menu data's lock (CMenuSharedData::GetLock 0x4672d0
//      on [this - 0x5ff4], Win32::CLock 0x60da00 / 0x60da20)
//      CMenuSharedData::DisconnectFromLobby (0x467890), then two empty
//      strings (each made from "" 0x7a7868 through string(text) 0x407a50,
//      string(that, 0, -1) 0x4078a0 and assign 0x401d60) passed to
//      GameConfig::SetLobbyLogin(0, &b, &a, 0) (0x412380 on g_config) and
//      freed (erase(0, npos), _Tidy(1)): the stored login is cleared.
//   5. The transfer object at 0x250 (a vbptr at +0), when set:
//      Menu_FtpCloseHandle (0x4653d0), slot 0 (5000, 1) of its virtual
//      base (probably "stop, waiting up to 5 s"), then deleted through
//      slot 0 (1) of object + 4 + the displacement (re-read), and 0 stored.
//   6. The members: the status message vector at 0x23c
//      (WCOrderedVectorBase<CStatusMessage> vtable, 0x44e240), the string
//      0x260 (~string), the string 0x284 (erase, _Tidy(1)), the lists of
//      step 2 (their vtables 0x6570e0 / 0x6570c8 / 0x6570b0, then their
//      bare destructors 0x44db90 / 0x44d290 / 0x44d690), then the controls
//      (kLobbyMembers), and the CGroupControl part at 0x6004 (inlined
//      ~CScreenGroup, ~CControl).
//
// Known difference (as elsewhere): no exception frames (but for ~CLock of
// step 4's lock, EH state 83); a throwing member destructor doesn't run the
// rest (the original's unwind would).

#include "game/call.h"
#include "game/net/menu_shared_layout.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_44e240(VectorBase* self, void*);
// watcom/element_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_44d290(VectorBase* self, void*);
std::uint32_t __fastcall ElementVectorDestructor_44d690(VectorBase* self, void*);
std::uint32_t __fastcall ElementVectorDestructor_44db90(VectorBase* self, void*);
// watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyGroupVector_BareResize(VectorBase* self, void*, std::uint32_t n);
std::uint32_t __fastcall LobbyPlayerVector_BareResize(VectorBase* self, void*, std::uint32_t n);
std::uint32_t __fastcall LobbyPrivateChatVector_BareResize(VectorBase* self, void*, std::uint32_t n);
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n,
                                     const std::uint8_t* allocator);
String* __fastcall String_FromText(String* self, void*, const char* s, const std::uint8_t* allocator);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config_lobby.cpp
void __fastcall GameConfig_SetLobbyLogin(GameConfig* self, void*, std::uint32_t flag, const msvc6::String* a,
                                         const msvc6::String* b, std::uint32_t c);
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// net/menu_shared_data.cpp
void __fastcall CMenuSharedData_DisconnectFromLobby(MenuSharedData* self, void*);
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);
// net/net_small.cpp
std::uint32_t __fastcall Menu_FtpCloseHandle(std::uintptr_t self, void*);
// ui/controls.cpp
std::uint32_t __fastcall CButton_Destroy(std::uintptr_t self, void*);
void __fastcall CControl_Destroy(std::uintptr_t self, void*);
// ui/screen_element.cpp
std::uint32_t __fastcall CScreenElement_Destroy(void* self, void*);
// ui/ui_group_members.cpp
std::uint32_t __fastcall CScreenGroup_Destroy(std::uintptr_t self, void*);
std::uint32_t __fastcall CScreenGroup_ShowChild(std::uintptr_t self, void*, std::uint32_t show, std::uint32_t child);

namespace {

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);

S3RE_CODE_CONSTANT std::uintptr_t kScreenGroupDestroy = S3RE_CODE(0x00416da0, CScreenGroup_Destroy);   // CScreenGroup::~CScreenGroup
constexpr std::uintptr_t kControlDestroy = 0x004180a0;       // CControl::~CControl
constexpr std::uintptr_t kButtonDestroy = 0x0041a900;        // CButton::~CButton
S3RE_CODE_CONSTANT std::uintptr_t kElementDestroy = S3RE_CODE(0x004156b0, CScreenElement_Destroy);       // CScreenElement::~CScreenElement
S3RE_CODE_CONSTANT std::uintptr_t kListViewDestroy = S3RE_CODE(0x00423870, CListView_Destroy);      // CListView::~CListView
S3RE_CODE_CONSTANT std::uintptr_t kListBoxDestroy = S3RE_CODE(0x00421fc0, CListBox_Destroy);       // CListBox::~CListBox
S3RE_CODE_CONSTANT std::uintptr_t kEditControlDestroy = S3RE_CODE(0x00421f50, CEditControl_Destroy);   // CEditControl::~CEditControl
S3RE_CODE_CONSTANT std::uintptr_t kTextButtonDestroy = S3RE_CODE(0x0042ab70, CTextButton_Destroy);    // CTextButton::~CTextButton
S3RE_CODE_CONSTANT std::uintptr_t kTextViewDestroy = S3RE_CODE(0x0042a380, CTextView_Destroy);      // CTextView::~CTextView
S3RE_CODE_CONSTANT std::uintptr_t kStaticSurfaceDestroy = S3RE_CODE(0x0041dea0, CStaticSurface_Destroy);  // CStaticSurface::~CStaticSurface
constexpr std::uintptr_t kStringTidy = 0x00402170;           // std::string::_Tidy
constexpr std::uintptr_t kStringErase = 0x00407b10;          // std::string::erase
constexpr std::uintptr_t kStringDestroy = 0x00401b60;        // std::string::~string
constexpr std::uintptr_t kStringFromText = 0x00407a50;       // std::string::string(const char*, al)
constexpr std::uintptr_t kStringFromSubstr = 0x004078a0;     // std::string::string(s, pos, n, al)
constexpr std::uintptr_t kStringAssignSubstr = 0x00401d60;   // std::string::assign(s, pos, n)
constexpr std::uintptr_t kGroupResize = 0x0044d4e0;          // WCValVector<CGroup>::bare_resize
constexpr std::uintptr_t kPlayerResize = 0x0044d0d0;         // WCValVector<CPlayer>::bare_resize
constexpr std::uintptr_t kChatResize = 0x0044d9e0;           // WCValVector<CPrivateChat>::bare_resize
constexpr std::uintptr_t kStatusVectorDestroy = 0x0044e240;  // WCBareVectorBase<CStatusMessage>::~
constexpr std::uintptr_t kChatVectorDestroy = 0x0044db90;    // WCBareVectorBase<CPrivateChat>::~
constexpr std::uintptr_t kPlayerVectorDestroy = 0x0044d290;  // WCBareVectorBase<CPlayer>::~
constexpr std::uintptr_t kGroupVectorDestroy = 0x0044d690;   // WCBareVectorBase<CGroup>::~
constexpr std::uintptr_t kShowChild = 0x00417090;            // CScreenGroup::ShowChild(show, child)
constexpr std::uintptr_t kGetLock = 0x004672d0;              // CMenuSharedData::GetLock
constexpr std::uintptr_t kDisconnectFromLobby = 0x00467890;  // CMenuSharedData::DisconnectFromLobby
constexpr std::uintptr_t kLockConstruct = 0x0060da00;        // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;          // Win32::CLock::~CLock
constexpr std::uintptr_t kSetLobbyLogin = 0x00412380;        // GameConfig::SetLobbyLogin
constexpr std::uintptr_t kFtpCloseHandle = 0x004653d0;       // Menu_FtpCloseHandle

constexpr std::uintptr_t kObjectOffset = 0x60bc;     // the object's start below "this"
constexpr std::uintptr_t kGroupPartOffset = 0x38;    // its CScreenGroup part
constexpr std::uintptr_t kGroupPart = 0x6084;        // = kObjectOffset - kGroupPartOffset
constexpr std::uintptr_t kGroupControl = 0x6004;     // the CGroupControl part's element
constexpr std::uintptr_t kGroupControlSize = 0xb8;   // CControl (0x3c) + CScreenGroup (0x80) before it
constexpr std::uintptr_t kSharedData = 0x5ff4;       // CMenuSharedData*
constexpr std::uintptr_t kLoggedOn = 0x218;          // a byte
constexpr std::uintptr_t kTransfer = 0x250;          // an object with a vbptr at +0
constexpr std::uint32_t kStopTimeout = 5000;
constexpr std::uintptr_t kSubDialogs[] = {0x5ff0, 0x5f50, 0x5eb0, 0x5e10, 0x5d70, 0x5cd0};

// The lists emptied in step 2 and destroyed in step 6.
constexpr std::uintptr_t kGroupLists[] = {0x330, 0x314, 0x2f8, 0x2dc};
constexpr std::uintptr_t kPlayerList = 0x2c0;
constexpr std::uintptr_t kChatList = 0x2a4;
constexpr std::uintptr_t kStatusMessages = 0x23c;
constexpr std::uintptr_t kString260 = 0x260;
constexpr std::uintptr_t kString284 = 0x284;
constexpr std::uint32_t kVectorLength = 0x14;

template <typename F>
std::uint32_t Call0(F function, std::uintptr_t self) {
    return reinterpret_cast<Member0>(function)(self, nullptr);
}
template <typename F>
std::uint32_t Call1(F function, std::uintptr_t self, std::uint32_t a) {
    return reinterpret_cast<Member1>(function)(self, nullptr, a);
}
template <typename F>
std::uint32_t Call2(F function, std::uintptr_t self, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<Member2>(function)(self, nullptr, a, b);
}

std::uint32_t& Dword(std::uintptr_t address) {  // raw-ok: members below a virtual base's "this", see the header
    return *reinterpret_cast<std::uint32_t*>(address);
}

std::int32_t Displacement(std::uintptr_t vbptr) {
    return reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(Dword(vbptr)))[1];
}

std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

void EraseString(std::uintptr_t address) {
    Call2(S3RE_CALL(kStringErase, msvc6::String_Erase), address, 0, msvc6::detail::Npos());
    Call1(S3RE_CALL(kStringTidy, msvc6::String_Tidy), address, 1);
}

// The member kinds (each followed by ~CScreenElement on the element unless
// said otherwise; the element at this - offset).
enum class Kind : std::uint8_t {
    StaticText,        // ~string on +0x28
    ErasedStaticText,  // the string at +0x28 erased
    TextButton,        // ~string on -0x18, ~CButton on -0x24
    ButtonBelow,       // ~CButton on -0x10
    ButtonBelow18,     // ~CButton on -0x18
    Control,           // the given destructor on the element
    Only,              // the given destructor only
};

struct Member {
    Kind kind;
    std::uintptr_t offset;
    std::uintptr_t destructor;
};

constexpr Member Static(std::uintptr_t offset) { return {Kind::StaticText, offset, 0}; }
constexpr Member ErasedStatic(std::uintptr_t offset) { return {Kind::ErasedStaticText, offset, 0}; }
constexpr Member TextButton(std::uintptr_t offset) { return {Kind::TextButton, offset, 0}; }
constexpr Member ButtonBelow(std::uintptr_t offset) { return {Kind::ButtonBelow, offset, 0}; }
constexpr Member ButtonBelow18(std::uintptr_t offset) { return {Kind::ButtonBelow18, offset, 0}; }
constexpr Member Control(std::uintptr_t offset, std::uintptr_t destructor) {
    return {Kind::Control, offset, destructor};
}
constexpr Member ElementOnly(std::uintptr_t offset) { return {Kind::Only, offset, kElementDestroy}; }
constexpr Member Only(std::uintptr_t offset, std::uintptr_t destructor) { return {Kind::Only, offset, destructor}; }
constexpr Member TB(std::uintptr_t offset) { return Control(offset, kTextButtonDestroy); }
constexpr Member ListView(std::uintptr_t offset) { return Control(offset, kListViewDestroy); }
constexpr Member TextView(std::uintptr_t offset) { return Control(offset, kTextViewDestroy); }
constexpr Member Edit(std::uintptr_t offset) { return Control(offset, kEditControlDestroy); }
constexpr Member Group(std::uintptr_t offset) { return Control(offset, kScreenGroupDestroy); }

// 0x441cd9..0x442446, in the original's order.
S3RE_CODE_CONSTANT Member kLobbyMembers[] = {
    Static(0x374), TB(0x394), TB(0x428), TB(0x4bc), TextView(0x550), Control(0x9a8, kListBoxDestroy),
    ElementOnly(0xe14),
    ButtonBelow(0xe34), ButtonBelow(0xeb4), ButtonBelow(0xf34), ButtonBelow(0xfb4), ButtonBelow(0x1034),
    ButtonBelow(0x10b4), ButtonBelow(0x1134), ButtonBelow(0x11b4), ButtonBelow(0x1234), ButtonBelow(0x12b4),
    ButtonBelow(0x1334),
    TB(0x13b4), ListView(0x1448), ElementOnly(0x1a08),
    ButtonBelow(0x1a28), ButtonBelow(0x1aa8), ButtonBelow(0x1b28), ButtonBelow(0x1ba8), ButtonBelow(0x1c28),
    ButtonBelow(0x1ca8),
    Edit(0x1d28), Edit(0x1db8), Edit(0x1e48),
    TextView(0x1ed8), TextView(0x2330), TextView(0x2788),
    TB(0x2be0), TB(0x2c74), TB(0x2d08),
    ElementOnly(0x2da0), ElementOnly(0x2dc4),
    ErasedStatic(0x2e08), ButtonBelow18(0x2e28), ButtonBelow(0x2eb0), ButtonBelow(0x2f30),
    ListView(0x2fb0), ButtonBelow(0x3570), Edit(0x35f0), TextView(0x3680),
    TB(0x3ad4), ListView(0x3b68), ElementOnly(0x4128),
    ErasedStatic(0x416c), ErasedStatic(0x41b0), Static(0x41f4),
    TB(0x4214), ListView(0x42a8), ListView(0x4868), ElementOnly(0x4e28),
    TextButton(0x4e48), TB(0x4edc), TB(0x4f70), TB(0x5004), TB(0x5098),
    ElementOnly(0x5130), ListView(0x5150), TextView(0x5710),
    Only(0x5b6c, kStaticSurfaceDestroy), ElementOnly(0x5b90),
    Group(0x5bb0), Group(0x5c50), Group(0x5cf0), Group(0x5d90), Group(0x5e30), Group(0x5ed0), Group(0x5f70),
};

void DestroyMember(std::uintptr_t self, const Member& m) {
    const std::uintptr_t element = self - m.offset;
    switch (m.kind) {
        case Kind::StaticText:
            Call0(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), element + 0x28);
            break;
        case Kind::ErasedStaticText:
            EraseString(element + 0x28);
            break;
        case Kind::TextButton:
            Call0(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), element - 0x18);
            Call0(S3RE_CALL(kButtonDestroy, CButton_Destroy), element - 0x24);
            break;
        case Kind::ButtonBelow:
            Call0(S3RE_CALL(kButtonDestroy, CButton_Destroy), element - 0x10);
            break;
        case Kind::ButtonBelow18:
            Call0(S3RE_CALL(kButtonDestroy, CButton_Destroy), element - 0x18);
            break;
        case Kind::Control:
            Call0(m.destructor, element);
            break;
        case Kind::Only:
            Call0(m.destructor, element);
            return;
    }
    Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), element);
}

// Step 1.
void RestoreVtables(std::uintptr_t self) {
    const std::uintptr_t object = self - kObjectOffset;
    Dword(object) = vtables::kCLobbyDialog;
    Dword(object + kGroupPartOffset) = vtables::kCLobbyDialog_group;
    Dword(object + 4 + Displacement(object + 4)) = vtables::kCLobbyDialog_element;
    const std::int32_t displacement = Displacement(object + 4);
    Dword(object + displacement) =
        static_cast<std::uint32_t>(displacement + 4 - static_cast<std::int32_t>(kObjectOffset));
}

// Step 4's empty strings (0x441a65..0x441b51): made from "" like the
// framework's string(text) constructor chain does.
void MakeEmptyString(msvc6::String* s, std::uint8_t* allocatorA, std::uint8_t* allocatorB) {
    Call1(S3RE_CALL(kStringTidy, msvc6::String_Tidy), Address(s), 0);
    msvc6::String fromText{};
    msvc6::String copy{};
    const std::uint32_t text = Call2(S3RE_CALL(kStringFromText, msvc6::String_FromText), Address(&fromText),
                                     static_cast<std::uint32_t>(texts::kEmpty.address()), Address(allocatorA));
    const std::uint32_t whole = reinterpret_cast<std::uint32_t>(S3RE_CALL(kStringFromSubstr, msvc6::String_FromSubstr)(
        reinterpret_cast<msvc6::String*>(Address(&copy)), nullptr, reinterpret_cast<const msvc6::String*>(text), 0,
        0xffffffffu, reinterpret_cast<const std::uint8_t*>(Address(allocatorB))));
    S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr)(reinterpret_cast<msvc6::String*>(Address(s)), nullptr,
                                                               reinterpret_cast<const msvc6::String*>(whole), 0,
                                                               msvc6::detail::Npos());
    Call1(S3RE_CALL(kStringTidy, msvc6::String_Tidy), Address(&copy), 1);
    Call1(S3RE_CALL(kStringTidy, msvc6::String_Tidy), Address(&fromText), 1);
}

// Step 4 (0x441a32..0x441bbb).
void ClearLobbyLogin(std::uintptr_t self) {
    std::uint32_t lock[2] = {};  // Win32::CLock
    Call1(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), Address(lock),
          Call0(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), Dword(self - kSharedData)));
    __try {
        Call0(S3RE_CALL(kDisconnectFromLobby, CMenuSharedData_DisconnectFromLobby), Dword(self - kSharedData));
        // The allocator bytes: two uninitialized bytes of the original's frame
        // (the strings are freed again); ours 0.
        std::uint8_t allocators[2] = {};
        msvc6::String a{};
        MakeEmptyString(&a, &allocators[0], &allocators[1]);
        msvc6::String b{};
        MakeEmptyString(&b, &allocators[1], &allocators[0]);
        S3RE_CALL(kSetLobbyLogin, GameConfig_SetLobbyLogin)(
            reinterpret_cast<game::GameConfig*>(static_cast<std::uintptr_t>(g_config.address())), nullptr, 0,
            reinterpret_cast<const msvc6::String*>(Address(&b)), reinterpret_cast<const msvc6::String*>(Address(&a)),
            0);
        EraseString(Address(&b));
        EraseString(Address(&a));
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 83
            Call0(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), Address(lock));
        }
    }
    Call0(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), Address(lock));
}

// Step 5 (0x441bc0..0x441c04).
void CloseTransfer(std::uintptr_t self) {
    using SlotFn1 = std::uint32_t(__fastcall*)(std::uintptr_t, void*, std::uint32_t);
    using SlotFn2 = std::uint32_t(__fastcall*)(std::uintptr_t, void*, std::uint32_t, std::uint32_t);
    if (Dword(self - kTransfer) == 0) {
        return;
    }
    Call0(S3RE_CALL(kFtpCloseHandle, Menu_FtpCloseHandle), Dword(self - kTransfer));
    {
        const std::uintptr_t transfer = Dword(self - kTransfer);
        const std::uintptr_t base = transfer + Displacement(transfer);
        (*reinterpret_cast<SlotFn2*>(static_cast<std::uintptr_t>(Dword(base))))(base, nullptr, kStopTimeout, 1);
    }
    if (const std::uintptr_t transfer = Dword(self - kTransfer); transfer != 0) {
        const std::uintptr_t base = transfer + 4 + Displacement(transfer);
        (*reinterpret_cast<SlotFn1*>(static_cast<std::uintptr_t>(Dword(base))))(base, nullptr, 1);
    }
    Dword(self - kTransfer) = 0;
}

}  // namespace

std::uint32_t __fastcall CLobbyDialog_Destroy(std::uintptr_t self, void* edx);
S3RE_HOOK(0x00441850, CLobbyDialog_Destroy, Member0, Original_CLobbyDialog_Destroy, CLobbyDialog_Destroy);

// Purpose: Destroys the lobby's main screen: empties the lobby lists, hides
// its sub-dialogs, logs off the lobby (clearing the stored login) when
// logged on, closes a running transfer, then destroys its controls.
std::uint32_t __fastcall CLobbyDialog_Destroy(std::uintptr_t self, void*) {
    RestoreVtables(self);
    for (const std::uintptr_t list : kGroupLists) {
        Call1(S3RE_CALL(kGroupResize, watcom::LobbyGroupVector_BareResize), self - list, 0);
        Dword(self - list + kVectorLength) = 0;
    }
    Call1(S3RE_CALL(kPlayerResize, watcom::LobbyPlayerVector_BareResize), self - kPlayerList, 0);
    Dword(self - kPlayerList + kVectorLength) = 0;
    Call1(S3RE_CALL(kChatResize, watcom::LobbyPrivateChatVector_BareResize), self - kChatList, 0);
    Dword(self - kChatList + kVectorLength) = 0;
    for (const std::uintptr_t offset : kSubDialogs) {
        const std::uintptr_t dialog = self - offset;
        const std::uintptr_t element = dialog + 4 + Displacement(dialog + 4);  // (dialog is never 0)
        Call2(S3RE_CALL(kShowChild, CScreenGroup_ShowChild), self - kGroupPart, 0, static_cast<std::uint32_t>(element));
    }
    if (*reinterpret_cast<const std::uint8_t*>(self - kLoggedOn) != 0) {
        ClearLobbyLogin(self);
    }
    CloseTransfer(self);

    // Step 6.
    Dword(self - kStatusMessages) = vtables::kWCOrderedVectorBase_CStatusMessage;
    Call0(S3RE_CALL(kStatusVectorDestroy, watcom::VectorDestructor_44e240), self - kStatusMessages);
    Call0(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), self - kString260);
    EraseString(self - kString284);
    Dword(self - kChatList) = vtables::kWCOrderedVectorBase_CPrivateChat;
    Call0(S3RE_CALL(kChatVectorDestroy, watcom::ElementVectorDestructor_44db90), self - kChatList);
    Dword(self - kPlayerList) = vtables::kWCSortedVectorBase_LobbyCPlayer;
    Call0(S3RE_CALL(kPlayerVectorDestroy, watcom::ElementVectorDestructor_44d290), self - kPlayerList);
    for (auto it = std::rbegin(kGroupLists); it != std::rend(kGroupLists); ++it) {
        Dword(self - *it) = vtables::kWCSortedVectorBase_CGroup;
        Call0(S3RE_CALL(kGroupVectorDestroy, watcom::ElementVectorDestructor_44d690), self - *it);
    }
    for (const Member& m : kLobbyMembers) {
        DestroyMember(self, m);
    }
    const std::uintptr_t part = self - kGroupControl;
    Call0(S3RE_CALL(kScreenGroupDestroy, CScreenGroup_Destroy), part - kGroupControlSize != 0 ? part : 0x80);
    return Call0(S3RE_CALL(kControlDestroy, CControl_Destroy), part - 0x7c);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Test (the member test kit's stubs, game/ui/member_test_kit.h, on a buffer
// of its own: the object reaches 0x60bc bytes below "this"): "this" at
// kThis in a random 0x8000-byte buffer, the vbptrs of the object and the
// six sub-dialogs pointing into it, the shared data pointer, the logged-on
// byte random, the transfer object set or 0 (vbptr at +0; its virtual base
// and the deleting element with vtables of recording stubs). Every callee
// is a recording stub. Compared: EAX, the calls, the whole buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;

constexpr std::size_t kBytes = 0x8000;
constexpr std::size_t kThis = 0x6200;
constexpr std::size_t kElementArea = 0x6300;  // the virtual base (object + 4 + displacement)
constexpr std::size_t kVbTables = 0x7000;     // 16 vbtables (8 bytes each)
constexpr std::size_t kSubElements = 0x7100;  // the sub-dialogs' elements (0x10 each)
constexpr std::size_t kTransferObject = 0x7200;
constexpr std::size_t kTransferTables = 0x7300;  // two vtables of one slot
constexpr std::size_t kShared = 0x7400;
constexpr std::uint32_t kStopId = 0xa5500000u;
constexpr std::uint32_t kDeleteId = 0xa5500004u;

void VbPtr(std::uint8_t* b, std::size_t at, std::int32_t displacement, std::size_t table) {
    kit::Link(b, at, kVbTables + 8 * table);
    kit::Put(b, kVbTables + 8 * table + 4, static_cast<std::uint32_t>(displacement));
}

void Setup(test::Rng& r, std::uint8_t* b) {
    // The object's vbptr: the element at kElementArea.
    const std::size_t object = kThis - kObjectOffset;
    VbPtr(b, object + 4, static_cast<std::int32_t>(kElementArea - object - 4), 0);
    for (std::size_t k = 0; k < std::size(kSubDialogs); ++k) {
        const std::size_t dialog = kThis - kSubDialogs[k];
        VbPtr(b, dialog + 4, static_cast<std::int32_t>(kSubElements + 0x10 * k - dialog - 4), 1 + k);
    }
    kit::Link(b, kThis - kSharedData, kShared);
    b[kThis - kLoggedOn] = r.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(1 + r.Below(255));
    if (r.Chance(1, 3)) {
        kit::Put(b, kThis - kTransfer, 0);
    } else {
        kit::Link(b, kThis - kTransfer, kTransferObject);
        const std::int32_t displacement = 0x20;
        VbPtr(b, kTransferObject, displacement, 8);
        kit::Link(b, kTransferObject + displacement, kTransferTables);
        kit::Link(b, kTransferObject + 4 + displacement, kTransferTables + 8);
        kit::Put(b, kTransferTables,
                 Address(kit::ThisStubFor<kStopId>(std::make_index_sequence<2>{})));
        kit::Put(b, kTransferTables + 8,
                 Address(kit::ThisStubFor<kDeleteId>(std::make_index_sequence<1>{})));
    }
}

using Fn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);

int Compare(test::Context& ctx, Fn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kScreenGroupDestroy, 0>()
        .This<kControlDestroy, 0>()
        .This<kButtonDestroy, 0>()
        .This<kElementDestroy, 0>()
        .This<kListViewDestroy, 0>()
        .This<kListBoxDestroy, 0>()
        .This<kEditControlDestroy, 0>()
        .This<kTextButtonDestroy, 0>()
        .This<kTextViewDestroy, 0>()
        .This<kStaticSurfaceDestroy, 0>()
        .This<kStringTidy, 1>()
        .This<kStringErase, 2>()
        .This<kStringDestroy, 0>()
        .ThisOut<kStringFromText, 2>()
        .ThisOut<kStringFromSubstr, 4>()
        .This<kStringAssignSubstr, 3>()
        .This<kGroupResize, 1>()
        .This<kPlayerResize, 1>()
        .This<kChatResize, 1>()
        .This<kStatusVectorDestroy, 0>()
        .This<kChatVectorDestroy, 0>()
        .This<kPlayerVectorDestroy, 0>()
        .This<kGroupVectorDestroy, 0>()
        .This<kShowChild, 2>()
        .This<kGetLock, 0>()
        .This<kDisconnectFromLobby, 0>()
        .This<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .ThisOut<kSetLobbyLogin, 4>()
        .This<kFtpCloseHandle, 0>();
    static std::uint8_t buffer[kBytes];
    static std::uint8_t afterOriginal[kBytes];
    for (int i = 0; i < cases; ++i) {
        const std::uint64_t seed = ctx.rng().Next64();
        auto prepare = [&] {
            test::Rng fill(seed);
            fill.Fill(buffer, kBytes);
            Setup(fill, buffer);
        };
        prepare();
        const kit::Run a = kit::RunOn(buffer, nullptr, [&](std::uintptr_t base) {
            return Original_CLobbyDialog_Destroy(base + kThis, nullptr);
        });
        std::memcpy(afterOriginal, buffer, kBytes);
        prepare();
        const kit::Run b = kit::RunOn(buffer, nullptr, [&](std::uintptr_t base) { return ours(base + kThis, nullptr); });
        if (!S3RE_EXPECT_EQ(a.eax, b.eax) || !S3RE_EXPECT_EQ(a.calls.size(), b.calls.size()) ||
            !S3RE_EXPECT(a.calls == b.calls) || !S3RE_EXPECT_MEM_EQ(afterOriginal, buffer, kBytes)) {
            ctx.Fail(__FILE__, __LINE__, "  ~CLobbyDialog case %d", i);
            break;
        }
    }
    return ctx.failures() - before;
}

// Wrong: the login cleared also when not logged on.
std::uint32_t __fastcall WrongDestroy(std::uintptr_t self, void* edx) {
    *reinterpret_cast<std::uint8_t*>(self - kLoggedOn) = 1;
    return CLobbyDialog_Destroy(self, edx);
}

// Wrong: one control's destructor on the wrong element.
std::uint32_t __fastcall WrongDestroy2(std::uintptr_t self, void*) {
    RestoreVtables(self);
    for (const std::uintptr_t list : kGroupLists) {
        Call1(kGroupResize, self - list, 0);
        Dword(self - list + kVectorLength) = 0;
    }
    Call1(kPlayerResize, self - kPlayerList, 0);
    Dword(self - kPlayerList + kVectorLength) = 0;
    Call1(kChatResize, self - kChatList, 0);
    Dword(self - kChatList + kVectorLength) = 0;
    for (const std::uintptr_t offset : kSubDialogs) {
        const std::uintptr_t dialog = self - offset;
        Call2(kShowChild, self - kGroupPart, 0, static_cast<std::uint32_t>(dialog + 4 + Displacement(dialog + 4)));
    }
    if (*reinterpret_cast<const std::uint8_t*>(self - kLoggedOn) != 0) {
        ClearLobbyLogin(self);
    }
    CloseTransfer(self);
    Dword(self - kStatusMessages) = vtables::kWCOrderedVectorBase_CStatusMessage;
    Call0(kStatusVectorDestroy, self - kStatusMessages);
    Call0(kStringDestroy, self - kString260);
    EraseString(self - kString284);
    Dword(self - kChatList) = vtables::kWCOrderedVectorBase_CPrivateChat;
    Call0(kChatVectorDestroy, self - kChatList);
    Dword(self - kPlayerList) = vtables::kWCSortedVectorBase_LobbyCPlayer;
    Call0(kPlayerVectorDestroy, self - kPlayerList);
    for (auto it = std::rbegin(kGroupLists); it != std::rend(kGroupLists); ++it) {
        Dword(self - *it) = vtables::kWCSortedVectorBase_CGroup;
        Call0(kGroupVectorDestroy, self - *it);
    }
    for (const Member& m : kLobbyMembers) {
        DestroyMember(self, m.kind == Kind::ButtonBelow18 ? ButtonBelow(m.offset) : m);
    }
    const std::uintptr_t part = self - kGroupControl;
    Call0(kScreenGroupDestroy, part);
    return Call0(kControlDestroy, part - 0x7c);
}

}  // namespace

S3RE_TEST(CLobbyDialogDestroy_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CLobbyDialog_Destroy, 300), 0);
}

S3RE_TEST(CLobbyDialogDestroy_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongDestroy, 50) > 0);
    test::Context probe2(ctx.name(), 2, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe2, &WrongDestroy2, 50) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
