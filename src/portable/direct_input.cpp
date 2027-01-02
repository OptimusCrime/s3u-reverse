// The game's mouse device (docs/portable_plan.md, step 3): how far the mouse moved, which
// the game asks for while the right button scrolls the map
// (game/framework/console_main_loop.cpp). Buttons and the position come as window messages.
// The interfaces are the game's own declarations of DirectInput's
// (game/framework/direct_input.h).

#include "direct_input.h"

#include "system/clock.h"
#include "system/threads.h"
#include "system/window_events.h"

#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <set>
#include <utility>

namespace s3re::portable {
namespace {

using game::framework::DirectInputDataFormat;
using game::framework::DirectInputDevice;
using game::framework::DirectInputEvent;
using game::framework::DirectInputNumber;
using game::framework::DirectInputPropertyHeader;
using game::framework::Guid;
using game::framework::kPeekEvents;
using game::framework::PropertyId;

// Results.
constexpr int kDone = 0;
constexpr int kNothingToDo = 1;  // it was so already
constexpr int kEventsLost = 1;
constexpr int kNotProvided = static_cast<int>(0x80004001);
constexpr int kNoSuchInterface = static_cast<int>(0x80004002);
constexpr int kNotAcquired = static_cast<int>(0x8007000c);

// DirectInputEvent::offset.
constexpr std::uint32_t kMovedAcross = 0;
constexpr std::uint32_t kMovedDown = 4;

struct Mouse;

// All devices there are: the game makes one more for a moment to see whether it can, and the one
// it keeps must go on hearing of the movement.
struct Mice {
    std::mutex lock;
    std::set<Mouse*> all;
};
Mice& Living() {
    static auto* const mice = new Mice;  // (used until the very end)
    return *mice;
}
void TellMice(int x, int y);

struct Mouse final : DirectInputDevice {
    std::uint32_t references = 1;
    std::mutex lock;
    bool acquired = false;
    bool lost = false;  // more came than the buffer takes
    std::size_t capacity = 0;
    std::deque<DirectInputEvent> events;
    std::uint32_t sequence = 0;
    void* changed = nullptr;

    Mouse() {
        Mice& mice = Living();
        const std::lock_guard guard(mice.lock);
        if (mice.all.empty()) {
            SetMouseMovement(&TellMice);
        }
        mice.all.insert(this);
    }
    virtual ~Mouse() {
        Mice& mice = Living();
        const std::lock_guard guard(mice.lock);
        mice.all.erase(this);
    }

    void Moved(int x, int y) {
        {
            const std::lock_guard guard(lock);
            if (!acquired) {
                return;
            }
            ++sequence;
            for (const auto& [offset, way] : {std::pair{kMovedAcross, x}, std::pair{kMovedDown, y}}) {
                if (way == 0) {
                    continue;
                }
                if (events.size() >= capacity) {
                    lost = true;
                    continue;
                }
                events.push_back({offset, static_cast<std::uint32_t>(way), MillisecondsSinceStart(), sequence});
            }
        }
        if (changed != nullptr) {
            RaiseSignal(changed);
        }
    }

    int QueryInterface(const void*, void** object) override {
        *object = nullptr;
        return kNoSuchInterface;
    }
    std::uint32_t AddRef() override { return ++references; }
    std::uint32_t Release() override {
        const std::uint32_t left = --references;
        if (left == 0) {
            delete this;
        }
        return left;
    }
    int GetCapabilities() override { return kNotProvided; }
    int EnumObjects() override { return kNotProvided; }
    int GetProperty() override { return kNotProvided; }
    // (The game sets only the buffer's size, BufferSizeProperty.)
    int SetProperty(PropertyId, const DirectInputPropertyHeader* value) override {
        const std::lock_guard guard(lock);
        capacity = reinterpret_cast<const DirectInputNumber*>(value)->value;
        return kDone;
    }
    int Acquire() override {
        const std::lock_guard guard(lock);
        if (acquired) {
            return kNothingToDo;
        }
        acquired = true;
        events.clear();
        return kDone;
    }
    int Unacquire() override {
        const std::lock_guard guard(lock);
        const int result = acquired ? kDone : kNothingToDo;
        acquired = false;
        return result;
    }
    int GetDeviceState() override { return kNotProvided; }
    // Without `data` the events are only counted (and dropped, but for kPeekEvents).
    int GetDeviceData(std::uint32_t, DirectInputEvent* data, std::uint32_t* count, std::uint32_t flags) override {
        const std::lock_guard guard(lock);
        if (!acquired) {
            return kNotAcquired;
        }
        const std::size_t given = *count < events.size() ? *count : events.size();
        for (std::size_t k = 0; data != nullptr && k < given; ++k) {
            data[k] = events[k];
        }
        if ((flags & kPeekEvents) == 0) {
            events.erase(events.begin(), events.begin() + static_cast<std::ptrdiff_t>(given));
        }
        *count = static_cast<std::uint32_t>(given);
        const int result = lost ? kEventsLost : kDone;
        lost = false;
        return result;
    }
    // (The mouse's, the only one.)
    int SetDataFormat(const DirectInputDataFormat*) override { return kDone; }
    int SetEventNotification(void* event) override {
        changed = event;
        return kDone;
    }
    int SetCooperativeLevel(SystemWindow*, std::uint32_t) override { return kDone; }
};

void TellMice(int x, int y) {
    Mice& mice = Living();
    const std::lock_guard guard(mice.lock);
    for (Mouse* const mouse : mice.all) {
        mouse->Moved(x, y);
    }
}

struct MouseInput final : game::framework::DirectInput {
    std::uint32_t references = 1;
    virtual ~MouseInput() = default;
    int QueryInterface(const void*, void** object) override {
        *object = nullptr;
        return kNoSuchInterface;
    }
    std::uint32_t AddRef() override { return ++references; }
    std::uint32_t Release() override {
        const std::uint32_t left = --references;
        if (left == 0) {
            delete this;
        }
        return left;
    }
    int CreateDevice(const Guid&, DirectInputDevice** result, void*) override {
        *result = new Mouse;
        return kDone;
    }
};

}  // namespace

int CreateMouseInput(void*, std::uint32_t, game::framework::DirectInput** result, void*) {
    *result = new MouseInput;
    return kDone;
}

}  // namespace s3re::portable
