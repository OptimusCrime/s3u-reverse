#pragma once

// A file the game writes or reads itself: the recording (-record, -play), the lobby's chat log and the version file.
// The original used the C++ library of its time (fstream, ofstream).

#include "game/texts.h"
#include "msvc6/system_c.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game::framework {

class GameFile {
public:
    enum class Mode {
        kRead,     // must exist
        kWrite,    // made or emptied
        kAppend,   // made if it isn't there
    };

    GameFile() = default;
    GameFile(const GameFile&) = delete;
    GameFile& operator=(const GameFile&) = delete;
    ~GameFile() { Close(); }

    bool Open(const char* name, Mode mode, bool text);
    void Close();
    bool IsOpen() const { return number_ != kNoFile; }

    // Text, written to the file at the end of each line.
    GameFile& operator<<(const char* text);
    GameFile& operator<<(const GameText& text) { return *this << text.c_str(); }
    GameFile& EndLine();

    void Write(const void* data, std::uint32_t size);
    std::int32_t Read(void* data, std::uint32_t size);  // the bytes read
    void MoveTo(std::int32_t place);
    std::int32_t Size();  // (moves to the end)

private:
    static constexpr int kNoFile = -1;

    int number_ = kNoFile;  // system_c.h's
    std::string line_;      // text that isn't in the file yet
};

}  // namespace s3re::game::framework
