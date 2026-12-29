// The value of a WCValSkipListDictIter<int, String> (Dirk\netdialogs.cpp;
// netdialogs-r17).
//
// WCValSkipListDictIter<int, String>::value (0x00499e40): (String* result)
//   ret 4 -> result, thiscall. With a current node (+0xc, pointing 0x10
//   bytes past the node's String value): result = a copy of that value
//   (fields zeroed, assign(value, 0, npos) 0x401d60). Without one: the
//   iterator's error hook (an empty function, 0x59f200), then an empty
//   String built through two locals: a = empty (_Tidy(false) 0x402170),
//   b = empty, b.assign(a, 0, -1), a.erase(0, npos) 0x407b10 + _Tidy(true);
//   result = empty, result.assign(b, 0, -1), b destroyed with erase
//   inlined + _Tidy(true). Every allocator byte (the result's and the
//   locals') is the low byte of `result` (the argument's stack slot).

#include "game/call.h"
#include "game/tables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "watcom/error_hook.h"
#include "watcom/skip_list.h"

#include <cstdint>
#include <cstring>
#include <functional>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();

namespace {

using msvc6::String;

constexpr std::uint32_t kAll = 0xffffffffu;           // the literal -1 the original pushes as n

// The dictionary's nodes: the key, the string, the links.
using StringNode = watcom::SkipNode<watcom::KeyValue<msvc6::ObjectBytes<String>>>;
constexpr std::uint32_t kValueBeforeLink = sizeof(String);  // (the node's value lies right before +0xc's target)

void Tidy(String* s, bool built) { s->Tidy(built ? 1 : 0); }

void Assign(String* to, const String* from, std::uint32_t n) {
    to->AssignSubstr(from, 0, n);
}

}  // namespace

// Purpose: Returns a copy of the string the dictionary iterator stands on
// (an empty string when it stands on nothing).
String* __fastcall StringDictIter_Value(const watcom::SkipListIterBase* self, void*, String* result) {
    const auto allocator = msvc6::AllocatorByteFrom(result);
    if (self->current != nullptr) {
        result->allocator = allocator;
        result->ptr = nullptr;
        result->len = 0;
        result->res = 0;
        Assign(result, StringNode::Of(self->current)->pair.value.get(), kAll);
        return result;
    }
    watcom::ErrorHook(self);
    String empty;
    empty.allocator = allocator;
    Tidy(&empty, false);
    String copy;
    copy.allocator = allocator;
    Tidy(&copy, false);
    Assign(&copy, &empty, kAll);
    empty.Erase(0, msvc6::detail::Npos());
    Tidy(&empty, true);
    result->allocator = allocator;
    Tidy(result, false);
    Assign(result, &copy, kAll);
    msvc6::detail::Erase(&copy, 0, msvc6::detail::Npos());
    Tidy(&copy, true);
    return result;
}

using ValueFn = decltype(&StringDictIter_Value);
S3RE_HOOK(0x00499e40, StringDictIter_Value, ValueFn, Original_StringDictIter_Value, StringDictIter_Value);

}  // namespace s3re::game
