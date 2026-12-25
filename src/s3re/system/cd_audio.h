#pragma once

// The parameters of the commands that play an audio CD (g_importMciSendCommandA).

#include <cstdint>

namespace s3re::cd_audio {

#pragma pack(push, 1)  // as Windows declares them
struct OpenParameters {
    void* callback;  // the window told of the command's end
    std::uint32_t device;
    const char* deviceType;
    const char* elementName;
    const char* alias;
};
struct PlayParameters {
    void* callback;
    std::uint32_t from;
    std::uint32_t to;
};
struct SetParameters {
    void* callback;
    std::uint32_t timeFormat;
    std::uint32_t audio;
};
struct StatusParameters {
    void* callback;
    std::uintptr_t result;
    std::uint32_t item;
    std::uint32_t track;
};
#pragma pack(pop)

}  // namespace s3re::cd_audio
