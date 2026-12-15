// Menus::priv::CConnectionDialog::CConnectionDialog (0x0047bf20;
// Dirk\netdialogs.cpp, r20-part4). thiscall (graphicsData, arg2, sharedData,
// mostDerived) ret 0x10. EAX = this.
//
//   most derived: vbptrs +4 = 0x657f48, +0x3c = 0x657f40, the virtual base
//     CScreenElement() 0x415610 at +0x224 (flag bit 0, EH state 0);
//   CDialog({0, 0, 800, 600}, background 0x20009, 0) 0x427850; +0xc0 =
//     sharedData (CMenuSharedData), +0xc4 = arg2, +0xc8 = graphicsData
//     (state 1); CStaticImage +0xcc (ScaleBy4(0, 0, 200, 150), 0x2000a) (2);
//     CStaticText (text id) +0xf0 (ScaleBy4(78, 7, 129, 13), 0x900e4, 0x25)
//     (3); the child pointers +0x134..+0x14c and +0x16c cleared; six
//     functors {vtable, this, member, 0, 0}: CFunctor2 0x657f3c +0x170
//     OnProviderSelected 0x47db90, +0x188 OnGameSelected 0x47ecc0; CFunctor1
//     0x657f34 +0x1a0 OnIdle 0x47e270, +0x1b8 0x47df70, +0x1d0 0x47efd0,
//     +0x1e8 OnJoinGame 0x47f480; the running sessions' vector +0x200
//     (0x499690(10), +0x214 = 0, +0x218 = 5, vtable 0x657384) (4); the
//     vtables (+0 0x657f2c, +0x38 0x657f20, element 0x657e9c, vtordisp
//     displacement - 0x220); SetFontType(7) on +0xf0;
//   on the heap (operator new; a failed one leaves the pointer 0): CListBox
//     0x41ea20 (rect by value, a, 1) +0x144 (32, 30, 98, 55; 0), +0x148 (32,
//     79, 98, 110; 0), +0x14c (114, 79, 180, 110; 4); CTextButtons 0x41b470
//     (rect, &text, 0, 0x20001, 1) +0x134 0x90005 (32, 57, 57, 63), +0x138
//     0x90006 (170, 139, 195, 145), +0x13c 0x90007 (140, 139, 165, 145),
//     +0x140 0x90008 (110, 139, 135, 145); CEditControls 0x418820 (rect,
//     string by value, 1) +0x150 (114, 30, 180, 36; GameConfig::String14's
//     copy), +0x154 (114, 49, 180, 55; ""); CStaticTexts 0x41c3e0 (rect,
//     &text, 0x24) +0x158 0x90009, +0x15c 0x9000a, +0x160 0x9000b, +0x164
//     0x9000c, +0x168 0x9000d, +0x16c 0x90010; each text built as
//     string(string(TextAddress)) (allocator bytes: the low byte of the
//     original's argument slot esp+0x6c at the time), then (bit 1..10 of
//     the frame's flags) destroyed by an inlined erase(0, npos) and _Tidy
//     (the last one by erase 0x407b10 and an inlined release);
//   +0x140's +0x44 = 1; slot 6 (Show) with 1 on the elements of +0x154 and
//     +0x150, SetMaxLength(32) on +0x150, slot 6 on +0x144, +0x148, +0x14c;
//     the controls' functors (+0x144's / +0x148's +0xb4, +0x148's +8, the
//     buttons' +0x38); AddChild 0x416f10 of +0xcc, +0xf0, the elements of
//     +0x144, +0x134, +0x148, +0x14c, +0x138, +0x13c, +0x140, the static
//     texts +0x158..+0x164, +0x16c, the element of +0x150;
//   under the shared data's lock (CLock 0x60da00 on GetLock 0x4672d0;
//     state 82): its +0xc = 1 while +8 is 0; +0x154's text = shared +0xbc;
//     PulseEvent on the events [[shared]+8] and [[shared+4]+8], each failure
//     reported by ThrowWin32Error 0x610de0 ("PulseEvent (hHandle)",
//     "Win32\synchronize.ipp", 289, GetLastError, an empty string; flags
//     0x800 / 0x1000).
// Unwinding: funcinfo 0x677950 (89 states, below), conditional on the
// flags for the element (bit 0) and the texts.

#include "game/call.h"
#include "game/net/menu_shared_layout.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/bare_vectors.cpp
VectorBase* __fastcall BareVectorConstructor_499690(VectorBase* self, void*, std::uint32_t capacity);
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
void* __cdecl Crt_OperatorNew(std::uint32_t size);
// msvc6/string.cpp
String* __fastcall String_AssignChars(String* self, void*, const char* s, std::uint32_t n);
String* __fastcall String_Default(String* self, void*, const std::uint8_t* allocator);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromChars(String* self, void*, const char* s, std::uint32_t n);
String* __fastcall String_FromSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n,
                                     const std::uint8_t* allocator);
String* __fastcall String_FromSubstrDefault(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromText(String* self, void*, const char* s, const std::uint8_t* allocator);
void __fastcall String_Destroy(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_small.cpp
std::uint32_t __fastcall CGraphicsData_GuiImagePointer(gfx::CGraphicsData* self, void*, std::uint32_t out, std::uint32_t id);
std::uint32_t __stdcall Lobby_ScaleBy4_44c450(std::uint32_t* out, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                              std::uint32_t d);
// framework/game_config_fields.cpp
std::uint32_t __fastcall GameConfig_String14(const GameConfig* self, void*);
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// framework/win32_throwers.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);
// net/menu_shared_data.cpp
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);
// ui/controls.cpp
std::uintptr_t __fastcall CStaticText_ConstructTextId(std::uintptr_t self, void*, const RECT* rect,
                                                      std::uint32_t textId, std::uint32_t font);
std::uintptr_t __fastcall CTextButton_Construct(std::uintptr_t self, void*, const RECT* rect, const msvc6::String* text,
                                                std::uint32_t toggle, std::uint32_t file, std::uint32_t mostDerived);
// ui/screen_element.cpp
void* __fastcall CScreenElement_Construct(void* self, void*);
// ui/ui_control_constructors.cpp
std::uintptr_t __fastcall CDialog_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t background,
                                            std::uint32_t mostDerived);
// ui/ui_dropdown_text.cpp
std::uint32_t __fastcall CEditControl_SetText(std::uintptr_t self, void*, std::uint32_t text);
// ui/ui_edit_setters.cpp
void __fastcall CEditControl_SetMaxLength(std::uintptr_t self, void*, std::uint32_t n);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenGroup_AddChild(ui::CScreenGroup* self, void*, std::uint32_t child);
// ui/ui_static_text.cpp
std::uint32_t __fastcall CStaticText_SetFontType(ui::CStaticText* self, void*, std::uint32_t fontType);
void* __fastcall CStaticText_Construct(void* self, void*, const RECT* rect, const msvc6::String* text,
                                       std::uint32_t font);
// ui/ui_text_control_constructors.cpp
std::uintptr_t __fastcall CEditControl_Construct(std::uintptr_t self, void*, RECT rect, msvc6::String text,
                                                 std::uint32_t mostDerived);
std::uintptr_t __fastcall CListBox_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t flags,
                                             std::uint32_t mostDerived);

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kElementConstruct = 0x00415610;   // CScreenElement::CScreenElement()
S3RE_CODE_CONSTANT std::uintptr_t kElementDestroy = S3RE_CODE(0x004156b0, CScreenElement_Destroy);     // CScreenElement::~CScreenElement
constexpr std::uintptr_t kDialogConstruct = 0x00427850;    // CDialog::CDialog
S3RE_CODE_CONSTANT std::uintptr_t kDialogDestroy = S3RE_CODE(0x0042a0a0, CDialog_Destroy);      // CDialog::~CDialog
constexpr std::uintptr_t kGuiImage = 0x005fac70;           // CGraphicsData::GuiImagePointer
constexpr std::uintptr_t kTextAddress = 0x005faaa0;        // CGraphicsData::TextAddress
constexpr std::uintptr_t kScaleBy4 = 0x0044c450;           // Lobby_ScaleBy4
S3RE_CODE_CONSTANT std::uintptr_t kStaticImage = S3RE_CODE(0x0041d7a0, CStaticImage_Construct);        // CStaticImage::CStaticImage
S3RE_CODE_CONSTANT std::uintptr_t kStaticImageDestroy = S3RE_CODE(0x0041d9b0, JmpThunk_41d9b0);  // ~CStaticImage
constexpr std::uintptr_t kStaticTextId = 0x0041c680;       // CStaticText::CStaticText (text id)
constexpr std::uintptr_t kStaticText = 0x0041c3e0;         // CStaticText::CStaticText (string)
S3RE_CODE_CONSTANT std::uintptr_t kStaticTextDestroy = S3RE_CODE(0x0041c580, CStaticText_Destroy);  // CStaticText::~CStaticText
constexpr std::uintptr_t kSetFontType = 0x0041ca60;        // CStaticText::SetFontType
constexpr std::uintptr_t kSessionVector = 0x00499690;      // WCBareVectorBase<CRunningSession>(capacity)
S3RE_CODE_CONSTANT std::uintptr_t kSessionVectorDestroy = S3RE_CODE(0x004629a0, ElementVectorDestructor_4629a0);  // its destructor (EH)
constexpr std::uintptr_t kListBox = 0x0041ea20;            // CListBox::CListBox
constexpr std::uintptr_t kTextButton = 0x0041b470;         // CTextButton::CTextButton (string)
constexpr std::uintptr_t kEditControl = 0x00418820;        // CEditControl::CEditControl
constexpr std::uintptr_t kSetMaxLength = 0x00418e50;       // CEditControl::SetMaxLength
constexpr std::uintptr_t kEditSetText = 0x00418b40;        // CEditControl::SetText
constexpr std::uintptr_t kGroupAddChild = 0x00416f10;      // CScreenGroup::AddChild
constexpr std::uintptr_t kString14 = 0x00412120;           // GameConfig::String14
constexpr std::uintptr_t kStringSubstrDefault = 0x00408cc0;  // string(const string&, pos, n)
constexpr std::uintptr_t kStringFromCstr = 0x00401a10;     // string(const char*, n)
constexpr std::uintptr_t kStringDefault = 0x00407880;      // string(const allocator&)
constexpr std::uintptr_t kStringFromText = 0x00407a50;     // string(const char*, const allocator&)
constexpr std::uintptr_t kStringSubstr = 0x004078a0;       // string(const string&, pos, n, const allocator&)
constexpr std::uintptr_t kAssignCharsN = 0x004021c0;       // std::string::assign(const char*, n)
constexpr std::uintptr_t kStringErase = 0x00407b10;        // std::string::erase
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);      // std::string::~string
S3RE_CODE_CONSTANT std::uintptr_t kStringTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);     // std::string::_Tidy(true)
constexpr std::uintptr_t kGetLock = 0x004672d0;            // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;      // Win32::CLock::CLock
S3RE_CODE_CONSTANT std::uintptr_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);        // Win32::CLock::~CLock
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;    // Win32::ThrowWin32Error

// The functors' members.
S3RE_CODE_CONSTANT std::uint32_t kOnProviderSelected = S3RE_CODE(0x0047db90, CConnectionDialog_OnProviderSelected);
S3RE_CODE_CONSTANT std::uint32_t kOnGameSelected = S3RE_CODE(0x0047ecc0, CConnectionDialog_OnGameSelected);
S3RE_CODE_CONSTANT std::uint32_t kOnIdle = S3RE_CODE(0x0047e270, CConnectionDialog_OnIdle);
S3RE_CODE_CONSTANT std::uint32_t kOnMember47df70 = S3RE_CODE(0x0047df70, CConnectionDialog_OnSearchGames);
S3RE_CODE_CONSTANT std::uint32_t kOnMember47efd0 = S3RE_CODE(0x0047efd0, CConnectionDialog_OnNewGame);
S3RE_CODE_CONSTANT std::uint32_t kOnJoinGame = S3RE_CODE(0x0047f480, CConnectionDialog_OnJoinGame);

constexpr std::size_t kElementVbPtr = 0x04;
constexpr std::size_t kGroupPart = 0x38;
constexpr std::size_t kGroupVbPtr = 0x3c;
constexpr std::size_t kSharedData = 0xc0;
constexpr std::size_t kDialogEnd = 0xc4;  // ~CDialog's `this`
constexpr std::size_t kArg2 = 0xc4;
constexpr std::size_t kGraphicsData = 0xc8;
constexpr std::size_t kBackground = 0xcc;  // CStaticImage
constexpr std::size_t kCaption = 0xf0;     // CStaticText (text id)
constexpr std::size_t kButtonA = 0x134;    // CTextButton* 0x90005
constexpr std::size_t kButtonB = 0x138;    // 0x90006
constexpr std::size_t kButtonC = 0x13c;    // 0x90007
constexpr std::size_t kButtonD = 0x140;    // 0x90008
constexpr std::size_t kProviderList = 0x144;  // CListBox*
constexpr std::size_t kGameList = 0x148;
constexpr std::size_t kPlayerList = 0x14c;
constexpr std::size_t kEditName = 0x150;    // CEditControl*
constexpr std::size_t kEditAddress = 0x154;
constexpr std::size_t kStaticTexts[] = {0x158, 0x15c, 0x160, 0x164, 0x168, 0x16c};
constexpr std::size_t kFunctorProvider = 0x170;
constexpr std::size_t kFunctorGame = 0x188;
constexpr std::size_t kFunctorIdle = 0x1a0;
constexpr std::size_t kFunctorB = 0x1b8;
constexpr std::size_t kFunctorC = 0x1d0;
constexpr std::size_t kFunctorJoin = 0x1e8;
constexpr std::size_t kSessions = 0x200;
constexpr std::size_t kElement = 0x224;
constexpr std::int32_t kVtorDispBase = 0x220;
// Fields of the children and the shared data.
constexpr std::size_t kListSelectFunctor = 0xb4;
constexpr std::size_t kListIdleFunctor = 0x08;
constexpr std::size_t kButtonClick = 0x38;
constexpr std::size_t kButtonFlag44 = 0x44;
constexpr std::size_t kSharedEventA = 0x0;  // -> +8 the event handle
constexpr std::size_t kSharedEventB = 0x4;
constexpr std::size_t kEventHandle = 0x8;
constexpr std::size_t kSharedBusy = 0x8;
constexpr std::size_t kSharedFlagC = 0xc;
constexpr std::size_t kSharedAddress = 0xbc;  // string

constexpr std::uint32_t kBackgroundImage = 0x20009;
constexpr std::uint32_t kPicture = 0x2000a;
constexpr std::uint32_t kCaptionText = 0x900e4;  // raw-ok: text id
constexpr std::uint32_t kCaptionFont = 0x25;
constexpr std::uint32_t kFont = 0x24;
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kAll = 0xffffffffu;
constexpr std::uint32_t kListBoxBytes = 0x464;
constexpr std::uint32_t kTextButtonBytes = 0x94;
constexpr std::uint32_t kEditBytes = 0x90;
constexpr std::uint32_t kStaticTextBytes = 0x44;
constexpr std::uint32_t kSessionCapacity = 10;
constexpr std::uint32_t kSessionGrow = 5;
constexpr std::uint32_t kNameLength = 32;
constexpr std::uint32_t kPulseEventLine = 289;
constexpr int kSlotShow = 6;
constexpr LONG kScreenWidth = 800;
constexpr LONG kScreenHeight = 600;

// The flags (esp+0x10).
constexpr std::uint32_t kBuiltBase = 0x1;
constexpr std::uint32_t kErrorStringA = 0x800;
constexpr std::uint32_t kErrorStringB = 0x1000;

// The original's frame: the three strings, the lock, and the argument slots
// it reuses for the new objects and texts (esp+0x6c, esp+0x78).
struct Frame {
    String s1c, s2c, s3c;
    std::uint32_t lock[2];
    std::uint32_t slot6c;
    std::uint32_t slot78;
    String argument;  // the CEditControls' by-value string (slot78 points to it)
};

enum Kind : std::uint8_t { kMember, kDelete6c, kDelete78, kArgString, kS1c, kS2c, kS3c, kLock };
struct FrameUnwind {
    int toState;
    Kind kind;
    std::uintptr_t destroy;
    std::size_t offset;    // kMember
    std::uint32_t flag;    // destroyed only with this flag (0: always)
};
S3RE_CODE_CONSTANT std::uintptr_t D = kStringDestroy;
S3RE_CODE_CONSTANT std::uintptr_t T = kStringTidyFree;
// A text block's states from `s` (the new object): s1c, the first and
// second temporaries, the flagged text (twice), the text.
#define S3RE_BLOCK(s, del, first, second, bit)                                                         \
    {4, del, 0, 0, 0}, {s, kS1c, T, 0, 0}, {s + 1, first, T, 0, 0}, {s + 2, second, T, 0, 0},           \
        {s, kS1c, D, 0, bit}, {4, kS1c, D, 0, bit}, { 4, kS1c, T, 0, 0 }
S3RE_CODE_CONSTANT FrameUnwind kUnwind[] = {
    {-1, kMember, kElementDestroy, kElement, kBuiltBase},   // 0
    {0, kMember, kDialogDestroy, kDialogEnd, 0},            // 1
    {1, kMember, kStaticImageDestroy, kBackground, 0},      // 2
    {2, kMember, kStaticTextDestroy, kCaption, 0},          // 3
    {3, kMember, kSessionVectorDestroy, kSessions, 0},      // 4
    {4, kDelete6c, 0, 0, 0},                                // 5
    S3RE_BLOCK(6, kDelete78, kS3c, kS2c, 0x2),              // 6..12
    {4, kDelete6c, 0, 0, 0}, {4, kDelete6c, 0, 0, 0},       // 13, 14
    S3RE_BLOCK(15, kDelete78, kS2c, kS3c, 0x4),             // 15..21
    S3RE_BLOCK(22, kDelete6c, kS2c, kS3c, 0x8),             // 22..28
    S3RE_BLOCK(29, kDelete6c, kS2c, kS3c, 0x10),            // 29..35
    {4, kDelete6c, 0, 0, 0}, {36, kArgString, D, 0, 0},     // 36, 37
    {4, kDelete6c, 0, 0, 0}, {38, kArgString, D, 0, 0},     // 38, 39
    S3RE_BLOCK(40, kDelete78, kS2c, kS3c, 0x20),            // 40..46
    S3RE_BLOCK(47, kDelete78, kS2c, kS3c, 0x40),            // 47..53
    S3RE_BLOCK(54, kDelete6c, kS2c, kS3c, 0x80),            // 54..60
    S3RE_BLOCK(61, kDelete6c, kS2c, kS3c, 0x100),           // 61..67
    S3RE_BLOCK(68, kDelete6c, kS2c, kS3c, 0x200),           // 68..74
    S3RE_BLOCK(75, kDelete78, kS3c, kS2c, 0x400),           // 75..81
    {4, kLock, kLockDestroy, 0, 0},                         // 82
    {82, kS3c, T, 0, 0}, {83, kS1c, T, 0, 0}, {84, kS2c, T, 0, 0},  // 83..85
    {82, kS3c, D, 0, kErrorStringA}, {82, kS3c, D, 0, kErrorStringB}, {82, kS3c, T, 0, 0},  // 86..88
};
#undef S3RE_BLOCK
static_assert(sizeof(kUnwind) / sizeof(kUnwind[0]) == 89);

void UnwindFrame(std::uintptr_t self, Frame& f, int state, std::uint32_t flags) {
    while (state >= 0) {
        const FrameUnwind& e = kUnwind[state];
        if (e.flag == 0 || (flags & e.flag) != 0) {
            switch (e.kind) {
                case kMember: CallThis(e.destroy, self + e.offset); break;
                case kDelete6c:
                    CallCdecl(S3RE_CALL(kOperatorDelete, msvc6::Crt_OperatorDelete), f.slot6c);
                    break;
                case kDelete78:
                    CallCdecl(S3RE_CALL(kOperatorDelete, msvc6::Crt_OperatorDelete), f.slot78);
                    break;
                case kArgString: CallThis(e.destroy, f.slot78); break;
                case kS1c: CallThis(e.destroy, &f.s1c); break;
                case kS2c: CallThis(e.destroy, &f.s2c); break;
                case kS3c: CallThis(e.destroy, &f.s3c); break;
                case kLock: CallThis(e.destroy, f.lock); break;
            }
        }
        state = e.toState;
    }
}

void StoreFunctor(std::uintptr_t self, std::size_t at, std::uint32_t vtable, std::uint32_t member) {
    Field(self, at) = vtable;
    Field(self, at + 4) = static_cast<std::uint32_t>(self);
    Field(self, at + 8) = member;
    Field(self, at + 12) = 0;
    Field(self, at + 16) = 0;
}

std::uintptr_t ElementOrNull(std::uint32_t object) { return object == 0 ? 0 : ElementAt(object + 4); }

struct Context {
    std::uintptr_t self;
    Frame& f;
    volatile int& state;
    volatile std::uint32_t& flags;
    RECT rect;

    std::uint32_t Scale(std::int32_t x, std::int32_t y, std::int32_t right, std::int32_t bottom) {
        return CallThis(S3RE_CALL(kScaleBy4, Lobby_ScaleBy4_44c450), self, &rect, x, y, right, bottom);
    }
    RECT ScaledValue(std::int32_t x, std::int32_t y, std::int32_t right, std::int32_t bottom) {
        return *reinterpret_cast<const RECT*>(static_cast<std::uintptr_t>(Scale(x, y, right, bottom)));
    }
};

// A heap object (operator new; state `s`), kept in the slot esp+0x6c or
// esp+0x78.
std::uint32_t NewObject(Context& c, std::uint32_t bytes, bool slot78, int s) {
    const std::uint32_t object = CallCdecl(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew), bytes);
    (slot78 ? c.f.slot78 : c.f.slot6c) = object;
    c.state = s;
    return object;
}

// 0x47c218 and the like: s1c = string(string(TextAddress(id))) (states
// s + 1 .. s + 3; the allocator bytes the low byte of the slot esp+0x6c,
// which holds the text when the object is in esp+0x78); `substr` the
// variant of 0x90010 (a substr constructor instead of _Tidy + assign).
void BuildText(Context& c, std::uint32_t id, bool textInSlot6c, int s, String* first, String* second,
               bool substr) {
    Frame& f = c.f;
    const std::uint32_t text =
        CallThis(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress), Field(c.self, kGraphicsData), id, kAll);
    if (textInSlot6c) {
        f.slot6c = text;
    }
    f.s1c.allocator = static_cast<std::uint8_t>(f.slot6c);
    msvc6::String_Tidy(&f.s1c, nullptr, 0);
    c.state = s + 1;
    if (text == 0) {
        return;
    }
    const char* chars = reinterpret_cast<const char*>(text);
    first->allocator = static_cast<std::uint8_t>(f.slot6c);
    msvc6::String_Tidy(first, nullptr, 0);
    CallThis(S3RE_CALL(kAssignCharsN, msvc6::String_AssignChars), first, chars,
             static_cast<std::uint32_t>(std::strlen(chars)));
    if (substr) {
        c.state = s + 2;
        CallThis(S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr), second, first, 0u, kAll, &f.slot6c);
    } else {
        second->allocator = static_cast<std::uint8_t>(f.slot6c);
        c.state = s + 2;
        msvc6::String_Tidy(second, nullptr, 0);
        msvc6::String_AssignSubstr(second, nullptr, first, 0, kAll);
    }
    c.state = s + 3;
    msvc6::String_AssignSubstr(&f.s1c, nullptr, second, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(second, nullptr, 1);
    msvc6::String_Tidy(first, nullptr, 1);
}

// After the constructor: the text destroyed (inlined erase(0, npos) and
// _Tidy(true); state s + 6), if its flag is set.
void DestroyText(Context& c, std::uint32_t bit, int s) {
    c.state = 4;
    if ((c.flags & bit) == 0) {
        return;
    }
    c.flags = c.flags & ~bit;
    c.state = s + 6;
    msvc6::detail::Erase(&c.f.s1c, 0, msvc6::detail::Npos());
    c.state = 4;
    msvc6::String_Tidy(&c.f.s1c, nullptr, 1);
}

struct TextControl {
    std::size_t field;
    std::uint32_t text;
    std::int32_t x, y, right, bottom;
    std::uint32_t bit;
    int state;
    bool slot78;
};

// A CTextButton or CStaticText with a text (0x47c1ed and the like).
void NewTextControl(Context& c, const TextControl& t, bool button) {
    const std::uint32_t object = NewObject(c, button ? kTextButtonBytes : kStaticTextBytes, t.slot78, t.state);
    std::uint32_t result = 0;
    if (object != 0) {
        String* first = t.state == 6 ? &c.f.s3c : &c.f.s2c;
        String* second = t.state == 6 ? &c.f.s2c : &c.f.s3c;
        BuildText(c, t.text, t.slot78, t.state, first, second, false);
        c.flags = c.flags | t.bit;
        c.state = t.state + 4;
        const std::uint32_t rect = c.Scale(t.x, t.y, t.right, t.bottom);
        result = button ? CallThis(S3RE_CALL(kTextButton, CTextButton_Construct), object, rect, &c.f.s1c, 0u,
                                   kButtonStyle, 1u)
                        : CallThis(S3RE_CALL(kStaticText, CStaticText_Construct), object, rect, &c.f.s1c, kFont);
    }
    Field(c.self, t.field) = result;
    DestroyText(c, t.bit, t.state);
}

void NewListBox(Context& c, std::size_t field, std::int32_t x, std::int32_t y, std::int32_t right,
                std::int32_t bottom, std::uint32_t style, int s) {
    const std::uint32_t object = NewObject(c, kListBoxBytes, false, s);
    std::uint32_t result = 0;
    if (object != 0) {
        result = S3RE_CALL(kListBox, CListBox_Construct)(object, nullptr, c.ScaledValue(x, y, right, bottom), style, 1);
    }
    c.state = 4;
    Field(c.self, field) = result;
}


// 0x47c938 / 0x47c9bc: a CEditControl with a string by value (built in
// place; the callee owns it).
void NewEdit(Context& c, std::size_t field, bool fromConfig, std::int32_t x, std::int32_t y, std::int32_t right,
             std::int32_t bottom, int s) {
    const std::uint32_t object = NewObject(c, kEditBytes, false, s);
    std::uint32_t result = 0;
    if (object != 0) {
        String* argument = &c.f.argument;
        c.f.slot78 = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(argument));
        if (fromConfig) {
            const std::uint32_t source = CallThis(S3RE_CALL(kString14, GameConfig_String14), g_config.address());
            CallThis(S3RE_CALL(kStringSubstrDefault, msvc6::String_FromSubstrDefault), argument, source, 0u, kAll);
        } else {
            CallThis(S3RE_CALL(kStringFromCstr, msvc6::String_FromChars), argument, texts::kEmpty.c_str(), kAll);
        }
        const RECT rect = c.ScaledValue(x, y, right, bottom);
        result = S3RE_CALL(kEditControl, CEditControl_Construct)(object, nullptr, rect, *argument, 1);
    }
    c.state = 4;
    Field(c.self, field) = result;
}


void ReportPulseFailure(Context& c, std::uint32_t flag, int s) {
    c.flags = c.flags | flag;
    c.state = s;
    const std::uint32_t lastError = g_importGetLastError.get()();
    S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(texts::kVerifyPulseEvent.c_str(), texts::kSynchronizeIpp.c_str(),
                                                       kPulseEventLine, lastError, &c.f.s3c);
}

// 0x47d5d4: under the shared data's lock: the address text and the two
// events pulsed.
void PulseEvents(Context& c, std::uint32_t sharedArg) {
    Frame& f = c.f;
    const std::uintptr_t self = c.self;
    CallThis(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), f.lock,
             CallThis(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), Field(self, kSharedData)));
    c.state = 82;
    if (Field(Field(self, kSharedData), kSharedBusy) == 0) {
        Field(Field(self, kSharedData), kSharedFlagC) = 1;
    }
    CallThis(S3RE_CALL(kEditSetText, CEditControl_SetText), Field(self, kEditAddress),
             Field(self, kSharedData) + kSharedAddress);

    auto pulse = [&](std::size_t event) {
        const std::uint32_t object = Field(Field(self, kSharedData), event);
        return g_importPulseEvent.get()(reinterpret_cast<void*>(static_cast<std::uintptr_t>(Field(object, kEventHandle))));
    };
    if (pulse(kSharedEventA) == 0) {
        // 0x47d636: the location string "" (string(string(""))).
        CallThis(S3RE_CALL(kStringDefault, msvc6::String_Default), &f.s3c, &f.slot6c);
        c.state = 83;
        CallThis(S3RE_CALL(kStringFromText, msvc6::String_FromText), &f.s1c, texts::kEmpty.c_str(), &f.slot78);
        c.state = 84;
        CallThis(S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr), &f.s2c, &f.s1c, 0u, kAll, &sharedArg);
        c.state = 85;
        msvc6::String_AssignSubstr(&f.s3c, nullptr, &f.s2c, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&f.s2c, nullptr, 1);
        msvc6::String_Tidy(&f.s1c, nullptr, 1);
        ReportPulseFailure(c, kErrorStringA, 86);
        c.state = 82;
        if ((c.flags & kErrorStringA) != 0) {
            c.flags = c.flags & ~kErrorStringA;
            CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &f.s3c);
        }
    }
    if (pulse(kSharedEventB) == 0) {
        CallThis(S3RE_CALL(kStringFromCstr, msvc6::String_FromChars), &f.s3c, texts::kEmpty.c_str(), kAll);
        ReportPulseFailure(c, kErrorStringB, 87);
        c.state = 82;
        if ((c.flags & kErrorStringB) != 0) {
            c.flags = c.flags & ~kErrorStringB;
            c.state = 88;
            CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &f.s3c, 0u, msvc6::detail::Npos());
            msvc6::String_Tidy(&f.s3c, nullptr, 1);
        }
    }
    c.state = 4;
    CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), f.lock);
}

}  // namespace

std::uintptr_t __fastcall CConnectionDialog_Construct(std::uintptr_t self, void* edx, std::uint32_t graphicsData,
                                                      std::uint32_t arg2, std::uint32_t sharedData,
                                                      std::uint32_t mostDerived);
using ConnectionConstructFn = decltype(&CConnectionDialog_Construct);

S3RE_HOOK(0x0047bf20, CConnectionDialog_Construct, ConnectionConstructFn, Original_CConnectionDialog_Construct,
          CConnectionDialog_Construct);

// Purpose: Builds the multiplayer connection screen: the provider, game and
// player lists, the join / create / back buttons, the name and address
// fields and their captions; then signals the network side through the
// shared data's events.
std::uintptr_t __fastcall CConnectionDialog_Construct(std::uintptr_t self, void*, std::uint32_t graphicsData,
                                                      std::uint32_t arg2, std::uint32_t sharedData,
                                                      std::uint32_t mostDerived) {
    Frame f;
    std::memset(static_cast<void*>(&f), 0, sizeof(f));
    f.slot6c = graphicsData;
    f.slot78 = mostDerived;
    volatile int state = -1;
    volatile std::uint32_t flags = 0;
    Context c{self, f, state, flags, {}};
    __try {
        if (mostDerived != 0) {
            Field(self, kElementVbPtr) = vbtables::kCConnectionDialog;
            Field(self, kGroupVbPtr) = vbtables::kCConnectionDialog_group;
            CallThis(S3RE_CALL(kElementConstruct, CScreenElement_Construct), self + kElement);
            flags = kBuiltBase;
            state = 0;
        }
        const std::uint32_t background = *reinterpret_cast<const std::uint32_t*>(
            CallThis(S3RE_CALL(kGuiImage, CGraphicsData_GuiImagePointer), graphicsData, &f.slot78, kBackgroundImage));
        const RECT screen{0, 0, kScreenWidth, kScreenHeight};
        S3RE_CALL(kDialogConstruct, CDialog_Construct)(self, nullptr, screen, background, 0);
        Field(self, kSharedData) = sharedData;
        Field(self, kArg2) = arg2;
        Field(self, kGraphicsData) = graphicsData;
        state = 1;
        CallThis(kStaticImage, self + kBackground, c.Scale(0, 0, 200, 150), kPicture);
        state = 2;
        CallThis(S3RE_CALL(kStaticTextId, CStaticText_ConstructTextId), self + kCaption, c.Scale(78, 7, 129, 13),
                 kCaptionText, kCaptionFont);
        state = 3;

        // 0x47c034: the child pointers, the functors, the sessions' vector.
        for (std::size_t field = kButtonA; field <= kPlayerList; field += 4) {
            Field(self, field) = 0;
        }
        Field(self, kStaticTexts[5]) = 0;
        StoreFunctor(self, kFunctorProvider, vtables::kConnectionSelectFunctor, kOnProviderSelected);
        StoreFunctor(self, kFunctorGame, vtables::kConnectionSelectFunctor, kOnGameSelected);
        StoreFunctor(self, kFunctorIdle, vtables::kConnectionElementFunctor, kOnIdle);
        StoreFunctor(self, kFunctorB, vtables::kConnectionElementFunctor, kOnMember47df70);
        StoreFunctor(self, kFunctorC, vtables::kConnectionElementFunctor, kOnMember47efd0);
        StoreFunctor(self, kFunctorJoin, vtables::kConnectionElementFunctor, kOnJoinGame);
        CallThis(S3RE_CALL(kSessionVector, watcom::BareVectorConstructor_499690), self + kSessions, kSessionCapacity);
        Field(self, kSessions + 0x14) = 0;
        Field(self, kSessions + 0x18) = kSessionGrow;
        Field(self, kSessions) = vtables::kWCValSortedVector_CRunningSession;
        StoreDialogVtables(self, vtables::kCConnectionDialog, vtables::kCConnectionDialog_group,
                           vtables::kCConnectionDialog_element, kVtorDispBase);
        state = 4;
        CallThis(S3RE_CALL(kSetFontType, CStaticText_SetFontType), self + kCaption, 7u);

        // 0x47c194: the children on the heap.
        NewListBox(c, kProviderList, 32, 30, 98, 55, 0, 5);
        NewTextControl(c, {kButtonA, 0x90005, 32, 57, 57, 63, 0x2, 6, true}, true);
        NewListBox(c, kGameList, 32, 79, 98, 110, 0, 13);
        NewListBox(c, kPlayerList, 114, 79, 180, 110, 4, 14);
        NewTextControl(c, {kButtonB, 0x90006, 170, 139, 195, 145, 0x4, 15, true}, true);
        NewTextControl(c, {kButtonC, 0x90007, 140, 139, 165, 145, 0x8, 22, false}, true);
        NewTextControl(c, {kButtonD, 0x90008, 110, 139, 135, 145, 0x10, 29, false}, true);
        NewEdit(c, kEditName, true, 114, 30, 180, 36, 36);
        NewEdit(c, kEditAddress, false, 114, 49, 180, 55, 38);
        NewTextControl(c, {kStaticTexts[0], 0x90009, 32, 22, 98, 28, 0x20, 40, true}, false);
        NewTextControl(c, {kStaticTexts[1], 0x9000a, 32, 71, 98, 77, 0x40, 47, true}, false);
        NewTextControl(c, {kStaticTexts[2], 0x9000b, 114, 71, 180, 77, 0x80, 54, false}, false);
        NewTextControl(c, {kStaticTexts[3], 0x9000c, 114, 22, 180, 28, 0x100, 61, false}, false);
        NewTextControl(c, {kStaticTexts[4], 0x9000d, 114, 41, 180, 47, 0x200, 68, false}, false);

        // 0x47d221: the last static text (substr variant; destroyed by
        // erase 0x407b10 and an inlined release).
        {
            constexpr std::uint32_t kBit = 0x400;
            const std::uint32_t object = NewObject(c, kStaticTextBytes, true, 75);
            std::uint32_t result = 0;
            if (object != 0) {
                BuildText(c, 0x90010, false, 75, &f.s3c, &f.s2c, true);
                flags = flags | kBit;
                state = 79;
                result = CallThis(S3RE_CALL(kStaticText, CStaticText_Construct), object, c.Scale(32, 123, 98, 129),
                                  &f.s1c, kFont);
            }
            Field(self, kStaticTexts[5]) = result;
            state = 4;
            if ((flags & kBit) != 0) {
                flags = flags & ~kBit;
                state = 81;
                CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &f.s1c, 0u, msvc6::detail::Npos());
                state = 4;
                if (f.s1c.ptr != nullptr) {
                    msvc6::detail::Release(f.s1c.ptr);
                }
            }
        }

        // 0x47d37c: the children's settings.
        Field(Field(self, kButtonD), kButtonFlag44) = 1;
        CallVirtual(ElementAt(Field(self, kEditAddress) + 4), kSlotShow, 1u);
        CallVirtual(ElementAt(Field(self, kEditName) + 4), kSlotShow, 1u);
        CallThis(S3RE_CALL(kSetMaxLength, CEditControl_SetMaxLength), Field(self, kEditName), kNameLength);
        CallVirtual(ElementAt(Field(self, kProviderList) + 4), kSlotShow, 1u);
        CallVirtual(ElementAt(Field(self, kGameList) + 4), kSlotShow, 1u);
        CallVirtual(ElementAt(Field(self, kPlayerList) + 4), kSlotShow, 1u);
        Field(Field(self, kProviderList), kListSelectFunctor) = static_cast<std::uint32_t>(self + kFunctorProvider);
        Field(Field(self, kGameList), kListSelectFunctor) = static_cast<std::uint32_t>(self + kFunctorGame);
        Field(Field(self, kGameList), kListIdleFunctor) = static_cast<std::uint32_t>(self + kFunctorIdle);
        Field(Field(self, kButtonA), kButtonClick) = static_cast<std::uint32_t>(self + kFunctorB);
        Field(Field(self, kButtonB), kButtonClick) = static_cast<std::uint32_t>(self + kFunctorC);
        Field(Field(self, kButtonC), kButtonClick) = static_cast<std::uint32_t>(self + kFunctorJoin);

        // 0x47d474: the group's children.
        const std::uintptr_t group = self + kGroupPart;
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, self + kBackground);
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, self + kCaption);
        for (const std::size_t field : {kProviderList, kButtonA, kGameList, kPlayerList, kButtonB, kButtonC, kButtonD}) {
            CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, ElementOrNull(Field(self, field)));
        }
        for (const std::size_t field : {kStaticTexts[0], kStaticTexts[1], kStaticTexts[2], kStaticTexts[3],
                                        kStaticTexts[5]}) {
            CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, Field(self, field));
        }
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, ElementOrNull(Field(self, kEditName)));

        PulseEvents(c, sharedData);
    } __finally {
        if (AbnormalTermination()) {
            UnwindFrame(self, f, state, flags);
        }
    }
    return self;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog and the
// shared data in the scene, the children on the fake heap; every callee a
// recording stub (the constructors return their object and give it a vbptr
// to a scene element whose slot 6 records; the texts by contents) except the
// string functions; PulseEvent and GetLastError patched (PulseEvent fails at
// random); one case in four makes the n-th stub throw, some operator new
// calls fail.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kShared = 0x1000;
constexpr std::size_t kEvents = 0x1200;
constexpr std::size_t kTexts = 0x1400;  // 8 texts of 0x40
constexpr std::size_t kConfigString = 0x1700;
constexpr std::size_t kChildElement = 0x3c00;
constexpr std::size_t kVbTables = 0x3e00;

std::uint32_t Addr(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

// The constructed object's vbptr (+4) to a vbtable inside it (+0x10) whose
// displacement reaches the scene's child element.
void GiveElement(std::uint32_t object) {
    if (object == 0) {
        return;
    }
    const std::uint32_t element = scene::SceneAt(kChildElement);
    *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(object + 4)) = object + 0x10;
    *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(object + 0x14)) = element - (object + 4);
}

std::uint32_t __fastcall DialogStub(std::uint32_t self, void*, RECT rect, std::uint32_t background,
                                    std::uint32_t mostDerived) {
    const std::uint32_t values[6] = {static_cast<std::uint32_t>(rect.left), static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right), static_cast<std::uint32_t>(rect.bottom),
                                     background, mostDerived};
    return dt::LogCall(kDialogConstruct, self, values, 6);
}

std::uint32_t __fastcall ListBoxStub(std::uint32_t self, void*, RECT rect, std::uint32_t style, std::uint32_t a) {
    const std::uint32_t values[6] = {static_cast<std::uint32_t>(rect.left), static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right), static_cast<std::uint32_t>(rect.bottom),
                                     style, a};
    dt::LogCall(kListBox, self, values, 6);
    GiveElement(self);
    return self;
}

std::uint32_t __fastcall EditStub(std::uint32_t self, void*, RECT rect, String text, std::uint32_t a) {
    const std::uint32_t values[6] = {static_cast<std::uint32_t>(rect.left), static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right), static_cast<std::uint32_t>(rect.bottom),
                                     dt::StringContents(Addr(&text)), a};
    const std::uint32_t values2[1] = {text.allocator};
    msvc6::String_Destroy(&text, nullptr);
    dt::LogCall(kEditControl, self, values, 6);
    scene::Current().log.push_back(values2[0]);
    GiveElement(self);
    return self;
}

int __stdcall PulseEventStub(void* handle) {
    const std::uint32_t values[1] = {Addr(handle)};
    const std::uint32_t eax = dt::LogCall(0x6550d4, 0, values, 1);  // raw-ok: the import slot as the id
    return scene::Current().rng.Chance(1, 4) ? 0 : static_cast<int>(eax | 1);
}

std::uint32_t __stdcall GetLastErrorStub() {
    return dt::LogCall(0x6550e8, 0, nullptr, 0);  // raw-ok: the import slot as the id
}

void __fastcall ThrowStub(const char* expression, const char* file, std::uint32_t line, std::uint32_t code,
                          const String* location) {
    const std::uint32_t values[6] = {Addr(expression), Addr(file), line, code, dt::StringContents(Addr(location)),
                                     location->allocator};
    dt::LogCall(static_cast<std::uint32_t>(kThrowWin32Error), 0, values, 6);
}

void Compare(test::Context& ctx, ConnectionConstructFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kElementConstruct, 0>()
        .This<kElementDestroy, 0>()
        .This<kDialogDestroy, 0>()
        .This<kGuiImage, 2>()
        .This<kTextAddress, 2>()
        .This<kScaleBy4, 5>()
        .This<kStaticImage, 2>()
        .This<kStaticImageDestroy, 0>()
        .This<kStaticTextId, 3>()
        .This<kStaticText, 3>()
        .This<kStaticTextDestroy, 0>()
        .This<kSetFontType, 1>()
        .This<kSessionVector, 1>()
        .This<kSessionVectorDestroy, 0>()
        .This<kTextButton, 5>()
        .This<kSetMaxLength, 1>()
        .This<kEditSetText, 1>()
        .This<kGroupAddChild, 1>()
        .This<kString14, 0>()
        .This<kGetLock, 0>()
        .This<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .Custom(kDialogConstruct, reinterpret_cast<const void*>(&DialogStub))
        .Custom(kListBox, reinterpret_cast<const void*>(&ListBoxStub))
        .Custom(kEditControl, reinterpret_cast<const void*>(&EditStub))
        .Custom(kThrowWin32Error, reinterpret_cast<const void*>(&ThrowStub));
    dt::Ctl().stringArgs = {{static_cast<std::uint32_t>(kStaticText), 2u}, {static_cast<std::uint32_t>(kTextButton), 2u}};
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t self, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == kTextAddress) {
            *eax = rng.Chance(1, 8) ? 0 : scene::SceneAt(kTexts + (args[0] & 7) * 0x40);
        } else if (id == kTextButton || id == kStaticText) {
            GiveElement(self);
            *eax = self;
        } else if (id == kString14) {
            *eax = scene::SceneAt(kConfigString);
        }
        return true;
    };
    scene::ThisSlot(0x18, 1);
    const std::uint32_t pulse = Addr(reinterpret_cast<const void*>(&PulseEventStub));
    const std::uint32_t lastError = Addr(reinterpret_cast<const void*>(&GetLastErrorStub));
    test::PatchBytes(g_importPulseEvent.address(), &pulse, 4);
    test::PatchBytes(g_importGetLastError.address(), &lastError, 4);

    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        if (fill.Chance(1, 2)) {
            scene::Put32(kThis + kElementVbPtr, vbtables::kCConnectionDialog);
        } else {
            dt::SceneVbPtr(kThis + kElementVbPtr, kVbTables, static_cast<std::int32_t>(kElement - kElementVbPtr));
        }
        scene::Put32(kChildElement, scene::ThisVtableAddress());
        for (std::size_t t = 0; t < 8; ++t) {
            scene::PutText(fill, kTexts + t * 0x40);
        }
        scene::PutRandomString(fill, kConfigString, kConfigString + 0x10);
        scene::Put32(kShared + kSharedEventA, scene::SceneAt(kEvents));
        scene::Put32(kShared + kSharedEventB, scene::SceneAt(kEvents + 0x10));
        scene::Put32(kShared + kSharedBusy, fill.Chance(1, 2) ? 0 : fill.Next32());
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t graphics = fill.Next32();
        const std::uint32_t arg2 = fill.Next32();
        const std::uint32_t shared = scene::SceneAt(kShared);
        const std::uint32_t most = fill.Chance(1, 4) ? 0 : 1 + fill.Below(0x300);
        const int throwAt = fill.Chance(1, 4) ? static_cast<int>(fill.Below(100)) : -1;
        scene::RunOptions options;
        options.seed = fill.Next64();
        const std::uint32_t failSizes[] = {kListBoxBytes, kTextButtonBytes, kEditBytes, kStaticTextBytes};
        options.failSize = fill.Chance(1, 8) ? failSizes[fill.Below(4)] : 0;
        // A failed allocation makes both versions fault on the null child
        // (an SEH unwind); a stub throwing inside that unwind would end in
        // terminate(), so the two are not combined.
        const int throwCall = options.failSize != 0 ? -1 : throwAt;
        const scene::Result a = dt::RunCase(initial, options, throwCall, [&] {
            return static_cast<std::uint32_t>(Original_CConnectionDialog_Construct(self, nullptr, graphics, arg2,
                                                                                   shared, most));
        });
        const scene::Result b = dt::RunCase(initial, options, throwCall, [&] {
            return static_cast<std::uint32_t>(ours(self, nullptr, graphics, arg2, shared, most));
        });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "CConnectionDialog", i)) {
            dt::ReportLogDifference(ctx, a, b);
            break;
        }
    }
    test::UnpatchBytes(g_importGetLastError.address());
    test::UnpatchBytes(g_importPulseEvent.address());
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
}

// Wrong: the join button's flag +0x44 not set.
std::uintptr_t __fastcall WrongConstruct(std::uintptr_t self, void* edx, std::uint32_t graphicsData,
                                         std::uint32_t arg2, std::uint32_t sharedData, std::uint32_t mostDerived) {
    const std::uintptr_t result = CConnectionDialog_Construct(self, edx, graphicsData, arg2, sharedData, mostDerived);
    if (Field(self, kButtonD) != 0) {
        Field(Field(self, kButtonD), kButtonFlag44) = 0;
    }
    return result;
}

}  // namespace

S3RE_TEST(ConnectionDialogConstruct_MatchOriginal) {
    Compare(ctx, &CConnectionDialog_Construct, 1500);
}

S3RE_TEST(ConnectionDialogConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
