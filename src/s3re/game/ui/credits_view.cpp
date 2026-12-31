// The credits dialog's view, the reading of its text and the reports of errors to the debugger (Blue Byte's
// Credits\cpp_exo_text__diverses.h, cmy_scanning.cpp); classes in ui/credits_text.h.

#include "game/framework/framework_layout.h"
#include "game/framework/game_file.h"
#include "game/framework/surface_access.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/credits_text.h"
#include "registration.h"
#include "msvc6/string.h"
#include "system/clock.h"
#include "system/drawing.h"
#include "system/program.h"

#include <cstdint>
#include <string>
#include <utility>

namespace s3re::game::credits {

std::string ReadText(const char* name);
std::unique_ptr<TextLayout> LayOut(const char* file, void* dc, std::int32_t width);

namespace {

using framework::GameFile;

constexpr std::uint32_t kObjFont = 6;
// The source lines of the original's reports.
constexpr std::uint32_t kLineFileMissing = 0x15;
constexpr std::uint32_t kLineReadError = 0x1c;
constexpr std::uint32_t kLineTokenize = 0x1ad;

std::int32_t Now() { return static_cast<std::int32_t>(MillisecondsSinceStart()); }  // cmy::impuls::Now 0x59f2b0

void Report(const GameText& what, const std::string& message, const char* file, std::uint32_t line) {
    TellDebugger((what.c_str() + message + file + ' ' + std::to_string(line) + '\n').c_str());
}

// Gives the drawing surface its font back.
class FontKeeper {
public:
    explicit FontKeeper(void* dc) : dc_(dc), font_(UsedForDrawing(dc, kObjFont)) {}
    ~FontKeeper() {
        if (font_ != nullptr) {
            UseForDrawing(dc_, font_);
        }
    }
    FontKeeper(const FontKeeper&) = delete;
    FontKeeper& operator=(const FontKeeper&) = delete;

private:
    void* dc_;
    void* font_;
};

}  // namespace

S3RE_FUNCTION(0x0059e7d0, ThrowCreditsError);
S3RE_FUNCTION(0x0059fcd0, ReadText);
S3RE_FUNCTION(0x005a1f70, LayOut);
S3RE_METHOD(0x005a3fc0, CreditsView::Init);
S3RE_METHOD(0x005a4160, CreditsView::Draw);

void ThrowCreditsError(const char* message, const char* file, std::uint32_t line) {
    Report(texts::kCreatingException, message, file, line);
    throw CreditsError{};
}

// Purpose: Reads a whole file into memory (the credits text).
std::string ReadText(const char* name) {
    GameFile file;
    if (!file.Open(name, GameFile::Mode::kRead, true)) {
        ThrowCreditsError(texts::kFileStuckMissing.c_str(), texts::kCreditsScanningSource.c_str(), kLineFileMissing);
    }
    std::string text(static_cast<std::size_t>(file.Size()), '\0');
    file.MoveTo(0);
    const std::int32_t read = file.Read(text.data(), static_cast<std::uint32_t>(text.size()));
    if (read < 0) {
        ThrowCreditsError(texts::kFileStuckReadError.c_str(), texts::kCreditsScanningSource.c_str(), kLineReadError);
    }
    text.resize(static_cast<std::size_t>(read));  // (fewer than the file's: its line breaks are one byte each)
    return text;
}

// Purpose: Reads the credits text file and lays it out into pieces for a screen of this width.
std::unique_ptr<TextLayout> LayOut(const char* file, void* dc, std::int32_t width) {
    try {
        const std::string text = ReadText(file);
        const FontKeeper keeper(dc);
        auto layout = std::make_unique<TextLayout>();
        const auto measure = [dc](TextPiece& piece) { piece.Measure(dc); };
        Scanner scanner(text);
        while (scanner.Next()) {
            for (const std::string_view token : {scanner.Blank(), scanner.Token()}) {
                if (!token.empty()) {
                    layout->AddToken(token, width, measure);
                }
            }
        }
        return layout;
    } catch (const CreditsError&) {
        Report(texts::kCaughtCmy, std::string(texts::kTokenize.c_str()) + texts::kColonSpace.c_str(),
               texts::kCreditsTextSource.c_str(), kLineTokenize);
        throw;
    }
}

// Purpose: Prepares the credits view on the dialog's surface: its size, the credits text laid out (the game's folder +
// "data.dat"), the scrolling started.
void CreditsView::Init(framework::CSurface* surface) {
    surface_ = surface;
    const std::int32_t now = Now();
    ddraw::SurfaceDesc desc{};
    desc.size = sizeof(desc);
    ddraw::GetSurfaceDescChecked(surface, &desc);
    width_ = static_cast<std::int32_t>(desc.width);
    height_ = static_cast<std::int32_t>(desc.height);
    ddraw::DeviceContext dc;
    ddraw::GetDCChecked(surface, &dc);
    const msvc6::String path = g_gameFolder.get() + texts::kCreditsFileName.c_str();
    scroller_ = std::make_unique<Scroller>(LayOut(path.CStr(), dc, width_), now);
    ddraw::ReleaseDCChecked(surface, dc);
}

// Purpose: Draws one frame of the credits: advances the scrolling by the time and draws the visible text onto the
// dialog's surface.
void CreditsView::Draw() {
    ddraw::DeviceContext dc;
    ddraw::GetDCChecked(surface_, &dc);
    scroller_->Update(Now());
    scroller_->Draw(dc, width_, height_);
    ddraw::ReleaseDCChecked(surface_, dc);
}

}  // namespace s3re::game::credits
