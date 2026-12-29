// A colour table of the landscape drawing code (Volker\landscape.cpp).
//
// Landscape::FindOrAddColour (0x0054c940): ECX is the CLandscapeSurface
//   (its caller 0x54bec0 is called by CDrawer::InitSurfaces); its dword +0xa0
//   points at its table of uint16 colours (new(0x202) in the constructor
//   0x54bd30), slots 1..255 used (slot 0 never). (colour): 0 for colour 0
//   (only the low 16 bits of the argument count). Otherwise the first slot
//   1..255 holding the colour; if there is none, the colour is put into the
//   first empty (0) slot 1..255, or, when the table is full,
//   DebugLog("Error ! zu viele Farben" = too many colours) and it
//   overwrites slot 255. EAX = the slot. (The original's searches also read
//   slot 256, without effect.) thiscall, ret 4.

#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "msvc6/virtual_class.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using framework::CLandscapeSurface;

namespace {

constexpr std::uint32_t kSlots = 256;  // colours in the landscape colour table
constexpr std::uint32_t kLastSlot = kSlots - 1;

std::uint16_t* ColourTable(CLandscapeSurface* self) {
    return static_cast<std::uint16_t*>(self->colours);
}

}  // namespace

// Purpose: Builds a palette for drawing the landscape: returns the palette slot of a colour, adding the
// colour if it isn't in the palette yet (at most 255 colours).
std::uint32_t __fastcall Landscape_FindOrAddColour(CLandscapeSurface* self, void*, std::uint32_t colour) {
    const auto wanted = static_cast<std::uint16_t>(colour);
    if (wanted == 0) {
        return 0;
    }
    std::uint16_t* table = ColourTable(self);
    for (std::uint32_t slot = 1; slot < kSlots; ++slot) {
        if (table[slot] == wanted) {
            return slot;
        }
    }
    std::uint32_t slot = 1;
    while (slot < kSlots && table[slot] != 0) {
        ++slot;
    }
    if (slot == kSlots) {
        GameDebugLog(texts::kTooManyColours);
        slot = kLastSlot;  // the table is full: the last slot is overwritten
    }
    ColourTable(self)[slot] = wanted;
    return slot;
}

using FindOrAddColourFn = decltype(&Landscape_FindOrAddColour);
S3RE_HOOK(0x0054c940, Landscape_FindOrAddColour, FindOrAddColourFn, Original_Landscape_FindOrAddColour,
          Landscape_FindOrAddColour);

}  // namespace s3re::game
