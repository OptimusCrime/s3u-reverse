#pragma once

// The callbacks of the UI: what the controls notify is an object that calls
// one member function of the dialog (or control) that owns it.
//
//   CFunctor1Base<Sender>                    what a button holds: Invoke(sender)
//    CFunctor1<Sender, Owner>                an owner and a pointer to its member
//     CDefaultFunctor<Owner>                 the UI's name for it
//   CFunctor2Base / CFunctor2                (sender, index or position)
//     CSelectFunctor, CScrollFunctor
//   CFunctor3Base / CFunctor3                (list view, line, column)
//     CListViewFunctor
//
// The classes and their names are the original's (RTTI, re/classes.json; its
// CFunctor1 has the member's type as a third argument). One virtual function,
// no virtual destructor. S3.EXE shares the code of Invoke between all
// instances: 0x44cd00 (1), 0x4281a0 (2), 0x499120 (3).
//
// A dialog's constructor builds its functors in place:
//   ::new (&dialog->ok_functor) ui::CDefaultFunctor<CMessageBox>(dialog, S3RE_CALL(0x00492d40, CMessageBox_OnOk));

#include "game/class_types.h"
#include "game/raw.h"
#include "game/vtables.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <new>
#include <type_traits>

namespace s3re::game::ui {

// Where a control's or group's vbtable pointer is: after its own vtable.
inline constexpr std::size_t kVbptrOffset = sizeof(void*);

// A member function as the code address a MemberPointer keeps (documented
// exception, docs/reimplementation_notes.md), and back: whatever the
// member's owner and arguments are, it is called with the object in ECX and
// its result read from EAX.
template <typename Result, typename... Parameters>
std::uintptr_t MemberCode(Result(__fastcall* function)(Parameters...)) noexcept {
    return reinterpret_cast<std::uintptr_t>(function);
}
template <typename... Args>
auto MemberFunction(std::uintptr_t code) noexcept {
    return reinterpret_cast<std::uint32_t(__fastcall*)(void* self, void* edx, Args...)>(code);
}

// A pointer to a member function of Owner, in the form the original's
// compiler gave it for a class with a virtual base (every dialog and control:
// CScreenElement). It is `void (Owner::*)(Args...)` once our dialogs have
// their virtual base too: MSVC makes the same 12 bytes and the same call for
// such a class (checked, docs/virtual_classes_plan.md); for a class without
// one its pointers to members are only 4 bytes.
template <typename Owner, typename... Args>
class MemberPointer {
public:
    // The member is one of our hooked functions, named with S3RE_CALL. Some
    // still take the sender or an index as a number of another type.
    template <typename Result, typename... Parameters>
    MemberPointer(Result(__fastcall* function)(Owner* self, void* edx, Parameters...))
        : code(MemberCode(function)), this_delta(0), vbtable_offset(0) {
        static_assert(sizeof...(Parameters) == sizeof...(Args));
        static_assert(((std::is_convertible_v<Args, Parameters> ||
                        (std::is_integral_v<Parameters> && sizeof(Parameters) == sizeof(Args))) && ...));
    }

    // (object->*member)(args...). The result is whatever the member leaves in
    // EAX, as in the original (the members return nothing there).
    std::uint32_t Call(Owner* object, Args... args) const {
#ifdef S3RE_PORTABLE  // (other compilers have no such table; the entry read below leads to the object itself)
        return MemberFunction<Args...>(code)(object, nullptr, args...);
#else
        const std::int32_t* const vbtable = RawAt<const std::int32_t*>(object, kVbptrOffset);
        const std::int32_t displacement = RawAt<std::int32_t>(vbtable, static_cast<std::size_t>(vbtable_offset));
        std::uint8_t* const self =
            &RawAt<std::uint8_t>(object, kVbptrOffset + static_cast<std::ptrdiff_t>(displacement + this_delta));
        return MemberFunction<Args...>(code)(self, nullptr, args...);
#endif
    }

private:
    // Where the compiler puts the pointer to the vbtable: behind the vptr
    // (the entries count from there).

    std::uintptr_t code;          // 0x00
    std::int32_t this_delta;      // 0x04 added to `this`
    std::int32_t vbtable_offset;  // 0x08 of the virtual base's entry, in bytes
};

// Says that the constructor of a derived class stores the vtable.
struct DerivedFunctor {};

template <typename Sender>
struct CFunctor1Base {
    virtual std::uint32_t Invoke(Sender sender) = 0;  // slot 0
};

template <typename Sender, typename Value>
struct CFunctor2Base {
    virtual std::uint32_t Invoke(Sender sender, Value value) = 0;  // slot 0
};

template <typename Sender, typename Line, typename Column>
struct CFunctor3Base {
    virtual std::uint32_t Invoke(Sender sender, Line line, Column column) = 0;  // slot 0
};

template <typename Sender, typename Owner>
struct CFunctor1 : CFunctor1Base<Sender> {
    using Member = MemberPointer<Owner, Sender>;

    CFunctor1(Owner* owner, Member handler) : object(owner), member(handler) { S3RE_ORIGINAL_INSTANCE_VTABLE(this); }
    CFunctor1(const CFunctor1&) = delete;
    CFunctor1& operator=(const CFunctor1&) = delete;
    std::uint32_t Invoke(Sender sender) override { return member.Call(object, sender); }

protected:
    CFunctor1(DerivedFunctor, Owner* owner, Member handler) : object(owner), member(handler) {}

private:
    Owner* object;        // 0x04
    Member member;        // 0x08
    std::uint32_t unk14;  // 0x14 padding, never written
};

template <typename Sender, typename Value, typename Owner>
struct CFunctor2 : CFunctor2Base<Sender, Value> {
    using Member = MemberPointer<Owner, Sender, Value>;

    CFunctor2(Owner* owner, Member handler) : object(owner), member(handler) { S3RE_ORIGINAL_INSTANCE_VTABLE(this); }
    CFunctor2(const CFunctor2&) = delete;
    CFunctor2& operator=(const CFunctor2&) = delete;
    std::uint32_t Invoke(Sender sender, Value value) override { return member.Call(object, sender, value); }

protected:
    CFunctor2(DerivedFunctor, Owner* owner, Member handler) : object(owner), member(handler) {}

private:
    Owner* object;        // 0x04
    Member member;        // 0x08
    std::uint32_t unk14;  // 0x14 padding, never written
};

template <typename Sender, typename Line, typename Column, typename Owner>
struct CFunctor3 : CFunctor3Base<Sender, Line, Column> {
    using Member = MemberPointer<Owner, Sender, Line, Column>;

    CFunctor3(const CFunctor3&) = delete;
    CFunctor3& operator=(const CFunctor3&) = delete;
    // slot 0: 0x499120 (one function for all CListViewFunctors)
    std::uint32_t Invoke(Sender sender, Line line, Column column) override {
        return member.Call(object, sender, line, column);
    }

protected:
    CFunctor3(DerivedFunctor, Owner* owner, Member handler) : object(owner), member(handler) {}

private:
    Owner* object;        // 0x04
    Member member;        // 0x08
    std::uint32_t unk14;  // 0x14 padding, never written
};

template <typename Owner>
struct CDefaultFunctor : CFunctor1<CScreenElement*, Owner> {
    using Base = CFunctor1<CScreenElement*, Owner>;
    CDefaultFunctor(Owner* owner, typename Base::Member handler) : Base(DerivedFunctor{}, owner, handler) {
        S3RE_ORIGINAL_INSTANCE_VTABLE(this);
    }
};

template <typename Owner>
struct CSelectFunctor : CFunctor2<CScreenElement*, std::int32_t, Owner> {
    using Base = CFunctor2<CScreenElement*, std::int32_t, Owner>;
    CSelectFunctor(Owner* owner, typename Base::Member handler) : Base(DerivedFunctor{}, owner, handler) {
        S3RE_ORIGINAL_INSTANCE_VTABLE(this);
    }
};

template <typename Owner>
struct CScrollFunctor : CFunctor2<CScreenElement*, std::int32_t, Owner> {
    using Base = CFunctor2<CScreenElement*, std::int32_t, Owner>;
    CScrollFunctor(Owner* owner, typename Base::Member handler) : Base(DerivedFunctor{}, owner, handler) {
        S3RE_ORIGINAL_INSTANCE_VTABLE(this);
    }
};

template <typename Owner>
struct CListViewFunctor : CFunctor3<CScreenElement*, std::int32_t, std::int32_t, Owner> {
    using Base = CFunctor3<CScreenElement*, std::int32_t, std::int32_t, Owner>;
    CListViewFunctor(Owner* owner, typename Base::Member handler) : Base(DerivedFunctor{}, owner, handler) {
        S3RE_ORIGINAL_INSTANCE_VTABLE(this);
    }
};

static_assert(sizeof(void*) != 4 || sizeof(CDefaultFunctor<CListView>) == 0x18);
static_assert(sizeof(void*) != 4 || sizeof(CScrollFunctor<CListView>) == 0x18);
static_assert(sizeof(void*) != 4 || sizeof(CListViewFunctor<CGameSetupDialog>) == 0x18);

}  // namespace s3re::game::ui

// The instances' vtables in S3.EXE.
namespace s3re::msvc6 {
S3RE_INSTANCE_VTABLE(kCDropdownArrowFunctor, game::ui::CDefaultFunctor<game::CDropdown>);
S3RE_INSTANCE_VTABLE(kListViewCellFunctor, game::ui::CDefaultFunctor<game::ui::CListView>);
S3RE_INSTANCE_VTABLE(kCUpDownButtonFunctor, game::ui::CDefaultFunctor<game::CUpDown>);
S3RE_INSTANCE_VTABLE(kCVScrollBarButtonFunctor, game::ui::CDefaultFunctor<game::CVScrollBar>);
S3RE_INSTANCE_VTABLE(kCampaignDefaultFunctor, game::ui::CDefaultFunctor<game::CCampaignDialog>);
S3RE_INSTANCE_VTABLE(kCCreateGroupDialog_functor, game::ui::CDefaultFunctor<game::CCreateGroupDialog>);
S3RE_INSTANCE_VTABLE(kCCreatePlayerDialog_okFunctor, game::ui::CDefaultFunctor<game::CCreatePlayerDialog>);
S3RE_INSTANCE_VTABLE(kGameLaunchDefaultFunctor, game::ui::CDefaultFunctor<game::CGameLaunchDialog>);
S3RE_INSTANCE_VTABLE(kGameSetupDefaultFunctor, game::ui::CDefaultFunctor<game::CGameSetupDialog>);
S3RE_INSTANCE_VTABLE(kLoadGameDefaultFunctor, game::ui::CDefaultFunctor<game::CLoadGameDialog>);
S3RE_INSTANCE_VTABLE(kCLobbyDialog_functor1, game::ui::CDefaultFunctor<game::CLobbyDialog>);
S3RE_INSTANCE_VTABLE(kCLogonDialog_functor578, game::ui::CDefaultFunctor<game::CLogonDialog>);
S3RE_INSTANCE_VTABLE(kCLogonStatusDialog_functor, game::ui::CDefaultFunctor<game::CLogonStatusDialog>);
S3RE_INSTANCE_VTABLE(kCMainMenuFunctor, game::ui::CDefaultFunctor<game::CMainMenu>);
S3RE_INSTANCE_VTABLE(kCMapSelectDialog_functor, game::ui::CDefaultFunctor<game::CMapSelectDialog>);
S3RE_INSTANCE_VTABLE(kConnectionElementFunctor, game::ui::CFunctor1<game::ui::CScreenElement*, game::CConnectionDialog>);
S3RE_INSTANCE_VTABLE(kCDownloadDialog_functor, game::ui::CFunctor1<game::ui::CScreenElement*, game::CDownloadDialog>);
S3RE_INSTANCE_VTABLE(kCLogonDialog_functor, game::ui::CFunctor1<game::ui::CScreenElement*, game::CLogonDialog>);
S3RE_INSTANCE_VTABLE(kCMessageBoxOkFunctor, game::ui::CFunctor1<game::ui::CScreenElement*, game::CMessageBox>);
S3RE_INSTANCE_VTABLE(kConnectionSelectFunctor, game::ui::CFunctor2<game::ui::CScreenElement*, std::int32_t, game::CConnectionDialog>);
S3RE_INSTANCE_VTABLE(kGameLaunchListViewFunctor, game::ui::CListViewFunctor<game::CGameLaunchDialog>);
S3RE_INSTANCE_VTABLE(kGameSetupListViewFunctor, game::ui::CListViewFunctor<game::CGameSetupDialog>);
S3RE_INSTANCE_VTABLE(kCListBoxScrollFunctor, game::ui::CScrollFunctor<game::ui::CListBox>);
S3RE_INSTANCE_VTABLE(kListViewScrollFunctor, game::ui::CScrollFunctor<game::ui::CListView>);
S3RE_INSTANCE_VTABLE(kCTextViewScrollFunctor, game::ui::CScrollFunctor<game::ui::CTextView>);
S3RE_INSTANCE_VTABLE(kCLobbyDialog_functor2b, game::ui::CScrollFunctor<game::CLobbyDialog>);
S3RE_INSTANCE_VTABLE(kCDropdownListFunctor, game::ui::CSelectFunctor<game::CDropdown>);
S3RE_INSTANCE_VTABLE(kGameSetupSelectFunctor, game::ui::CSelectFunctor<game::CGameSetupDialog>);
S3RE_INSTANCE_VTABLE(kLoadGameSelectFunctor, game::ui::CSelectFunctor<game::CLoadGameDialog>);
S3RE_INSTANCE_VTABLE(kCLobbyDialog_functor2, game::ui::CSelectFunctor<game::CLobbyDialog>);
S3RE_INSTANCE_VTABLE(kCMapSelectDialog_listFunctor, game::ui::CSelectFunctor<game::CMapSelectDialog>);
}  // namespace s3re::msvc6
