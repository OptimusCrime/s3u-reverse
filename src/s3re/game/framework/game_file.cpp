#include "game/framework/game_file.h"

#include <algorithm>

namespace s3re::game::framework {

namespace {

int FlagsOf(GameFile::Mode mode) {
    switch (mode) {
    case GameFile::Mode::kRead: return system_c::kReadOnly;
    case GameFile::Mode::kWrite: return system_c::kWriteOnly | system_c::kCreate | system_c::kTruncate;
    case GameFile::Mode::kAppend: return system_c::kWriteOnly | system_c::kCreate | system_c::kAppend;
    }
    return system_c::kReadOnly;
}

}  // namespace

bool GameFile::Open(const char* name, Mode mode, bool text) {
    Close();
    number_ = system_c::Open(name, FlagsOf(mode) | (text ? system_c::kText : system_c::kBinary), system_c::kDenyNone);
    return IsOpen();
}

void GameFile::Close() {
    if (!IsOpen()) {
        return;
    }
    Write(line_.data(), static_cast<std::uint32_t>(line_.size()));
    line_.clear();
    system_c::Close(number_);
    number_ = kNoFile;
}

GameFile& GameFile::operator<<(const char* text) {
    if (IsOpen() && text != nullptr) {
        line_ += text;
    }
    return *this;
}

GameFile& GameFile::EndLine() {
    if (IsOpen()) {
        line_ += '\n';
        Write(line_.data(), static_cast<std::uint32_t>(line_.size()));
        line_.clear();
    }
    return *this;
}

void GameFile::Write(const void* data, std::uint32_t size) {
    if (IsOpen() && size != 0) {
        system_c::Write(number_, data, size);
    }
}

std::int32_t GameFile::Read(void* data, std::uint32_t size) {
    return IsOpen() ? std::max(system_c::Read(number_, data, size), 0) : 0;
}

void GameFile::MoveTo(std::int32_t place) {
    if (IsOpen()) {
        system_c::Seek(number_, place, SEEK_SET);
    }
}

std::int32_t GameFile::Size() {
    return IsOpen() ? system_c::Seek(number_, 0, SEEK_END) : 0;
}

}  // namespace s3re::game::framework
