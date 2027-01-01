#pragma once

// Reads a lobby message's fields one after the other (Dirk\lobby.cpp).

#include "game/framework/framework_layout.h"
#include "game/net/message_bytes.h"
#include "game/texts.h"
#include "system/compiler.h"

#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {
void Lobby_ThrowDataError(const std::string* text, const std::string* file, std::int32_t line);
}  // namespace s3re::game

namespace s3re::game::lobby_message {

// A failed ASSERT of Dirk\lobby.cpp.
[[noreturn]] inline void Fail(const GameText& condition, std::int32_t line) {
    const std::string text(condition.c_str());
    const std::string file(texts::kLobbyFile.c_str());
    Lobby_ThrowDataError(&text, &file, line);
    S3RE_UNREACHABLE();
}

class Reader {
public:
    Reader(framework::CLMGeneric* message, std::uint32_t offset) : message_(message), offset_(offset) {}

    // (signed: the offset may pass the end)
    bool AtEnd() const { return static_cast<std::int32_t>(offset_) >= static_cast<std::int32_t>(message_->GetSize()); }
    std::string Text() {
        std::string text(MessageAs<char>(At()));
        offset_ += static_cast<std::uint32_t>(text.size()) + 1;
        return text;
    }
    std::uint32_t Dword() {
        std::uint32_t value;
        std::memcpy(&value, At(), sizeof(value));
        offset_ += sizeof(value);
        return value;
    }
    void Skip(std::uint32_t bytes) { offset_ += bytes; }

private:
    std::uint8_t* At() const { return message_->GetData()->CheckedAt(offset_); }

    framework::CLMGeneric* message_;
    std::uint32_t offset_;
};

}  // namespace s3re::game::lobby_message
