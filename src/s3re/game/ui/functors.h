#pragma once

// The callbacks of the UI: what the controls notify is an object that calls
// one member function of the dialog (or control) that owns it.
//
//   CFunctor1Base<Sender>                    what a button holds: Invoke(sender)
//    CFunctor1<Sender, Owner>                an owner and its member function
//     CDefaultFunctor<Owner>                 the UI's name for it
//   CFunctor2Base / CFunctor2                (sender, index or position)
//     CSelectFunctor, CScrollFunctor
//   CFunctor3Base / CFunctor3                (list view, line, column)
//     CListViewFunctor
//
// The classes and their names are the original's (RTTI, re/classes.json; its
// CFunctor1 has the member's type as a third argument). S3.EXE shares the code
// of Invoke between all instances: 0x44cd00 (1), 0x4281a0 (2), 0x499120 (3).
//
// A dialog's constructor says which member function it wants:
//   ok_functor(this, ui::On<&CMessageBox::OnOk>)

#include "game/class_types.h"

#include <cstdint>
#include <functional>
#include <type_traits>

namespace s3re::game::ui {

// A member function (or a function that takes the owner first) as an argument of a constructor.
template <auto Member>
struct Handler {};
template <auto Member>
inline constexpr Handler<Member> On{};

template <typename Sender>
struct CFunctor1Base {
    virtual std::uint32_t Invoke(Sender sender) = 0;
};

template <typename Sender, typename Value>
struct CFunctor2Base {
    virtual std::uint32_t Invoke(Sender sender, Value value) = 0;
};

template <typename Sender, typename Line, typename Column>
struct CFunctor3Base {
    virtual std::uint32_t Invoke(Sender sender, Line line, Column column) = 0;
};

// What the three have in common: the owner and the call of its member function (0 when that returns no number).
template <typename Base, typename Owner, typename... Args>
struct MemberFunctor : Base {
    template <auto Member>
    MemberFunctor(Owner* owner, Handler<Member>)
        : object(owner), call([](Owner* target, Args... args) -> std::uint32_t {
              if constexpr (std::is_integral_v<std::invoke_result_t<decltype(Member), Owner*, Args...>>) {
                  return static_cast<std::uint32_t>(std::invoke(Member, target, args...));
              } else {
                  std::invoke(Member, target, args...);
                  return 0;
              }
          }) {}
    MemberFunctor(const MemberFunctor&) = delete;
    MemberFunctor& operator=(const MemberFunctor&) = delete;
    std::uint32_t Invoke(Args... args) override { return call(object, args...); }

private:
    Owner* object;
    std::uint32_t (*call)(Owner* target, Args... args);
};

template <typename Sender, typename Owner>
struct CFunctor1 : MemberFunctor<CFunctor1Base<Sender>, Owner, Sender> {
    using MemberFunctor<CFunctor1Base<Sender>, Owner, Sender>::MemberFunctor;
};

template <typename Sender, typename Value, typename Owner>
struct CFunctor2 : MemberFunctor<CFunctor2Base<Sender, Value>, Owner, Sender, Value> {
    using MemberFunctor<CFunctor2Base<Sender, Value>, Owner, Sender, Value>::MemberFunctor;
};

template <typename Sender, typename Line, typename Column, typename Owner>
struct CFunctor3 : MemberFunctor<CFunctor3Base<Sender, Line, Column>, Owner, Sender, Line, Column> {
    using MemberFunctor<CFunctor3Base<Sender, Line, Column>, Owner, Sender, Line, Column>::MemberFunctor;
};

template <typename Owner>
using CDefaultFunctor = CFunctor1<CScreenElement*, Owner>;
template <typename Owner>
using CSelectFunctor = CFunctor2<CScreenElement*, std::int32_t, Owner>;
template <typename Owner>
using CScrollFunctor = CFunctor2<CScreenElement*, std::int32_t, Owner>;
template <typename Owner>
using CListViewFunctor = CFunctor3<CScreenElement*, std::int32_t, std::int32_t, Owner>;

}  // namespace s3re::game::ui
