// Differential tests of the device and display-mode lists
// (directx_devices.cpp): the original (trampolines) and ours on identical
// records and vectors built with the game's string code and heap. The two
// runs work on separate copies placed at addresses with the same low byte
// (the copy constructor takes allocator bytes from its source's address);
// compared: the records (GUIDs, strings by allocator byte, text, length,
// capacity and count byte), the vectors' fields and every element, EAX.

#include "game/framework/framework_layout.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/same_stack.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using msvc6::String;

using DeviceThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using DeviceCopyFn = void*(__fastcall*)(void* self, void* edx, const void* x);
using VectorResizeFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t n);
using EnumDevicesFn = std::uint32_t(__stdcall*)(const void* guid, const char* description, const char* name,
                                                void* drawer);
using EnumModesFn = std::uint32_t(__stdcall*)(const void* desc, void* drawer);

framework::DirectDrawDevice* __fastcall DirectX_CDirectDrawDevice_DefaultConstruct(s3re::game::framework::DirectDrawDevice* self, void* edx);
framework::DirectDrawDevice* __fastcall DirectX_CDirectDrawDevice_Assign(s3re::game::framework::DirectDrawDevice* self, void* edx, const s3re::game::framework::DirectDrawDevice* x);
void __fastcall DirectX_CDirectDrawDevice_Destroy(s3re::game::framework::DirectDrawDevice* self, void* edx);
framework::DirectDrawDevice* __fastcall DirectX_CDirectDrawDevice_CopyConstruct(s3re::game::framework::DirectDrawDevice* self, void* edx, const s3re::game::framework::DirectDrawDevice* x);
std::uint32_t __fastcall WCValOrderedVector_CDirectDrawDevice_Resize(framework::DeviceVector* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall WCValOrderedVector_CDisplayMode_Resize(framework::ModeVector* self, void* edx, std::uint32_t n);
std::uint32_t __stdcall DirectX_CGameDrawer_EnumDevicesCallback(const void* guid, const char* description,
                                                                const char* name, void* drawer);
std::uint32_t __stdcall DirectX_CGameDrawer_EnumModesCallback(const void* desc, void* drawer);

extern decltype(&DirectX_CDirectDrawDevice_DefaultConstruct) Original_DirectX_CDirectDrawDevice_DefaultConstruct;
extern decltype(&DirectX_CDirectDrawDevice_Assign) Original_DirectX_CDirectDrawDevice_Assign;
extern decltype(&DirectX_CDirectDrawDevice_Destroy) Original_DirectX_CDirectDrawDevice_Destroy;
extern decltype(&DirectX_CDirectDrawDevice_CopyConstruct) Original_DirectX_CDirectDrawDevice_CopyConstruct;
extern decltype(&WCValOrderedVector_CDirectDrawDevice_Resize) Original_WCValOrderedVector_CDirectDrawDevice_Resize;
extern decltype(&WCValOrderedVector_CDisplayMode_Resize) Original_WCValOrderedVector_CDisplayMode_Resize;
extern EnumDevicesFn Original_DirectX_CGameDrawer_EnumDevicesCallback;
extern EnumModesFn Original_DirectX_CGameDrawer_EnumModesCallback;

namespace {

constexpr std::uint32_t kDeviceBytes = 0x30;
constexpr std::uint32_t kModeBytes = 0x6c;
constexpr std::uint32_t kMaxText = 40;

struct Functions {
    DeviceThisFn defaultConstruct;
    DeviceCopyFn assign;
    DeviceThisFn destroy;
    DeviceCopyFn copy;
    VectorResizeFn deviceResize;
    VectorResizeFn modeResize;
    EnumDevicesFn enumDevices;
    EnumModesFn enumModes;
};

Functions Original() {
    return {test::AnyFunction(Original_DirectX_CDirectDrawDevice_DefaultConstruct), test::AnyFunction(Original_DirectX_CDirectDrawDevice_Assign),
            test::AnyFunction(Original_DirectX_CDirectDrawDevice_Destroy), test::AnyFunction(Original_DirectX_CDirectDrawDevice_CopyConstruct),
            test::AnyFunction(Original_WCValOrderedVector_CDirectDrawDevice_Resize), test::AnyFunction(Original_WCValOrderedVector_CDisplayMode_Resize),
            Original_DirectX_CGameDrawer_EnumDevicesCallback, Original_DirectX_CGameDrawer_EnumModesCallback};
}

Functions Ours() {
    return {test::AnyFunction(&DirectX_CDirectDrawDevice_DefaultConstruct), test::AnyFunction(&DirectX_CDirectDrawDevice_Assign),
            test::AnyFunction(&DirectX_CDirectDrawDevice_Destroy), test::AnyFunction(&DirectX_CDirectDrawDevice_CopyConstruct),
            test::AnyFunction(&WCValOrderedVector_CDirectDrawDevice_Resize), test::AnyFunction(&WCValOrderedVector_CDisplayMode_Resize),
            &DirectX_CGameDrawer_EnumDevicesCallback, &DirectX_CGameDrawer_EnumModesCallback};
}

// A random text (no zero bytes) of up to kMaxText characters.
void RandomText(test::Rng& rng, char* out) {
    const std::uint32_t length = rng.Chance(1, 5) ? 0 : rng.Below(kMaxText);
    for (std::uint32_t i = 0; i < length; ++i) {
        out[i] = static_cast<char>(rng.Range(1, 255));
    }
    out[length] = 0;
}

// The strings of a record as the script describes them, built for real.
struct StringScript {
    std::uint8_t allocator;
    bool buffer;
    std::uint8_t count;
    char text[kMaxText + 1];
};

struct DeviceScript {
    std::uint32_t guid[4];
    StringScript strings[2];
};

DeviceScript RandomDevice(test::Rng& rng) {
    DeviceScript d{};
    for (std::uint32_t& g : d.guid) {
        g = rng.Chance(1, 3) ? 0 : rng.Next32();
    }
    for (StringScript& s : d.strings) {
        s.allocator = static_cast<std::uint8_t>(rng.Next32());
        s.buffer = !rng.Chance(1, 6);
        static const std::uint8_t kCounts[] = {0, 0, 0, 1, 2, 0xff};
        s.count = kCounts[rng.Below(sizeof(kCounts))];
        RandomText(rng, s.text);
    }
    return d;
}

void Build(String* s, const StringScript& script) {
    s->allocator = script.allocator;
    msvc6::detail::Clear(s);
    if (script.buffer) {
        msvc6::String_AssignChars(s, nullptr, script.text, msvc6::detail::Length(script.text));
        if (s->ptr != nullptr) {
            s->ptr[-1] = static_cast<char>(script.count);
        }
    }
}

void BuildDevice(std::uint8_t* at, const DeviceScript& d) {
    std::memcpy(at, d.guid, sizeof(d.guid));
    Build(reinterpret_cast<String*>(at + 0x10), d.strings[0]);
    Build(reinterpret_cast<String*>(at + 0x20), d.strings[1]);
}

void DescribeString(std::vector<std::uint32_t>& out, const String& s) {
    out.insert(out.end(), {s.allocator, s.ptr != nullptr ? 1u : 0u, s.len, s.res});
    if (s.ptr != nullptr) {
        out.push_back(static_cast<std::uint8_t>(s.ptr[-1]));
        for (std::uint32_t i = 0; i <= s.len; ++i) {
            out.push_back(static_cast<std::uint8_t>(s.ptr[i]));
        }
    }
}

void DescribeDevice(std::vector<std::uint32_t>& out, const std::uint8_t* at) {
    const auto* const words = reinterpret_cast<const std::uint32_t*>(at);
    out.insert(out.end(), words, words + 4);
    DescribeString(out, *reinterpret_cast<const String*>(at + 0x10));
    DescribeString(out, *reinterpret_cast<const String*>(at + 0x20));
}

// A vector as built: its fields and the records of its block.
struct VectorScript {
    bool block;
    std::uint32_t capacity, constructed, entries, grow;
    std::vector<DeviceScript> devices;
    std::vector<std::uint8_t> modes;
};

VectorScript RandomVector(test::Rng& rng) {
    VectorScript v{};
    v.capacity = rng.Below(7);
    v.block = v.capacity != 0 || rng.Chance(1, 2);
    v.constructed = v.block ? rng.Below(v.capacity + 1) : 0;
    v.entries = v.constructed;  // (the game keeps them equal; the emulator spec tries others)
    if (v.block && rng.Chance(1, 3)) {
        v.entries = v.constructed = v.capacity;  // full: insert grows it
    }
    static const std::uint32_t kGrow[] = {5, 5, 0, 1};
    v.grow = kGrow[rng.Below(4)];
    for (std::uint32_t i = 0; i < v.capacity; ++i) {
        v.devices.push_back(RandomDevice(rng));
    }
    v.modes.resize(v.capacity * kModeBytes);
    rng.Fill(v.modes.data(), v.modes.size());
    return v;
}

// The vector at `vector`: a fresh block from the game's heap.
void BuildVector(watcom::VectorBase* vector, const VectorScript& v, bool modes) {
    vector->vtable = 0;
    vector->unk04 = 0x7f;
    vector->capacity = v.capacity;
    vector->filled = static_cast<std::int32_t>(v.constructed);
    vector->length = v.entries;
    vector->grow = v.grow;
    vector->data = 0;
    if (!v.block) {
        return;
    }
    const std::uint32_t size = modes ? kModeBytes : kDeviceBytes;
    auto* const block = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(v.capacity * size + 1));
    vector->data = block;
    if (modes) {
        std::memcpy(block, v.modes.data(), v.modes.size());
        return;
    }
    for (std::uint32_t i = 0; i < v.constructed; ++i) {
        BuildDevice(block + i * kDeviceBytes, v.devices[i]);
    }
}

void DescribeVector(std::vector<std::uint32_t>& out, const watcom::VectorBase& vector, bool modes) {
    out.insert(out.end(), {vector.capacity, static_cast<std::uint32_t>(vector.filled), vector.length, vector.grow,
                           vector.data != 0 ? 1u : 0u});
    const auto* const block = reinterpret_cast<const std::uint8_t*>(vector.data);
    if (block == nullptr) {
        return;
    }
    // The constructed records (a resize keeps the first of them).
    const std::int32_t count = vector.filled;
    for (std::int32_t i = 0; i < count && static_cast<std::uint32_t>(i) < vector.capacity; ++i) {
        if (modes) {
            const auto* const words = reinterpret_cast<const std::uint32_t*>(block + i * kModeBytes);
            out.insert(out.end(), words, words + kModeBytes / 4);
        } else {
            DescribeDevice(out, block + i * kDeviceBytes);
        }
    }
}

// The drawer (CGameDrawer) as far as the callbacks use it.
struct alignas(256) DrawerBuffer {
    std::uint8_t bytes[0x100];
};
static_assert(sizeof(framework::CGameDrawer) <= sizeof(DrawerBuffer));

// Two slots 256 bytes apart, so that both runs see the same low address
// byte.
struct alignas(256) Slot {
    std::uint8_t bytes[0x100];
};

struct Case {
    std::uint32_t op;
    DeviceScript a, b;
    VectorScript devices, modes;
    std::uint32_t n;
    std::uint32_t guid[4];
    bool guidNull;
    char description[kMaxText + 1], name[kMaxText + 1];
    bool descriptionNull, nameNull;
    std::uint8_t mode[kModeBytes];
    bool modeNull;
};

constexpr std::uint32_t kOps = 8;

Case RandomCase(test::Rng& rng) {
    Case c{};
    c.op = rng.Below(kOps);
    c.a = RandomDevice(rng);
    c.b = RandomDevice(rng);
    c.devices = RandomVector(rng);
    c.modes = RandomVector(rng);
    c.n = rng.Below(10);
    for (std::uint32_t& g : c.guid) {
        g = rng.Next32();
    }
    c.guidNull = rng.Chance(1, 3);
    RandomText(rng, c.description);
    RandomText(rng, c.name);
    c.descriptionNull = rng.Chance(1, 6);
    c.nameNull = rng.Chance(1, 6);
    rng.Fill(c.mode, sizeof(c.mode));
    c.modeNull = rng.Chance(1, 6);
    return c;
}

// Runs one case in `slots` (two records) and `drawer`.
std::vector<std::uint32_t> RunCase(const Functions& f, const Case& c, Slot* slots, DrawerBuffer* drawer) {
    std::vector<std::uint32_t> out;
    std::uint8_t* const first = slots[0].bytes;
    std::uint8_t* const second = slots[1].bytes;
    std::memset(first, 0xcd, sizeof(Slot));
    std::memset(second, 0xcd, sizeof(Slot));
    auto* const gameDrawer = reinterpret_cast<framework::CGameDrawer*>(drawer->bytes);
    std::uint32_t eax = 0;
    const auto self = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(first));
    switch (c.op) {
        case 0:
            eax = f.defaultConstruct(first, nullptr);
            DescribeDevice(out, first);
            break;
        case 1:
            BuildDevice(first, c.a);
            BuildDevice(second, c.b);
            eax = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(f.assign(first, nullptr, second)));
            DescribeDevice(out, first);
            DescribeDevice(out, second);
            break;
        case 2:
            BuildDevice(first, c.a);
            eax = f.destroy(first, nullptr) != 0 ? 1 : 0;  // a freed block's address or a count
            DescribeDevice(out, first);
            break;
        case 3:
            BuildDevice(second, c.b);
            eax = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(f.copy(first, nullptr, second)));
            DescribeDevice(out, first);
            DescribeDevice(out, second);
            break;
        case 4: {
            auto* const vector = reinterpret_cast<watcom::VectorBase*>(first);
            BuildVector(vector, c.devices, false);
            eax = f.deviceResize(vector, nullptr, c.n);
            DescribeVector(out, *vector, false);
            break;
        }
        case 5: {
            auto* const vector = reinterpret_cast<watcom::VectorBase*>(first);
            BuildVector(vector, c.modes, true);
            eax = f.modeResize(vector, nullptr, c.n);
            DescribeVector(out, *vector, true);
            break;
        }
        case 6:
            BuildVector(gameDrawer->devices->Plain(), c.devices, false);
            eax = f.enumDevices(c.guidNull ? nullptr : c.guid, c.descriptionNull ? nullptr : c.description,
                                c.nameNull ? nullptr : c.name, gameDrawer);
            DescribeVector(out, *gameDrawer->devices->Plain(), false);
            break;
        default:
            BuildVector(gameDrawer->modes->Plain(), c.modes, true);
            eax = f.enumModes(c.modeNull ? nullptr : c.mode, gameDrawer);
            DescribeVector(out, *gameDrawer->modes->Plain(), true);
            break;
    }
    out.push_back(eax == self ? 0x5e1f5e1fu : eax);
    return out;
}

void Compare(test::Context& ctx, const Functions& candidate, int cases) {
    static Slot slots[4];
    static DrawerBuffer drawers[2];
    const Functions original = Original();
    for (int n = 0; n < cases; ++n) {
        const Case c = RandomCase(ctx.rng());
        // (EnumDevicesCallback's allocator bytes come from the address of its local device.)
        int side = 0;
        const auto [a, b] = test::RunBothOnSameStack(original, candidate, [&](const Functions& f) {
            const int run = side++;
            return RunCase(f, c, &slots[2 * run], &drawers[run]);
        });
        if (!S3RE_EXPECT(a == b)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %u", n, c.op);
            break;
        }
    }
}

// Wrong: one record fewer counted as constructed.
std::uint32_t __fastcall WrongDeviceResize(framework::DeviceVector* vector, void* edx, std::uint32_t n) {
    const std::uint32_t eax = WCValOrderedVector_CDirectDrawDevice_Resize(vector, edx, n);
    if (vector->filled > 0) {
        --vector->filled;
    }
    return eax;
}

}  // namespace

S3RE_TEST(DirectDrawDevices_MatchOriginal) {
    Compare(ctx, Ours(), 6000);
}

S3RE_TEST(DirectDrawDevices_ComparisonDetectsWrongImplementation) {
    Functions wrong = Ours();
    wrong.deviceResize = test::AnyFunction(&WrongDeviceResize);
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, wrong, 2000);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game
