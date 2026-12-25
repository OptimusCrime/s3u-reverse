// CLobbyDialog::LoadBanner (0x004489d0, Dirk\LobbyDialogs.cpp; r20-part2;
// was Lobby_sub_4489d0). thiscall () -> void. Callers: the lobby dialog's
// setup and CLobbyDialog::CloseDownloadDialog 0x448960 (after the banner
// download). Loads <game folder>Banner\Banner.png with PaintLib into the
// dialog's banner surface (the CStaticSurface at +0x550):
//   CAnyBmp bmp (0x5a4350); CPNGDecoder decoder (0x5a45c0);
//   try {
//     string path = g_gameFolder + "Banner\\Banner.png" (0x401c70);
//     decoder.MakeBmpFromFile(path.c_str(), &bmp, 32) (0x5a4a00);
//     path destroyed inline (erase 0x407b10, _Tidy(true));
//     surface = GetSurface (0x41df30); Lock(0, &desc, 0) (0x5bf050);
//     for y < min(bmp.height, desc.height), x < min(bmp.width, desc.width)
//       (unsigned): the BGRA pixel as a 16-bit colour, 5-6-5 when the red
//       mask is 0xf800, else 5-5-5, at the word (pitch * y >> 1) + x;
//     hr = surface->dd->Unlock(desc.lpSurface) (slot 0x80);
//     if CheckResult(hr, "CSurface::DDUnlock") (0x5bf2e0) is
//       DDERR_SURFACELOST: Unlock and CheckResult once more;
//   } catch (CTextException e) {   // by value (copy 0x5a42c0)
//     if e's code is 4, 3 or 5 (Folded_GetMember4, read up to three times):
//       the lobby pair (+0x5e54, +0x5e58, the string +0x5e5c) is reset
//       from a default Lobby pair (Lobby::CImageDescription::CImageDescription; the string assigned
//       inline as assign(x, 0, npos), the local's string erased inline and
//       freed);
//     ~e (0x5a4330);
//   }
//   ~decoder (0x5a4600); ~bmp (0x5a43e0).
// The catch block (0x448b9e..0x448d1f) is part of this function.
//
// The catch by value: an SEH filter that never handles copies the thrown
// CTextException with its copy constructor in the search pass (where the
// runtime's BuildCatchObject does), and a C++ catch (...) runs the catch
// block (other exceptions rethrown); our runtime then destroys the thrown
// object through its ThrowInfo, after the block, as the original's does.
// (Handling it with __except instead destroyed the thrown object during
// the unwinding, before the catch block.) The unwinding (funcinfo of 0x636588) is mirrored: the path string
// (state 3) when the exception leaves the try block, the decoder and the
// bitmap when any other exception leaves the function.
// Known difference (uninitialized stack data): the default pair's string
// takes the top byte of its own address as allocator byte in the original
// (Init_5ebfb0); it is only assigned from, so nothing keeps it.

#include "common/word_size.h"
#include "game/framework/surface_access.h"
#include "game/framework/framework_layout.h"
#include "game/call.h"
#include "game/texts.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/exception_record.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "thirdparty/paintlib_layout.h"

#if S3RE_WITH_TESTS
#include <windows.h>
#endif

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::thirdparty {
// Our replacements called here (S3RE_CALL, game/call.h).
s3re::thirdparty::CAnyBmp* __fastcall CAnyBmp_Construct(s3re::thirdparty::CAnyBmp* self, void* edx);                            // thirdparty/paintlib.cpp
void __fastcall CAnyBmp_Destroy(s3re::thirdparty::CAnyBmp* self, void* edx);                                  // thirdparty/paintlib.cpp
void __fastcall CTextException_Destroy(s3re::thirdparty::CTextException* self, void* edx);                              // thirdparty/paintlib.cpp
s3re::thirdparty::CTextException* __fastcall CTextException_CopyConstruct(s3re::thirdparty::CTextException* self, void* edx,
                                                                         const s3re::thirdparty::CTextException* other);  // thirdparty/paintlib2.cpp
CPNGDecoder* __fastcall CPNGDecoder_Construct(s3re::thirdparty::CPNGDecoder* self, void* edx);                          // thirdparty/paintlib2.cpp
void __fastcall CPNGDecoder_Destroy(s3re::thirdparty::CPNGDecoder* self, void* edx);                        // thirdparty/paintlib2.cpp
void __fastcall CPicDecoder_MakeBmpFromFile(CPicDecoder* self, void* edx, const char* fileName, CBmp* bitmap,
                                            std::int32_t bpp);  // thirdparty/paintlib_decode.cpp
void __cdecl CPicDecoder_raiseError(std::int32_t code, const char* text);  // thirdparty/paintlib_errors.cpp
std::uint32_t __fastcall CBmp_Create(s3re::thirdparty::CBmp* self, void* edx, std::int32_t width, std::int32_t height, std::uint32_t bpp,
                                     std::uint32_t alpha);  // thirdparty/paintlib.cpp
}  // namespace s3re::thirdparty

namespace s3re::game {
::s3re::game::lobby::ImageDescription* __fastcall Lobby_CImageDescription_Construct(::s3re::game::lobby::ImageDescription* self, void* edx);  // game/framework/framework_helpers.cpp
}  // namespace s3re::game

namespace s3re::game::ui {

namespace {

using msvc6::String;
using Dword = std::uint32_t;

namespace fn {
S3RE_CODE_CONSTANT std::uintptr_t kAnyBmpConstruct = S3RE_CODE(0x005a4350, CAnyBmp_Construct);    // CAnyBmp::CAnyBmp
S3RE_CODE_CONSTANT std::uintptr_t kAnyBmpDestroy = S3RE_CODE(0x005a43e0, CAnyBmp_Destroy);      // CAnyBmp::~CAnyBmp
S3RE_CODE_CONSTANT std::uintptr_t kPngDecoderConstruct = S3RE_CODE(0x005a45c0, CPNGDecoder_Construct);
S3RE_CODE_CONSTANT std::uintptr_t kPngDecoderDestroy = S3RE_CODE(0x005a4600, CPNGDecoder_Destroy);
S3RE_CODE_CONSTANT std::uintptr_t kMakeBmpFromFile = S3RE_CODE(0x005a4a00, CPicDecoder_MakeBmpFromFile);    // CPicDecoder::MakeBmpFromFile
S3RE_CODE_CONSTANT std::uintptr_t kTextExceptionCopy = S3RE_CODE(0x005a42c0, CTextException_CopyConstruct);  // CTextException(const CTextException&)
S3RE_CODE_CONSTANT std::uintptr_t kTextExceptionDestroy = S3RE_CODE(0x005a4330, CTextException_Destroy);
S3RE_CODE_CONSTANT std::uintptr_t kLobbyPairInit = S3RE_CODE(0x005ebfb0, Lobby_CImageDescription_Construct);      // Lobby::CImageDescription::CImageDescription
}  // namespace fn

constexpr std::uint32_t kBannerBpp = 32;
constexpr std::uint32_t kRedMask565 = 0xf800;

// The catch clause's type (".?AVCTextException@@") and code values.
constexpr char kTextExceptionName[] = ".?AVCTextException@@";
constexpr int kCodeResetsPair[] = {4, 3, 5};

// The state of the original's unwind map that matters here.
// The bitmap and the decoder are built and destroyed explicitly where the
// original's unwind map does (their bytes: members of the classes would run
// their constructors and destructors themselves).
struct Frame {
    msvc6::ObjectBytes<thirdparty::CAnyBmp> bmp;
    msvc6::ObjectBytes<thirdparty::CPNGDecoder> decoder;
    String path;
    bool bmpBuilt = false;
    bool decoderBuilt = false;
    bool pathBuilt = false;
};

// The copy of a thrown CTextException, made where the runtime builds the
// catch object: in the first (search) pass, before the unwinding. Its bytes:
// built and destroyed through the hooked functions where the original does.
struct CaughtText {
    bool matched = false;
    msvc6::ObjectBytes<thirdparty::CTextException> copy;
};

int CopyTextException(msvc6::Thrown record, CaughtText* out) {
    // Matched like a pointer catch, but the object is the thrown one itself.
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCTextException, kTextExceptionName);
    if (match.matched && !out->matched) {
        out->matched = true;
#if S3RE_64BIT()
        const auto* const text = record->text;
#else
        const auto* const text =
            msvc6::ExceptionPointer<const thirdparty::CTextException>(record->ExceptionInformation[1]);
#endif
        S3RE_CALL(fn::kTextExceptionCopy, thirdparty::CTextException_CopyConstruct)(out->copy.get(), nullptr, text);
    }
    return msvc6::kNotCaught;
}

std::uint16_t Pixel16(const std::uint8_t* bgra, bool is565) {
    const std::uint32_t r = bgra[2] & 0xf8u;
    const std::uint32_t b = static_cast<std::uint32_t>(bgra[0] >> 3);
    if (is565) {
        return static_cast<std::uint16_t>((((r << 5) + (bgra[1] & 0xfcu)) << 3) | b);
    }
    return static_cast<std::uint16_t>((((r << 5) + (bgra[1] & 0xf8u)) << 2) | b);
}

void CopyPixels(const thirdparty::CBmp& bmp, const ddraw::SurfaceDesc& desc) {
    auto* const pixels = static_cast<std::uint16_t*>(desc.surface);
    const bool is565 = desc.pixel_format.red_mask == kRedMask565;
    for (Dword y = 0; y < std::min<Dword>(static_cast<Dword>(bmp.height), desc.height); ++y) {
        const std::uint8_t* row = bmp.lines[y];
        const Dword rowStart = static_cast<Dword>(static_cast<std::int32_t>(desc.pitch * y) >> 1);  // in words
        for (Dword x = 0; x < std::min<Dword>(static_cast<Dword>(bmp.width), desc.width); ++x) {
            pixels[rowStart + x] = Pixel16(row + x * 4, is565);
        }
    }
}

// The try block (states 2..4).
void LoadIntoSurface(CLobbyDialog* self, Frame& f) {
    msvc6::String_ConcatChars(&f.path, &g_gameFolder.get(), texts::kBannerFile.c_str());
    f.pathBuilt = true;
    S3RE_CALL(fn::kMakeBmpFromFile, thirdparty::CPicDecoder_MakeBmpFromFile)(
        f.decoder.get(), nullptr, msvc6::detail::CStr(&f.path), f.bmp.get(), kBannerBpp);
    f.pathBuilt = false;
    msvc6::String_Erase(&f.path, nullptr, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&f.path, nullptr, 1);

    auto* const surface =
        self->banner.GetSurface();
    ddraw::SurfaceDesc desc;  // Lock fills it
    surface->Lock(nullptr, &desc, 0);
    CopyPixels(*f.bmp.get(), desc);
    ddraw::UnlockChecked(surface, desc.surface);
}

// The catch block.
void OnTextException(CLobbyDialog* self, thirdparty::CTextException* caught) {
    const int code = caught->code;
    if (code == kCodeResetsPair[0] || code == kCodeResetsPair[1] || code == kCodeResetsPair[2]) {
        lobby::ImageDescription none;  // an empty one
        S3RE_CALL(fn::kLobbyPairInit, Lobby_CImageDescription_Construct)(&none, nullptr);
        self->banner_image.id = none.id;
        self->banner_image.second = none.second;
        msvc6::String_AssignSubstr(&self->banner_image.name, nullptr, &none.name, 0, msvc6::detail::Npos());
        msvc6::String_Erase(&none.name, nullptr, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&none.name, nullptr, 1);
    }
    S3RE_CALL(fn::kTextExceptionDestroy, thirdparty::CTextException_Destroy)(caught, nullptr);
}

// The try block with a filter that only builds the catch object.
void LoadWithCopy(CLobbyDialog* self, Frame& f, CaughtText* caught) {
    S3RE_TRY_CATCH {
        LoadIntoSurface(self, f);
    } S3RE_CATCH(CopyTextException(S3RE_THROWN, caught)) {
    } S3RE_CATCH_END
}

// try { } catch (CTextException e): a C++ catch (...) of our compiler, so
// that its runtime destroys the thrown object after the catch block, as the
// original's does; other exceptions are rethrown.
void TryLoad(CLobbyDialog* self, Frame& f) {
    CaughtText caught;
    try {
        LoadWithCopy(self, f, &caught);
    } catch (...) {
        if (!caught.matched) {
            throw;
        }
        if (f.pathBuilt) {  // the unwinding to the try's state
            f.pathBuilt = false;
            msvc6::String_Destroy(&f.path, nullptr);
        }
        OnTextException(self, caught.copy.get());
    }
}

void LoadBanner(CLobbyDialog* self, Frame& f) {
    S3RE_TRY {
        S3RE_CALL(fn::kAnyBmpConstruct, thirdparty::CAnyBmp_Construct)(f.bmp.get(), nullptr);
        f.bmpBuilt = true;
        S3RE_CALL(fn::kPngDecoderConstruct, thirdparty::CPNGDecoder_Construct)(f.decoder.get(), nullptr);
        f.decoderBuilt = true;
        TryLoad(self, f);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING && f.pathBuilt) {
            msvc6::String_Destroy(&f.path, nullptr);
        }
        if (f.decoderBuilt) {
            S3RE_CALL(fn::kPngDecoderDestroy, thirdparty::CPNGDecoder_Destroy)(f.decoder.get(), nullptr);
        }
        if (f.bmpBuilt) {
            S3RE_CALL(fn::kAnyBmpDestroy, thirdparty::CAnyBmp_Destroy)(f.bmp.get(), nullptr);
        }
    } S3RE_END;
}

}  // namespace

void __fastcall CLobbyDialog_LoadBanner(CLobbyDialog* self, void* edx);
using LoadBannerFn = decltype(&CLobbyDialog_LoadBanner);

S3RE_HOOK(0x004489d0, CLobbyDialog_LoadBanner, LoadBannerFn, Original_CLobbyDialog_LoadBanner, CLobbyDialog_LoadBanner);

// Purpose: Loads the lobby's advertising banner (Banner\Banner.png, the
// downloaded picture) into the lobby dialog's banner surface; when the file
// is missing or broken the remembered banner pair is reset (probably so the
// next lobby visit downloads it again).
void __fastcall CLobbyDialog_LoadBanner(CLobbyDialog* self, void*) {
    Frame f;
    LoadBanner(self, f);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the dialog in a separate buffer (its fields lie past
// the scene), the CSurface at scene +0x100 (its IDirectDrawSurface a FakeCom
// at +0x40), the pixels at +0x1000. Faked: MakeBmpFromFile (creates the
// bitmap, 1..8 x 1..8, random pixels, or throws CTextException code 1..6
// through CPicDecoder::raiseError), GetSurface, Lock (desc: size 0..9 x
// 0..9, pitch 2 * width + 0..3, red mask 0xf800 or 0x7c00) and CheckResult
// (DDERR_SURFACELOST sometimes; or throws a CTextException). Compared: the
// scene, heap, calls, and the dialog's pair fields with the string by
// contents.
// ---------------------------------------------------------------------------

namespace {

namespace fn {
S3RE_CODE_CONSTANT std::uintptr_t kGetSurface = S3RE_CODE(0x0041df30, CStaticSurface_GetSurface);         // CStaticSurface::GetSurface
S3RE_CODE_CONSTANT std::uintptr_t kSurfaceLock = S3RE_CODE(0x005bf050, DirectX_CSimpleSurface_Lock);        // DirectX::CSurface::Lock
S3RE_CODE_CONSTANT std::uintptr_t kCheckResult = S3RE_CODE(0x005bf2e0, DirectX_CSimpleSurface_CheckResult);        // DirectX::CSurface::CheckResult
}  // namespace fn

inline std::uintptr_t Addr(const void* p) { return reinterpret_cast<std::uintptr_t>(p); }

namespace scene = test::scene;

constexpr std::size_t kSurface = 0x100;
constexpr std::size_t kDdSurfaceObject = 0x40;
constexpr std::size_t kPixels = 0x1000;
constexpr std::size_t kDialogBytes = 0x5e70;

alignas(16) std::uint8_t g_dialog[kDialogBytes];
alignas(16) std::uint8_t g_dialogInitial[kDialogBytes];
std::uint32_t g_throwCheck = 0;  // CheckResult throws in this run

void Raise(int code) {
    S3RE_CALL(0x005a4c40, thirdparty::CPicDecoder_raiseError)(code, texts::kDDUnlock.c_str());
}

Dword __fastcall FakeMakeBmp(std::uintptr_t decoder, void*, Dword file, Dword bmp, Dword bpp) {
    scene::Log({0x5a4a00u, scene::Norm(static_cast<Dword>(decoder)), bpp});
    const char* name = reinterpret_cast<const char*>(static_cast<std::uintptr_t>(file));
    for (; *name != 0; ++name) {
        scene::Log({static_cast<std::uint8_t>(*name)});
    }
    test::Rng& rng = scene::Current().rng;
    if (rng.Chance(1, 4)) {
        Raise(1 + static_cast<int>(rng.Below(6)));
    }
    const std::int32_t w = 1 + static_cast<std::int32_t>(rng.Below(8));
    const std::int32_t h = 1 + static_cast<std::int32_t>(rng.Below(8));
    S3RE_CALL(0x005a4d20, thirdparty::CBmp_Create)(reinterpret_cast<s3re::thirdparty::CBmp*>(static_cast<std::uintptr_t>(bmp)), nullptr, w,
                                                   h, 32, 0);  // CBmp::Create
    for (std::int32_t y = 0; y < h; ++y) {
        rng.Fill(reinterpret_cast<thirdparty::CBmp*>(static_cast<std::uintptr_t>(bmp))->lines[y],
                 static_cast<std::size_t>(w) * 4);
    }
    return 0;
}
Dword __fastcall FakeGetSurface(std::uintptr_t self, void*) {
    scene::Log({0x41df30u, static_cast<Dword>(self - Addr(g_dialog))});
    return scene::SceneAt(kSurface);
}
Dword __fastcall FakeLock(std::uintptr_t self, void*, Dword rect, Dword desc, Dword flags) {
    scene::Log({0x5bf050u, scene::Norm(static_cast<Dword>(self)), rect, flags});
    test::Rng& rng = scene::Current().rng;
    const Dword w = rng.Below(10), h = rng.Below(10);
    auto* const d = reinterpret_cast<ddraw::SurfaceDesc*>(static_cast<std::uintptr_t>(desc));
    d->width = w;
    d->height = h;
    d->pitch = static_cast<std::int32_t>(2 * w + rng.Below(4));
    d->surface = reinterpret_cast<void*>(static_cast<std::uintptr_t>(scene::SceneAt(kPixels)));
    d->pixel_format.red_mask = rng.Chance(1, 2) ? kRedMask565 : 0x7c00;
    return 0;
}
Dword __fastcall FakeCheckResult(std::uintptr_t self, void*, Dword hr, Dword text) {
    scene::Log({0x5bf2e0u, scene::Norm(static_cast<Dword>(self)), hr, text});
    test::Rng& rng = scene::Current().rng;
    if (g_throwCheck != 0 && rng.Chance(1, 2)) {
        Raise(1 + static_cast<int>(rng.Below(6)));
    }
    return rng.Chance(1, 2) ? static_cast<Dword>(ddraw::kSurfaceLost) : hr;
}

struct DialogState {
    Dword pairA, pairB;
    std::vector<std::uint8_t> text;
    Dword textLen;
    bool textBuffer;
};

DialogState Snapshot() {
    DialogState s;
    const auto* const dialog = reinterpret_cast<const CLobbyDialog*>(g_dialog);
    s.pairA = dialog->banner_image.id;
    s.pairB = dialog->banner_image.second;
    const String* text = &dialog->banner_image.name;
    s.textLen = text->len;
    s.textBuffer = text->ptr != nullptr;
    if (text->ptr != nullptr) {
        s.text.assign(text->ptr, text->ptr + text->len);
    }
    return s;
}

int Compare(test::Context& ctx, LoadBannerFn ours, int cases) {
    test::ScopedJump j1(fn::kMakeBmpFromFile, reinterpret_cast<const void*>(&FakeMakeBmp));
    test::ScopedJump j2(fn::kGetSurface, reinterpret_cast<const void*>(&FakeGetSurface));
    test::ScopedJump j3(fn::kSurfaceLock, reinterpret_cast<const void*>(&FakeLock));
    test::ScopedJump j4(fn::kCheckResult, reinterpret_cast<const void*>(&FakeCheckResult));
    scene::ComSlot(0x80, 1);
    static std::uint8_t initial[scene::kSceneBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(initial, sizeof(initial));
        const scene::FakeCom com;
        std::memcpy(initial + kDdSurfaceObject, &com, sizeof(com));
        const Dword comAddress = scene::Address(scene::Current().scene + kDdSurfaceObject);
        std::memcpy(initial + kSurface + offsetof(framework::CSimpleSurface, surface), &comAddress, 4);
        fill.Fill(g_dialogInitial, sizeof(g_dialogInitial));
        // The pair's string: empty, or a heap-less text in the dialog buffer.
        auto* const text = &reinterpret_cast<CLobbyDialog*>(g_dialogInitial)->banner_image.name;
        text->ptr = nullptr;
        text->len = 0;
        text->res = 0;
        g_throwCheck = fill.Chance(1, 4) ? 1 : 0;
        scene::RunOptions options;
        options.seed = fill.Next64();
        DialogState states[2];
        const auto run = [&](LoadBannerFn f, DialogState* out) {
            std::memcpy(g_dialog, g_dialogInitial, sizeof(g_dialog));
            scene::Result result = scene::Run(initial, options, [&] {
                f(reinterpret_cast<CLobbyDialog*>(g_dialog), nullptr);
                return 0u;
            });
            *out = Snapshot();
            return result;
        };
        const scene::Result a = run(Original_CLobbyDialog_LoadBanner, &states[0]);
        const scene::Result b = run(ours, &states[1]);
        bool same = scene::Same(ctx, a, b, 0, "LoadBanner", i);
        same &= S3RE_EXPECT_EQ(states[0].pairA, states[1].pairA);
        same &= S3RE_EXPECT_EQ(states[0].pairB, states[1].pairB);
        same &= S3RE_EXPECT_EQ(states[0].textLen, states[1].textLen);
        same &= S3RE_EXPECT(states[0].textBuffer == states[1].textBuffer && states[0].text == states[1].text);
        if (!same) {
            ++failures;
        }
    }
    return failures;
}

// Wrong: the pair's first dword is not reset.
void __fastcall WrongLoadBanner(std::uintptr_t self, void* edx) {
    auto* const dialog = reinterpret_cast<CLobbyDialog*>(self);
    const Dword a = dialog->banner_image.id;
    CLobbyDialog_LoadBanner(dialog, edx);
    dialog->banner_image.id = a;
}

}  // namespace

S3RE_TEST(LobbyLoadBanner_MatchOriginal) { S3RE_EXPECT_EQ(Compare(ctx, &CLobbyDialog_LoadBanner, 1500), 0); }

S3RE_TEST(LobbyLoadBanner_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, reinterpret_cast<LoadBannerFn>(&WrongLoadBanner), 400) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
