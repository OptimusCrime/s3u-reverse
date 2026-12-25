// The decoder for the game's films: Indeo Video Interactive 5, as far as the 22 films use it
// (320x240, one luma and one chroma band, no scalability). Compared picture by picture with the
// game's own codec, ir50_32.dll (tools/check_films.py).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace s3re::films {

// One plane of a picture; 0 is mid grey (the format's samples are signed).
struct Plane {
    int width = 0;
    int height = 0;
    int stride = 0;
    std::vector<std::int16_t> samples;

    const std::int16_t* Row(int y) const { return samples.data() + static_cast<std::size_t>(y) * stride; }
    std::int16_t* Row(int y) { return samples.data() + static_cast<std::size_t>(y) * stride; }
};

// Luma in full size and the two chroma planes in a quarter of its width and height.
struct Picture {
    std::array<Plane, 3> planes;  // Y, U, V
};

class Indeo5Decoder {
public:
    Indeo5Decoder();
    ~Indeo5Decoder();

    // Decodes the next frame of the film. False: the frame is damaged or uses a part of the format
    // that no film of the game does; the picture stays the last one.
    bool Decode(std::span<const std::uint8_t> frame);

    // The picture after the last frame (null before the first).
    const Picture* Current() const;

private:
    struct State;
    std::unique_ptr<State> state_;
};

}  // namespace s3re::films
