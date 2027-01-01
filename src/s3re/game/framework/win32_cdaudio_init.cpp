// The start of the CD music player.

#include "game/framework/framework_layout.h"
#include "game/framework/win32_cdaudio_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "game/call.h"
#include "game/framework/exceptions.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
#include <memory>

namespace s3re::game {

namespace {

using framework::CCDAudio;

constexpr std::uint32_t kAfterSecondCatch =
    0x00615716;  // (an address in the original: what Init returned after a failed time format)

// Creates the window and opens the device; an error leaves the device closed.
void CreateAndOpen(CCDAudio* self) {
    try {
        self->CreateCallbackWindow();
        self->Open();
    } catch (framework::CMCIException* caught) {
        const std::unique_ptr<framework::CMCIException> owned(caught);
    }
}

}  // namespace

// Opens the CD drive for the game's CD music at startup: creates the hidden window that receives the MCI notifications,
// opens the MCI "cdaudio" device and sets its time format to tracks; an MCI error leaves the CD music off (probably the
// normal case without a music CD).
std::uint32_t framework::CCDAudio::Init(void* instance, void* notifyWindow) {
    this->notifyWindow = notifyWindow;
    this->instance = instance;
    CreateAndOpen(this);
    if (device == 0) {
        return 0;
    }
    try {
        return SetTimeFormatTMSF();
    } catch (framework::CMCIException*) {
        Close();
        return kAfterSecondCatch;
    } catch (...) {
        Close();
        throw;
    }
}

S3RE_METHOD(0x00615520, framework::CCDAudio::Init);

}  // namespace s3re::game
