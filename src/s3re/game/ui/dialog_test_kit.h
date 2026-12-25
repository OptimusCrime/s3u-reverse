#pragma once

// Scene-based test helpers for the dialog constructors and handlers of
// Dirk\netdialogs.cpp (r20-part4), on top of test/scene.h (fake heap,
// normalized addresses, the fake thiscall vtable, exceptions caught).
//
// Callees of S3.EXE are replaced by recording stubs (Stubs below). A stub
// logs its id, `this` and its arguments (normalized: scene and heap
// addresses relative, stack addresses as one marker); for an argument
// that points into the stack, also the 16 bytes behind it (the rects
// ScaleBy4 fills); for arguments declared as strings (StringArgs), the
// string's length and characters instead (its allocator byte is often an
// uninitialized frame byte of the original). The n-th stub call can throw a
// game exception (Win32::ThrowOutOfMemory, real). Return values: GuiImage
// and ScaleBy4 behave as needed (a value written to the result, a rect
// from the arguments); others a test effect or a hash of the logged call,
// the same in both runs.

#include "game/call.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <utility>
#include <vector>

namespace s3re::game {
// Our replacement called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp
}  // namespace s3re::game

#if S3RE_WITH_TESTS
namespace s3re::game::ui::dialogtest {

namespace scene = test::scene;

S3RE_CODE_CONSTANT std::uintptr_t kThrowOutOfMemory = S3RE_CODE(0x00610960, Win32_ThrowOutOfMemory);  // Win32::ThrowOutOfMemory (real)
S3RE_CODE_CONSTANT std::uintptr_t kGuiImage = S3RE_CODE(0x005fac70, CGraphicsData_GuiImagePointer);          // CGraphicsData::GuiImagePointer
S3RE_CODE_CONSTANT std::uintptr_t kScaleBy4 = S3RE_CODE(0x0044c450, Lobby_ScaleBy4_44c450);          // Lobby_ScaleBy4

struct Control {
    int calls = 0;
    int throwAt = -1;
    // (id, this, arguments, count) -> EAX; return false from `handled` to
    // use the default.
    std::function<bool(std::uint32_t id, std::uint32_t self, const std::uint32_t* args, int count,
                       std::uint32_t* eax)>
        effect;
    std::map<std::uint32_t, std::uint32_t> stringArgs;  // id -> bit mask of string arguments
    std::map<std::uint32_t, std::uint32_t> byteArgs;    // id -> bit mask of arguments read as one byte
    std::map<std::uint32_t, std::uint32_t> outputArgs;  // id -> bit mask of output pointers (contents not logged)
};

inline Control& Ctl() {
    static Control control;
    return control;
}

inline std::uint32_t N(std::uint32_t value) { return scene::Norm(value); }

inline void MaybeThrow() {
    if (Ctl().calls++ == Ctl().throwAt) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)("x", "y", 1);
    }
}

// Length and characters of a string (not its allocator byte).
inline std::uint32_t StringContents(std::uint32_t address) {
    if (address == 0) {
        return 0;
    }
    const auto* s = reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(address));
    std::uint32_t hash = 0x811c9dc5u ^ s->len;
    for (std::uint32_t i = 0; s->ptr != nullptr && i < s->len; ++i) {
        hash = (hash ^ static_cast<std::uint8_t>(s->ptr[i])) * 16777619u;
    }
    return hash;
}

inline std::uint32_t LogCall(std::uint32_t id, std::uint32_t self, const std::uint32_t* args, int count) {
    // (0x44c450 is a static function: what is in ECX doesn't matter)
    std::vector<std::uint32_t> words = {id, id == kScaleBy4 ? 0 : N(self)};
    // No iterator stays alive below: reading an argument may fault (a case
    // whose allocation failed), and a debug iterator left registered in the
    // map would crash its next clear().
    const std::uint32_t strings = Ctl().stringArgs.count(id) != 0 ? Ctl().stringArgs.at(id) : 0;
    const std::uint32_t bytes = Ctl().byteArgs.count(id) != 0 ? Ctl().byteArgs.at(id) : 0;
    for (int i = 0; i < count; ++i) {
        if ((bytes >> i) & 1) {
            words.push_back(args[i] & 0xff);
            continue;
        }
        if ((strings >> i) & 1) {
            words.push_back(0x57400000u);
            words.push_back(StringContents(args[i]));
            continue;
        }
        words.push_back(N(args[i]));
        const bool output = id == kGuiImage || id == kScaleBy4 || ((Ctl().outputArgs.count(id) != 0) &&
                                                                    ((Ctl().outputArgs[id] >> i) & 1) != 0);
        if (!output && scene::OnStack(args[i]) && scene::OnStack(args[i] + 15)) {
            const auto* p = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(args[i]));
            for (int k = 0; k < 4; ++k) {
                words.push_back(N(p[k]));
            }
        }
    }
    std::uint32_t hash = 0x9e3779b9u;
    for (const std::uint32_t w : words) {
        hash = (hash ^ w) * 16777619u;
    }
    scene::Current().log.insert(scene::Current().log.end(), words.begin(), words.end());
    MaybeThrow();
    std::uint32_t eax = hash ^ (hash >> 13);
    if (id == kGuiImage) {
        *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(args[0])) = 0x5000u + args[1];
        return args[0];
    }
    if (id == kScaleBy4) {
        auto* rect = reinterpret_cast<PixelRect*>(static_cast<std::uintptr_t>(args[0]));
        rect->left = static_cast<std::int32_t>(args[1] * 4);
        rect->top = static_cast<std::int32_t>(args[2] * 4);
        rect->right = static_cast<std::int32_t>(args[3] * 4);
        rect->bottom = static_cast<std::int32_t>(args[4] * 4);
        return args[0];
    }
    if (Ctl().effect) {
        Ctl().effect(id, self, args, count, &eax);
    }
    return eax;
}

template <std::size_t>
using Dword = std::uint32_t;

template <std::uint32_t Id, std::size_t... I>
std::uint32_t __fastcall ThisStub(std::uint32_t self, void*, Dword<I>... args) {
    const std::uint32_t values[sizeof...(I) + 1] = {args..., 0};
    return LogCall(Id, self, values, static_cast<int>(sizeof...(I)));
}
template <std::uint32_t Id, std::size_t... I>
std::uint32_t __stdcall StdStub(Dword<I>... args) {
    const std::uint32_t values[sizeof...(I) + 1] = {args..., 0};
    return LogCall(Id, 0, values, static_cast<int>(sizeof...(I)));
}
template <std::uint32_t Id, std::size_t... I>
std::uint32_t __cdecl CdeclStub(Dword<I>... args) {
    const std::uint32_t values[sizeof...(I) + 1] = {args..., 0};
    return LogCall(Id, 0, values, static_cast<int>(sizeof...(I)));
}
// thiscall with a RECT by value first, then N dwords.
template <std::uint32_t Id, std::size_t... I>
std::uint32_t __fastcall ThisRectStub(std::uint32_t self, void*, PixelRect rect, Dword<I>... args) {
    const std::uint32_t values[sizeof...(I) + 4] = {static_cast<std::uint32_t>(rect.left),
                                                    static_cast<std::uint32_t>(rect.top),
                                                    static_cast<std::uint32_t>(rect.right),
                                                    static_cast<std::uint32_t>(rect.bottom), args...};
    return LogCall(Id, self, values, static_cast<int>(sizeof...(I) + 4));
}

template <std::uint32_t Id, std::size_t... I>
const void* ThisStubFor(std::index_sequence<I...>) { return reinterpret_cast<const void*>(&ThisStub<Id, I...>); }
template <std::uint32_t Id, std::size_t... I>
const void* StdStubFor(std::index_sequence<I...>) { return reinterpret_cast<const void*>(&StdStub<Id, I...>); }
template <std::uint32_t Id, std::size_t... I>
const void* CdeclStubFor(std::index_sequence<I...>) { return reinterpret_cast<const void*>(&CdeclStub<Id, I...>); }
template <std::uint32_t Id, std::size_t... I>
const void* ThisRectStubFor(std::index_sequence<I...>) {
    return reinterpret_cast<const void*>(&ThisRectStub<Id, I...>);
}

// The callee patches of one comparison; restored by the destructor.
class Stubs {
public:
    Stubs() = default;
    Stubs(const Stubs&) = delete;
    Stubs& operator=(const Stubs&) = delete;
    ~Stubs() {
        for (auto it = patched_.rbegin(); it != patched_.rend(); ++it) {
            test::UnpatchJump(*it);
        }
    }
    template <std::uint32_t Address, int N>
    Stubs& This() { return Patch(Address, ThisStubFor<Address>(std::make_index_sequence<N>{})); }
    template <std::uint32_t Address, int N>
    Stubs& Std() { return Patch(Address, StdStubFor<Address>(std::make_index_sequence<N>{})); }
    template <std::uint32_t Address, int N>
    Stubs& Cdecl() { return Patch(Address, CdeclStubFor<Address>(std::make_index_sequence<N>{})); }
    template <std::uint32_t Address, int N>
    Stubs& ThisRect() { return Patch(Address, ThisRectStubFor<Address>(std::make_index_sequence<N>{})); }
    Stubs& Custom(std::uint32_t address, const void* stub) { return Patch(address, stub); }

private:
    Stubs& Patch(std::uint32_t address, const void* stub) {
        test::PatchJump(address, stub);
        patched_.push_back(address);
        return *this;
    }
    std::vector<std::uint32_t> patched_;
};

// A vbptr at scene offset `at` whose vbtable (at `table`) puts the virtual
// base `displacement` bytes further; the base gets the fake thiscall vtable.
inline void SceneVbPtr(std::size_t at, std::size_t table, std::int32_t displacement) {
    scene::Put32(at, scene::SceneAt(table));
    scene::Put32(table, 0xfffffffcu);
    scene::Put32(table + 4, static_cast<std::uint32_t>(displacement));
    scene::Put32(at + static_cast<std::size_t>(displacement), scene::ThisVtableAddress());
}

// Reports where two call logs first differ (12 words of each from there).
inline void ReportLogDifference(test::Context& ctx, const scene::Result& a, const scene::Result& b) {
    std::size_t i = 0;
    while (i < a.log.size() && i < b.log.size() && a.log[i] == b.log[i]) {
        ++i;
    }
    if (i == a.log.size() && i == b.log.size()) {
        return;
    }
    for (const auto* log : {&a.log, &b.log}) {
        char line[256] = {};
        int used = std::snprintf(line, sizeof(line), "    log from %u:", static_cast<unsigned>(i));
        for (std::size_t k = i; k < log->size() && k < i + 12 && used > 0 && used < 240; ++k) {
            used += std::snprintf(line + used, sizeof(line) - used, " %x", (*log)[k]);
        }
        ctx.Fail(__FILE__, __LINE__, "%s", line);
    }
}

// One run of `call` with the stubs counting from 0 and throwing at `throwAt`.
inline scene::Result RunCase(const std::uint8_t* initial, const scene::RunOptions& options, int throwAt,
                             const test::Action& call) {
    return scene::Run(initial, options, [&] {
        Ctl().calls = 0;
        Ctl().throwAt = throwAt;
        return call();
    });
}

}  // namespace s3re::game::ui::dialogtest
#endif  // S3RE_WITH_TESTS
