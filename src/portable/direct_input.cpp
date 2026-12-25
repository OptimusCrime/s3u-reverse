// The DirectInput mouse (docs/portable_plan.md, step 3): how far it moved, which the game
// asks for while the right button scrolls the map (framework/console_main_loop.cpp).
// Buttons and the position come as window messages.

#include "dinput.h"
#include "objects.h"

#include <cstdint>
#include <deque>
#include <mutex>

namespace s3re::portable {
namespace {

constexpr HRESULT kBufferOverflow = 1;  // DI_BUFFEROVERFLOW (= S_FALSE)

struct Mouse final : IDirectInputDeviceA {
    ULONG references = 1;
    std::mutex lock;
    bool acquired = false;
    bool lost = false;  // more came than the buffer takes
    std::size_t capacity = 0;
    std::deque<DIDEVICEOBJECTDATA> events;
    DWORD sequence = 0;
    HANDLE changed = nullptr;

    Mouse() {
        SetMouseMovement([this](int x, int y) { Moved(x, y); });
    }
    virtual ~Mouse() { SetMouseMovement(nullptr); }

    void Moved(int x, int y) {
        {
            const std::lock_guard guard(lock);
            if (!acquired) {
                return;
            }
            ++sequence;
            for (const auto& [offset, way] : {std::pair{DIMOFS_X, x}, std::pair{DIMOFS_Y, y}}) {
                if (way == 0) {
                    continue;
                }
                if (events.size() >= capacity) {
                    lost = true;
                    continue;
                }
                events.push_back({offset, static_cast<DWORD>(way), GetTickCount(), sequence});
            }
        }
        if (changed != nullptr) {
            SetEvent(changed);
        }
    }

    HRESULT __stdcall QueryInterface(REFIID, void** object) override {
        *object = nullptr;
        return static_cast<HRESULT>(0x80004002);  // E_NOINTERFACE
    }
    ULONG __stdcall AddRef() override { return ++references; }
    ULONG __stdcall Release() override {
        const ULONG left = --references;
        if (left == 0) {
            delete this;
        }
        return left;
    }
    HRESULT __stdcall GetCapabilities(void*) override { return static_cast<HRESULT>(0x80004001); }  // E_NOTIMPL
    HRESULT __stdcall EnumObjects(void*, void*, DWORD) override { return static_cast<HRESULT>(0x80004001); }
    HRESULT __stdcall GetProperty(REFGUID, DIPROPHEADER*) override { return static_cast<HRESULT>(0x80004001); }
    // (The game sets only the buffer's size, DIPROP_BUFFERSIZE.)
    HRESULT __stdcall SetProperty(REFGUID, const DIPROPHEADER* value) override {
        const std::lock_guard guard(lock);
        capacity = reinterpret_cast<const DIPROPDWORD*>(value)->dwData;
        return 0;
    }
    HRESULT __stdcall Acquire() override {
        const std::lock_guard guard(lock);
        if (acquired) {
            return 1;  // S_FALSE: it was already
        }
        acquired = true;
        events.clear();
        return 0;
    }
    HRESULT __stdcall Unacquire() override {
        const std::lock_guard guard(lock);
        const HRESULT result = acquired ? 0 : 1;
        acquired = false;
        return result;
    }
    HRESULT __stdcall GetDeviceState(DWORD, void*) override { return static_cast<HRESULT>(0x80004001); }
    // Without `data` the events are only counted (and dropped, but for DIGDD_PEEK).
    HRESULT __stdcall GetDeviceData(DWORD, DIDEVICEOBJECTDATA* data, DWORD* count, DWORD flags) override {
        const std::lock_guard guard(lock);
        if (!acquired) {
            return DIERR_NOTACQUIRED;
        }
        const std::size_t given = *count < events.size() ? *count : events.size();
        for (std::size_t k = 0; data != nullptr && k < given; ++k) {
            data[k] = events[k];
        }
        if ((flags & DIGDD_PEEK) == 0) {
            events.erase(events.begin(), events.begin() + static_cast<std::ptrdiff_t>(given));
        }
        *count = static_cast<DWORD>(given);
        const HRESULT result = lost ? kBufferOverflow : 0;
        lost = false;
        return result;
    }
    HRESULT __stdcall SetDataFormat(const DIDATAFORMAT*) override { return 0; }  // (the mouse's, the only one)
    HRESULT __stdcall SetEventNotification(HANDLE event) override {
        changed = event;
        return 0;
    }
    HRESULT __stdcall SetCooperativeLevel(HWND, DWORD) override { return 0; }
};

struct DirectInput final : IDirectInputA {
    ULONG references = 1;
    virtual ~DirectInput() = default;
    HRESULT __stdcall QueryInterface(REFIID, void** object) override {
        *object = nullptr;
        return static_cast<HRESULT>(0x80004002);
    }
    ULONG __stdcall AddRef() override { return ++references; }
    ULONG __stdcall Release() override {
        const ULONG left = --references;
        if (left == 0) {
            delete this;
        }
        return left;
    }
    HRESULT __stdcall CreateDevice(REFGUID, IDirectInputDeviceA** result, IUnknown*) override {
        *result = new Mouse;
        return 0;
    }
};

}  // namespace
}  // namespace s3re::portable

HRESULT __stdcall DirectInputCreateA(HINSTANCE, DWORD, IDirectInputA** result, IUnknown*) {
    *result = new s3re::portable::DirectInput;
    return 0;
}
