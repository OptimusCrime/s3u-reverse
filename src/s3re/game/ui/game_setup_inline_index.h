#pragma once

// The index check of the Watcom pointer vector as the game setup dialog's
// handlers have it inlined (CGameSetupDialog::OnPlayersPerTeamChanged
// 0x487d50, OnGameTypeButton 0x4871f0): it behaves like
// PtrVector::IndexCheck 0x428ee0 (watcom/ptr_vector.h) but grows an empty
// vector with one of two resize functions, and when that fails uses index 0
// without the "length changed" call.

#include "game/call.h"
#include "game/tables.h"
#include "game/ui/dialog_construct_kit.h"
#include "watcom/ptr_vector.h"
#include "watcom/error_hook.h"

#include <cstdint>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
}  // namespace s3re::game

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
std::uint32_t __fastcall PtrVector_Resize(PtrVector* self, void*, std::uint32_t n);
std::uint32_t __fastcall PtrVector_ResizeClampLength(PtrVector* self, void*, std::uint32_t n);
}  // namespace s3re::watcom

namespace s3re::game::ui::setup {

S3RE_CODE_CONSTANT std::uintptr_t kResize = S3RE_CODE(0x00429a00, PtrVector_Resize);        // watcom::PtrVector::resize
S3RE_CODE_CONSTANT std::uintptr_t kResizeClamp = S3RE_CODE(0x00437fe0, PtrVector_ResizeClampLength);   // watcom::PtrVector::resize_437fe0
S3RE_CODE_CONSTANT std::uintptr_t kVectorError = S3RE_CODE(0x0059f200, NoOp);   // NoOp (the library's error hook)

// resize_437fe0 (clamps the length itself) or resize followed by an
// inline clamp of the length.
enum class Grow { kResizeClamp, kResize };

inline std::uint32_t InlineIndex(watcom::PtrVector* v, std::int32_t index, Grow grow) {
    using dialog::CallThis;
    const std::int32_t last = static_cast<std::int32_t>(v->length) - 1;
    if (index >= 0 && index <= last) {
        return static_cast<std::uint32_t>(index);
    }
    if (v->length != 0) {
        watcom::ErrorHook(v);
        return index < 0 ? 0 : static_cast<std::uint32_t>(last);
    }
    watcom::ErrorHook(v);
    watcom::ErrorHook(v);
    if (v->capacity == 0) {
        if (grow == Grow::kResizeClamp) {
            if (S3RE_CALL(kResizeClamp, watcom::PtrVector_ResizeClampLength)(v, nullptr, 1u) == 0) {
                return 0;
            }
        } else {
            if (S3RE_CALL(kResize, watcom::PtrVector_Resize)(v, nullptr, 1u) == 0) {
                return 0;
            }
            if (v->length > 1) {
                v->length = 1;
            }
        }
    }
    watcom::VectorAt(*v).LengthChanged(0);
    v->length = 1;
    return 0;
}

inline std::uint32_t& InlineAt(watcom::PtrVector* v, std::int32_t index, Grow grow) {
    const std::uint32_t i = InlineIndex(v, index, grow);
    return v->Words()[i];
}

}  // namespace s3re::game::ui::setup
