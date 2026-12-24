// Tests of frame_drawer.cpp (CDrawer::DrawFrame 0x4b26c0).
//
// One world buffer holds the drawer, the draw data, a pixel buffer, fake
// animation blocks, texts and a fake draw surface; it is restored before
// each run, so pointers into it are the same for the original and ours.
// Every callee except the game's std::string members, Point16, IsValid and
// memmove is a recording stub (DrawTextF, which is cdecl, through a jump to
// a recorder); pointers into the stack are recorded as a marker, the texts,
// rects, positions and images they point at by contents. Random draw data:
// cells (lights, terrains, objects, the fog's seen objects, settlers),
// extra sprites, queue chains, the minimap, the view, the label and
// caption fields; random screen globals. Compared: the world buffer, the
// globals the frame writes (minimap slice counters, hit-area counts,
// g_revealMap) and the call logs.

#include "game/globals.h"
#include "game/graphics/draw_data_layout.h"
#include "game/graphics/drawer_layout.h"
#include "game/graphics/text_surface.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace s3re::game {

std::uint32_t __fastcall CDrawer_DrawFrame(CDrawer* self, void* edx, DrawDataView* data, std::uint32_t fullRedraw);
using DrawFrameFn = decltype(&CDrawer_DrawFrame);
extern DrawFrameFn Original_CDrawer_DrawFrame;

namespace {

constexpr std::size_t kDrawerAt = 0;
constexpr std::size_t kDataAt = 0x60000;  // raw-ok: test buffer layout
constexpr std::size_t kPixelsAt = 0x130000;  // raw-ok: test buffer layout
constexpr std::size_t kAnimsAt = 0x250000;  // raw-ok: test buffer layout
constexpr std::size_t kTextsAt = 0x251000;  // raw-ok: test buffer layout
constexpr std::size_t kSurfaceAt = 0x252000;  // raw-ok: test buffer layout
constexpr std::size_t kWorldBytes = 0x253000;  // raw-ok: test buffer layout
constexpr std::uint32_t kStackMarker = 0x5ac0000u;

struct Recorder {
    std::vector<std::uint32_t> log;
    std::uintptr_t stackLow = 0, stackHigh = 0;
    std::uint8_t* world = nullptr;
    test::Rng rng{0};
};
Recorder* g_rec = nullptr;

bool OnStack(std::uint32_t v) {
    return v >= g_rec->stackLow && v < g_rec->stackHigh;
}
std::uint32_t Value(std::uint32_t v) {
    return OnStack(v) ? kStackMarker : v;
}
void Put(std::uint32_t v) {
    g_rec->log.push_back(v);
}
void PutBytes(std::uint32_t address, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        Put(*reinterpret_cast<const std::uint8_t*>(address + i));
    }
}
void PutText(const char* address) {
    if (address == 0) {
        Put(0);
        return;
    }
    const char* s = address;
    for (; *s != 0; ++s) {
        Put(static_cast<std::uint8_t>(*s));
    }
    Put(0x7e47);
}

// The DrawTextF recorder (cdecl, variadic).
TextRect* __cdecl FakeDrawTextF(void* self, TextRect* result, std::int32_t font, const TextRect* rect,
                                std::uint32_t flags, const char* format, ...) {
    Put(0xd7f);
    Put(Value(reinterpret_cast<std::uint32_t>(self)));
    Put(static_cast<std::uint32_t>(font));
    PutBytes(reinterpret_cast<std::uint32_t>(rect), sizeof(TextRect));
    Put(flags);
    PutText(format);
    if (flags == 0 && format != nullptr && std::strncmp(format, "FMT", 3) == 0) {  // only the caption passes values
        va_list args;
        va_start(args, format);
        for (int i = 0; i < 3; ++i) {
            Put(va_arg(args, std::uint32_t));
        }
        va_end(args);
    }
    return result;
}

std::int32_t __stdcall FakeUnlock(void* iface, void* rect) {
    Put(0x0dd);
    Put(reinterpret_cast<std::uint32_t>(iface));
    Put(reinterpret_cast<std::uint32_t>(rect));
    return g_rec->rng.Chance(1, 5) ? static_cast<std::int32_t>(0x887601c2) : 0;
}

void* const* FakeIfaceVtable() {
    static void* vtable[40] = {};
    vtable[0x80 / 4] = reinterpret_cast<void*>(&FakeUnlock);
    return vtable;
}

struct Fixture {
    std::vector<std::uint8_t> start = std::vector<std::uint8_t>(kWorldBytes);
    std::uint32_t full = 0;
    std::uint32_t globals[16] = {};
};

// The globals the test sets and the frame writes.
struct SavedGlobals {
    std::int32_t values[24];
    std::int32_t slices[64];
};

void SetGlobals(test::Rng& rng, std::uint32_t* g) {
    g[0] = static_cast<std::uint32_t>(rng.Range(136, 216));    // sidebar
    g[1] = static_cast<std::uint32_t>(rng.Range(20, 129));     // minimap width
    g[2] = static_cast<std::uint32_t>(rng.Range(0, 40));       // minimap x (minimapLeft)
    g[3] = static_cast<std::uint32_t>(rng.Range(0, 40));       // minimap y (minimapTop)
    g[4] = static_cast<std::uint32_t>(rng.Range(100, 230));    // minimapBottom
    g[5] = static_cast<std::uint32_t>(rng.Range(400, 640));    // screen width
    g[6] = static_cast<std::uint32_t>(rng.Range(300, 480));    // screen height
    g[7] = static_cast<std::uint32_t>(rng.Range(640, 800));    // display width
    g[8] = static_cast<std::uint32_t>(rng.Range(480, 600));    // display height
    g[9] = static_cast<std::uint32_t>(rng.Range(1, 3));        // display mode
    g[10] = rng.Chance(1, 2) ? 0 : 1;                          // drag active
    g[11] = static_cast<std::uint32_t>(rng.Range(0, 640));     // drag start x
    g[12] = static_cast<std::uint32_t>(rng.Range(0, 450));     // drag start y
    g[13] = rng.Chance(1, 2) ? 0 : 1;                          // play time shown
    g[14] = static_cast<std::uint32_t>(rng.Chance(1, 2) ? -1 : rng.Range(0, 3));  // outcome
    g[15] = rng.Next32();                                      // game tick
}

void ApplyGlobals(const std::uint32_t* g, test::Rng& rng) {
    g_sidebarWidth = static_cast<std::int32_t>(g[0]);
    g_minimapWidth = static_cast<std::int32_t>(g[1]);
    g_minimapLeft = static_cast<std::int32_t>(g[2]);
    g_minimapTop = static_cast<std::int32_t>(g[3]);
    g_minimapBottom = static_cast<std::int32_t>(g[4]);
    g_screenWidth = g[5];
    g_screenHeight = g[6];
    g_displayWidth = static_cast<std::int32_t>(g[7]);
    g_displayHeight = static_cast<std::int32_t>(g[8]);
    g_displayMode = static_cast<std::int32_t>(g[9]);
    g_dragSelecting = static_cast<std::int32_t>(g[10]);
    g_dragStartX = static_cast<std::int32_t>(g[11]);
    g_dragStartY = static_cast<std::int32_t>(g[12]);
    g_lastMouseX = static_cast<std::int32_t>(g[11] ^ 0x55) % 640;
    g_lastMouseY = static_cast<std::int32_t>(g[12] ^ 0x33) % 450;
    g_victoryProtectActive = static_cast<std::uint8_t>(g[13]);
    g_gameOutcome = static_cast<std::int32_t>(g[14]);
    g_gameTick = g[15];
    g_layout730f20 = 437;
    g_layout7dfd58 = 0;
    g_hitAreaDrawCount = 5;
    g_hitAreaReadCount = 7;
    g_hitAreaReadHalf = 0;
    g_revealMap = 0;
    for (std::size_t i = 0; i < 64; ++i) {
        g_minimapSliceDirty[i] = static_cast<std::int32_t>(g[15] >> (i % 31)) & 3;
    }
    (void)rng;
}

void FillWorld(test::Rng& rng, Fixture& fx) {
    std::uint8_t* w = fx.start.data();
    rng.Fill(w, kWorldBytes);
    const auto base = reinterpret_cast<std::uint32_t>(w);  // (fixed up per run: see Relocate)
    (void)base;
    auto* drawer = reinterpret_cast<CDrawer*>(w + kDrawerAt);
    auto* data = reinterpret_cast<DrawDataView*>(w + kDataAt);
    data->visible_columns = rng.Range(10, 30);
    data->visible_rows = rng.Chance(1, 2) ? rng.Range(11, 30) : rng.Range(41, 70);
    data->map_size = static_cast<std::uint32_t>(rng.Range(64, 384));
    data->origin_column = rng.Range(-20, 200);
    data->origin_row = rng.Range(-20, 200);
    data->view_x = rng.Range(-500, 500);
    data->view_y = rng.Range(-500, 500);
    data->scroll_add_y = rng.Range(-50, 50);
    data->redraw_minimap = rng.Chance(1, 3) ? 1 : 0;
    drawer->minimap_copied = rng.Chance(1, 3) ? 1 : 0;
    drawer->unk0f0 = rng.Range(0, 3);
    data->cursor = rng.Range(0, 3);
    drawer->unk05f6b4 = rng.Range(0, 2);
    data->sound_volume = static_cast<std::uint32_t>(rng.Range(0, 2));
    data->caption_text = rng.Chance(1, 3) ? -1 : rng.Range(0, 7);
    data->caption_format = rng.Chance(1, 2) ? 0 : 1;
    data->label_text = rng.Chance(1, 3) ? -1 : rng.Range(0, 3);
    data->label_shown = rng.Chance(1, 2) ? 0 : 1;
    data->label_x = rng.Range(0, 800);
    data->label_y = rng.Range(0, 600);
    drawer->label_text = rng.Range(0, 3);
    drawer->surface_descriptor.pitch = 2 * rng.Range(800, 900);
    drawer->panel.left = rng.Range(0, 100);
    drawer->panel.top = rng.Range(0, 100);
    drawer->panel.right = drawer->panel.left + rng.Range(0, 100);
    drawer->panel.bottom = drawer->panel.top + rng.Range(0, 100);
    for (std::int32_t i = 0; i < 8; ++i) {
        drawer->unk05f694[i] = rng.Range(-5, 40);
    }
    for (auto& cell_column : data->cells) {
        for (DrawCell& cell : cell_column) {
            cell.lift = static_cast<std::uint8_t>(rng.Below(40));
            cell.terrain = static_cast<std::uint8_t>(rng.Chance(1, 2) ? rng.Below(16) : rng.Next32());
            cell.object = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0 : (rng.Chance(1, 2) ? 0xf8 + rng.Below(6) : rng.Next32()));
            cell.direction = static_cast<std::uint8_t>(rng.Next32());
            cell.marker = static_cast<std::uint8_t>(rng.Next32());
            cell.pile_or_building = static_cast<std::uint16_t>(rng.Chance(1, 2) ? 0 : rng.Next32());
            cell.seen_object = static_cast<std::uint16_t>(rng.Next32());
            cell.settler = static_cast<std::uint16_t>(rng.Chance(1, 2) ? 0 : rng.Next32());
        }
    }
    data->extra_count = rng.Below(12);
    for (std::uint32_t i = 0; i < kDrawExtraSprites; ++i) {
        DrawExtraSprite& e = data->extras[i];
        e.animation = rng.Chance(1, 5) ? 0xffffffffu : rng.Below(8);
        e.frame = rng.Range(-2, 10);
        e.colour = rng.Chance(1, 2) ? 0xff : rng.Below(20);
        e.param = rng.Range(0, 255);
        e.sound = rng.Chance(1, 2) ? 0xffffffffu : rng.Below(100);
    }
    for (std::uint32_t row = 0; row < kDrawRows; ++row) {
        drawer->shadows.counts[row] = static_cast<std::int32_t>(rng.Below(3));
        drawer->sprites.counts[row] = static_cast<std::int32_t>(rng.Below(3));
    }
    for (auto& r : drawer->shadows.records) {
        r.next = rng.Below(4000);
    }
    for (auto& r : drawer->sprites.records) {
        r.next = rng.Below(8000);
        r.colour_layer = rng.Chance(1, 2) ? 0 : rng.Below(4000);
        r.sprite.image = rng.Chance(1, 6) ? 0 : r.sprite.image;
    }
    // Animation blocks: count byte +7, offsets from +8.
    for (std::size_t a = 0; a < 8; ++a) {
        std::uint8_t* block = w + kAnimsAt + 0x100 * a;
        block[7] = static_cast<std::uint8_t>(rng.Below(40));
    }
    // Texts (text id -> kTextsAt + 0x40 * (id % 4)); id 1 is a format.
    for (std::size_t t = 0; t < 4; ++t) {
        char* text = reinterpret_cast<char*>(w + kTextsAt + 0x40 * t);
        const char* src = t == 1 ? "FMT %d %d %d" : (t == 2 ? "" : "Caption text");
        std::memcpy(text, src, std::strlen(src) + 1);
        text[0] = t == 3 ? 'L' : text[0];
    }
    fx.full = rng.Chance(1, 4) ? 1 : 0;
    SetGlobals(rng, fx.globals);
}

// Pointers inside the world for this buffer.
void Relocate(std::uint8_t* w) {
    const auto base = reinterpret_cast<std::uint32_t>(w);
    auto* drawer = reinterpret_cast<CDrawer*>(w + kDrawerAt);
    auto* data = reinterpret_cast<DrawDataView*>(w + kDataAt);
    drawer->surface_descriptor.surface = reinterpret_cast<void*>(w + kPixelsAt + 0x8000);
    drawer->draw_surface = reinterpret_cast<framework::CSimpleSurface*>(w + kSurfaceAt);
    *reinterpret_cast<std::uint32_t*>(w + kSurfaceAt + 8) = base + kSurfaceAt + 0x40;
    *reinterpret_cast<void* const**>(w + kSurfaceAt + 0x40) = FakeIfaceVtable();
    drawer->text_surface = reinterpret_cast<CTextSurface*>(w + kSurfaceAt + 0x80);
    drawer->graphics = reinterpret_cast<gfx::CGraphicsData*>(w + kSurfaceAt + 0xc0);
    drawer->sound = reinterpret_cast<sound::CSoundData*>(w + kSurfaceAt + 0x100);
    drawer->surface_5f6cc = reinterpret_cast<framework::CLandscapeSurface*>(w + kSurfaceAt + 0x140);
    drawer->draw_thread = reinterpret_cast<gfx::CDrawThread*>(w + kSurfaceAt + 0x180);
    data->minimap = reinterpret_cast<const std::uint16_t*>(w + kPixelsAt + 0xc0000);
}

struct Outcome {
    std::vector<std::uint8_t> world;
    std::vector<std::uint32_t> log;
    std::vector<test::StubCall> calls;
    std::uint32_t eax = 0;
    std::int32_t globals[70] = {};
};

Outcome RunFrame(DrawFrameFn fn, const Fixture& fx, std::vector<std::uint8_t>& world, std::uint64_t seed) {
    Outcome out;
    std::memcpy(world.data(), fx.start.data(), kWorldBytes);
    Relocate(world.data());
    std::uint8_t* const w = world.data();
    test::Rng grng(seed);
    ApplyGlobals(fx.globals, grng);
    Recorder rec;
    rec.rng = test::Rng(seed ^ 0xabc);
    rec.world = w;
    ULONG_PTR low = 0, high = 0;
    GetCurrentThreadStackLimits(&low, &high);
    rec.stackLow = low;
    rec.stackHigh = high;
    g_rec = &rec;
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(w));
        test::Rng& r = rec.rng;
        auto value = [&](CGameData*, std::uint32_t, const std::uint32_t*) { return r.Next32(); };
        auto zero = [](CGameData*, std::uint32_t, const std::uint32_t*) { return 0u; };
        const auto base = reinterpret_cast<std::uint32_t>(w);
        auto animation = [&r, base](CGameData*, std::uint32_t, const std::uint32_t* a) {
            *reinterpret_cast<std::uint32_t*>(a[0]) = base + kAnimsAt + 0x100 * (a[1] % 8);
            return a[0];
        };
        auto image = [&r](CGameData*, std::uint32_t, const std::uint32_t* a) {
            *reinterpret_cast<std::uint32_t*>(a[0]) = r.Next32();
            return a[0];
        };
        auto text = [base](CGameData*, std::uint32_t, const std::uint32_t* a) {
            if (a[0] % 8 == 6) {
                return 0u;  // no text
            }
            return a[0] > 0x10000 ? base + kTextsAt : base + kTextsAt + 0x40 * (a[0] % 4);  // noqa-style: an address range
        };
        auto drawn = [](CGameData*, std::uint32_t self, const std::uint32_t* a) {
            // self: the image local; a[1]: the position; a[2]: the clip.
            (void)self;
            Put(0xd2a3);
            PutBytes(a[1], 4);
            PutBytes(a[2], 16);
            return 0u;
        };
        auto drawText = [](CGameData*, std::uint32_t, const std::uint32_t* a) {
            Put(0xd7e);
            PutBytes(a[2], 16);
            const auto* s = reinterpret_cast<const std::uint32_t*>(a[4]);
            PutText(reinterpret_cast<const char*>(s[1]));
            Put(s[2]);
            return a[0];
        };
        stubs.Install<0, 0x0042c810>(value);
        stubs.Install<1, 0x004c7490>([&r](CGameData*, std::uint32_t, const std::uint32_t*) {
            return r.Chance(1, 12) ? 0x101u : 0x100u;
        });
        stubs.Install<1, 0x0054cbd0>(value);
        stubs.Install<0, 0x0054c9d0>(value);
        const std::int32_t pitch = 2 * static_cast<std::int32_t>(800 + fx.globals[15] % 100);
        const std::uint32_t pixels = base + kPixelsAt + 0x8000;
        stubs.Install<3, 0x005bf050>([pitch, pixels](CGameData*, std::uint32_t, const std::uint32_t* a) {
            PutBytes(a[1], 0x6c);
            std::memcpy(reinterpret_cast<std::uint8_t*>(a[1]) + 0x10, &pitch, 4);
            std::memcpy(reinterpret_cast<std::uint8_t*>(a[1]) + 0x24, &pixels, 4);
            return 0u;
        });
        stubs.Install<1, 0x005ff9f0>(value);
        stubs.Install<1, 0x004d82b0>(value);
        stubs.Install<1, 0x004d8400>(value);
        stubs.Install<4, 0x004d65e0>(value);
        stubs.Install<4, 0x004d6740>(value);
        stubs.Install<2, 0x005faaa0>(text);
        stubs.Install<5, 0x004a8090>(drawText);
        stubs.Install<1, 0x0042cb60>(value);
        stubs.Install<1, 0x004b4d00>(value);
        stubs.Install<2, 0x005faaf0>(animation);
        stubs.Install<2, 0x005fab50>(image);
        stubs.Install<2, 0x005fac10>(value);
        stubs.Install<2, 0x005fc5a0>(image);
        stubs.Install<5, 0x004d7e10>(value);
        stubs.Install<5, 0x004d8170>(value);
        stubs.Install<6, 0x004d8050>(value);
        // The landscape object queue (called for every cell) puts entries into the queues (counts of
        // two rows; the record chains are random), so the queue drawing runs.
        auto* const drawerAt = reinterpret_cast<CDrawer*>(w + kDrawerAt);
        stubs.Install<6, 0x004d3050>([&r, drawerAt](CGameData*, std::uint32_t, const std::uint32_t*) {
            drawerAt->shadows.counts[r.Below(250)] = static_cast<std::int32_t>(1 + r.Below(3));
            drawerAt->sprites.counts[r.Below(250)] = static_cast<std::int32_t>(1 + r.Below(3));
            return 0u;
        });
        stubs.Install<5, 0x004d5a50>(zero);
        stubs.Install<5, 0x004a9960>(zero);
        stubs.Install<5, 0x004c85a0>(zero);
        stubs.Install<0, 0x005ff4d0>([&r](CGameData*, std::uint32_t, const std::uint32_t*) {
            return r.Chance(1, 2) ? 1u : 0u;
        });
        stubs.Install<2, 0x005ff4f0>(value);
        stubs.Install<3, 0x005c2fc0>(value);
        stubs.Install<5, 0x005fcdc0>(drawn);
        stubs.Install<4, 0x005fc5f0>(drawn);
        stubs.Install<5, 0x005fadb0>(drawn);
        stubs.Install<1, 0x004c7730>(value);
        stubs.Install<0, 0x0042cd70>(value);
        stubs.Install<2, 0x005bf2e0>([](CGameData*, std::uint32_t, const std::uint32_t* a) { return a[0]; });
        test::ScopedJump drawTextF(0x004a87d0, reinterpret_cast<const void*>(&FakeDrawTextF));
        out.eax = fn(reinterpret_cast<CDrawer*>(w + kDrawerAt), nullptr, reinterpret_cast<DrawDataView*>(w + kDataAt),
                     fx.full);
        out.calls = stubs.Take();
    }
    g_rec = nullptr;
    for (test::StubCall& call : out.calls) {
        const auto absolute = static_cast<std::uint32_t>(call.self + reinterpret_cast<std::uint32_t>(w));
        if (absolute >= rec.stackLow && absolute < rec.stackHigh) {
            call.self = kStackMarker;
        }
        for (std::uint32_t& a : call.args) {
            if (a >= rec.stackLow && a < rec.stackHigh) {
                a = kStackMarker;
            }
        }
    }
    out.log = rec.log;
    out.world = world;
    std::int32_t* g = out.globals;
    g[0] = g_hitAreaDrawCount;
    g[1] = g_hitAreaReadCount;
    g[2] = g_hitAreaReadHalf;
    g[3] = g_revealMap;
    for (std::size_t i = 0; i < 64; ++i) {
        g[4 + i] = g_minimapSliceDirty[i];
    }
    return out;
}

struct GlobalsBackup {
    std::uint8_t bytes[0x80];
    std::int32_t slices[64];
    std::uint32_t screenW, screenH, tick;
    std::int32_t values[20];
    std::uint8_t protect;

    void Save() {
        std::memcpy(slices, &g_minimapSliceDirty, sizeof(slices));
        screenW = g_screenWidth;
        screenH = g_screenHeight;
        tick = g_gameTick;
        protect = g_victoryProtectActive;
        const std::int32_t v[] = {g_sidebarWidth, g_minimapWidth, g_minimapLeft, g_minimapTop, g_minimapBottom,
                                  g_displayWidth, g_displayHeight, g_displayMode, g_dragSelecting, g_dragStartX,
                                  g_dragStartY, g_lastMouseX, g_lastMouseY, g_gameOutcome, g_layout730f20,
                                  g_layout7dfd58, g_hitAreaDrawCount, g_hitAreaReadCount, g_hitAreaReadHalf,
                                  g_revealMap};
        std::memcpy(values, v, sizeof(values));
    }
    void Restore() const {
        std::memcpy(&g_minimapSliceDirty, slices, sizeof(slices));
        g_screenWidth = screenW;
        g_screenHeight = screenH;
        g_gameTick = tick;
        g_victoryProtectActive = protect;
        g_sidebarWidth = values[0];
        g_minimapWidth = values[1];
        g_minimapLeft = values[2];
        g_minimapTop = values[3];
        g_minimapBottom = values[4];
        g_displayWidth = values[5];
        g_displayHeight = values[6];
        g_displayMode = values[7];
        g_dragSelecting = values[8];
        g_dragStartX = values[9];
        g_dragStartY = values[10];
        g_lastMouseX = values[11];
        g_lastMouseY = values[12];
        g_gameOutcome = values[13];
        g_layout730f20 = values[14];
        g_layout7dfd58 = values[15];
        g_hitAreaDrawCount = values[16];
        g_hitAreaReadCount = values[17];
        g_hitAreaReadHalf = values[18];
        g_revealMap = values[19];
    }
};

void CompareFrames(test::Context& ctx, DrawFrameFn candidate, int cases) {
    GlobalsBackup backup;
    backup.Save();
    auto fx = std::make_unique<Fixture>();
    std::vector<std::uint8_t> world(kWorldBytes);
    for (int n = 0; n < cases; ++n) {
        FillWorld(ctx.rng(), *fx);
        const std::uint64_t seed = ctx.rng().Next64();
        const Outcome a = RunFrame(Original_CDrawer_DrawFrame, *fx, world, seed);
        const Outcome b = RunFrame(candidate, *fx, world, seed);
        bool same = S3RE_EXPECT(a.world == b.world);
        same &= S3RE_EXPECT(a.log == b.log);
        if (a.log != b.log) {
            std::size_t i = 0;
            while (i < a.log.size() && i < b.log.size() && a.log[i] == b.log[i]) {
                ++i;
            }
            std::size_t from = i > 6 ? i - 6 : 0;
            for (std::size_t k = from; k < i + 6; ++k) {
                ctx.Fail(__FILE__, __LINE__, "  log[%zu]: %#x / %#x", k, k < a.log.size() ? a.log[k] : 0xdead,
                         k < b.log.size() ? b.log[k] : 0xdead);
            }
        }
        same &= S3RE_EXPECT(a.calls.size() == b.calls.size());
        if (same) {
            for (std::size_t i = 0; i < a.calls.size(); ++i) {
                if (!(a.calls[i] == b.calls[i])) {
                    ctx.Fail(__FILE__, __LINE__, "  call %zu: callee %#x vs %#x", i,
                             static_cast<unsigned>(a.calls[i].callee), static_cast<unsigned>(b.calls[i].callee));
                    same = false;
                    break;
                }
            }
        }
        same &= S3RE_EXPECT_MEM_EQ(a.globals, b.globals, sizeof(a.globals));
        if (!same) {
            int shown = 0;
            for (std::size_t i = 0; i < a.world.size() && i < b.world.size() && shown < 12; i += 4) {
                std::uint32_t va, vb;
                std::memcpy(&va, &a.world[i], 4);
                std::memcpy(&vb, &b.world[i], 4);
                if (va != vb) {
                    ctx.Fail(__FILE__, __LINE__, "  world +%#zx: original %#x, ours %#x", i, va, vb);
                    ++shown;
                }
            }
            ctx.Fail(__FILE__, __LINE__, "  case %d (full %u)", n, fx->full);
            break;
        }
    }
    backup.Restore();
}

// Wrong: one more pixel changed when a selection is shown.
std::uint32_t __fastcall WrongDrawFrame(CDrawer* self, void* edx, DrawDataView* data, std::uint32_t fullRedraw) {
    const std::int32_t active = g_dragSelecting;
    const std::uint32_t eax = CDrawer_DrawFrame(self, edx, data, fullRedraw);
    if (active != 0) {
        static_cast<std::uint16_t*>(self->surface_descriptor.surface)[0] ^= 1;
    }
    return eax;
}

}  // namespace

S3RE_TEST(CDrawer_DrawFrame_MatchesOriginal) {
    CompareFrames(ctx, &CDrawer_DrawFrame, 300);
}
S3RE_TEST(CDrawer_DrawFrame_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareFrames(probe, &WrongDrawFrame, 20);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game
