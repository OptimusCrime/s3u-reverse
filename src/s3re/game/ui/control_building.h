#pragma once

// What the hooked constructors of CScreenGroup and the classes with a
// CScreenGroup part need.

#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "msvc6/virtual_class.h"

#include <cstdint>

namespace s3re::msvc6 {
S3RE_INSTANCE_VTABLE(kCScreenGroup, ::s3re::game::ui::CScreenGroup);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacement called here (S3RE_CALL, game/call.h).
void __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);  // ui/ui_static_text.cpp

// The rectangle of a member, passed to its constructor by address.
struct Place {
    PixelRect rect;
    operator const PixelRect*() const { return &rect; }
};

// The original builds string("") on its stack for a text without a caption.
inline constexpr msvc6::String kNoCaption{};

// The dialogs' layout is in units of 4 pixels (the original calls
// Lobby_ScaleBy4 0x44c450 or has it inlined).
constexpr PixelRect Scaled(std::int32_t left, std::int32_t top, std::int32_t right, std::int32_t bottom) {
    return PixelRect{left * 4, top * 4, right * 4, bottom * 4};
}

// string(text): a copy of a text for one expression.
class StringCopy {
public:
    explicit StringCopy(const msvc6::String* text) { string_.FromSubstrDefault(text, 0, msvc6::detail::Npos()); }
    ~StringCopy() noexcept(false) { framework::EraseAndFree(&string_); }
    StringCopy(const StringCopy&) = delete;
    StringCopy& operator=(const StringCopy&) = delete;
    const msvc6::String* get() const { return &string_; }

private:
    msvc6::String string_;
};

// string(text) for one expression, or an empty string for no text.
class TextCopy {
public:
    explicit TextCopy(const char* text) {
        if (text != nullptr) {
            framework::AssignThroughAssigns(&string_, text, 0);
        }
    }
    ~TextCopy() noexcept(false) { framework::EraseAndFree(&string_); }
    TextCopy(const TextCopy&) = delete;
    TextCopy& operator=(const TextCopy&) = delete;
    const msvc6::String* get() const { return &string_; }
    // The string for a by-value argument, which the callee destroys.
    msvc6::String Release() {
        const msvc6::String given = string_;
        msvc6::detail::Clear(&string_);
        return given;
    }

private:
    msvc6::String string_{};
};

// The string a callee returns by value: it builds it in out().
class StringResult {
public:
    StringResult() = default;
    ~StringResult() noexcept(false) { framework::EraseAndFree(&string_); }
    StringResult(const StringResult&) = delete;
    StringResult& operator=(const StringResult&) = delete;
    msvc6::String* out() { return &string_; }
    const msvc6::String* get() const { return &string_; }

private:
    msvc6::String string_{};
};

// label.SetText(text) with the game's by-value string argument.
inline void SetLabel(ui::CStaticText& label, const char* text) {
    TextCopy copy(text);
    S3RE_CALL(0x0041c810, CStaticText_SetText)(&label, nullptr, copy.Release());
}

// The allocator byte of an empty text that a constructor makes (an empty
// class, never read) is the low byte of the "most derived" argument, whose
// stack slot the original's compiler let it share: 1 in a complete object.
inline constexpr std::uint8_t kCompleteObjectAllocator = 1;

// Runs a hooked constructor whose class has such a text: the byte is stored
// here, also when an exception leaves the constructor after the text was
// built (and destroyed again: no buffer).
template <typename Object, typename Construct>
Object* WithAllocatorByte(Object* object, [[maybe_unused]] std::uint32_t mostDerived, Construct construct) {
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
    construct();
#else
    const auto storeAllocator = [&] { object->text.allocator = static_cast<std::uint8_t>(mostDerived); };
    framework::UndoOnUnwind(construct, [&] {
        if (object->text.ptr == nullptr) {
            storeAllocator();
        }
    });
    storeAllocator();
#endif
    return object;
}

// CScreenGroup's constructor stores its vtables only after it allocated the
// children vector; a C++ constructor does first. When the allocation throws,
// these words get back what they held before, as in the original's memory
// (injected-build machinery like msvc6::ConstructKeepingVtableWordOnThrow):
// the group part's own vtable, and of a group or screen also the
// displacement correction and, when another constructor built the element
// (mostDerived 0), the element's vtable.
enum class KeptWords { kGroupVtable, kAll };

template <typename Object, typename Construct>
Object* ConstructKeepingGroupWords([[maybe_unused]] Object* object, [[maybe_unused]] std::uint32_t mostDerived,
                                   [[maybe_unused]] KeptWords kept, Construct construct) {
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
    return construct();
#else
    auto* const group = static_cast<ui::CScreenGroup*>(object);
    ui::CScreenElement* const element = mostDerived != 0 ? &ui::CompleteElement(*object) : object->Element();
    std::int32_t* const vtordisp = ui::VtordispOf(element);
    const std::uint32_t groupWord = msvc6::VtableWord(group);
    const std::uint32_t elementWord = msvc6::VtableWord(element);
    const std::int32_t vtordispWord = *vtordisp;
    Object* built = nullptr;  // (a `return` inside __try would count as abnormal)
    S3RE_TRY {
        built = construct();
    } S3RE_FINALLY {
        if (S3RE_UNWINDING && msvc6::VtableWord(group) != msvc6::InstanceVtable<ui::CScreenGroup>::Address()) {
            msvc6::StoreVtableWord(group, groupWord);
            if (kept == KeptWords::kAll) {
                *vtordisp = vtordispWord;
                if (mostDerived == 0) {
                    msvc6::StoreVtableWord(element, elementWord);
                }
            }
        }
    } S3RE_END;
    return built;
#endif
}

}  // namespace s3re::game
