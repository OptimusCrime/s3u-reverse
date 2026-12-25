// The files of the films and voices (avi_file.h). Both are RIFF files: chunks of a four-letter
// name, a size and the data, filled up to an even size; a LIST is a chunk of chunks.

#include "host/films/avi_file.h"

#include <cstring>
#include <functional>
#include <string_view>

namespace s3re::films {
namespace {

std::uint32_t Word32(std::span<const std::uint8_t> data, std::size_t at) {
    std::uint32_t value = 0;
    if (at + 4 <= data.size()) {
        std::memcpy(&value, data.data() + at, 4);
    }
    return value;
}
std::uint32_t Word16(std::span<const std::uint8_t> data, std::size_t at) { return Word32(data, at) & 0xffff; }

std::string_view NameAt(std::span<const std::uint8_t> file, std::size_t at) {
    return {reinterpret_cast<const char*>(file.data()) + at, 4};
}

using ChunkFn = std::function<void(std::string_view name, std::size_t offset, std::size_t size)>;

// Every chunk between begin and end, also those in lists (whose names are the lists' own).
void ForEachChunk(std::span<const std::uint8_t> file, std::size_t begin, std::size_t end, const ChunkFn& each) {
    constexpr std::size_t kHeader = 8;
    while (begin + kHeader <= end) {
        const std::string_view name = NameAt(file, begin);
        const std::size_t data = begin + kHeader;
        std::size_t size = Word32(file, begin + 4);
        if (size > end - data) {
            size = end - data;  // (a file cut off)
        }
        if (name == "LIST" && size >= 4) {
            each(NameAt(file, data), data + 4, 0);
            ForEachChunk(file, data + 4, data + size, each);
        } else {
            each(name, data, size);
        }
        begin = data + size + (size & 1);
    }
}

bool IsRiff(std::span<const std::uint8_t> file, std::string_view kind) {
    return file.size() >= 12 && NameAt(file, 0) == "RIFF" && NameAt(file, 8) == kind;
}

// 1 (the voices) or 2 (the films) for 16-bit PCM, the only format the game's files have; else 0.
std::uint32_t Channels(std::span<const std::uint8_t> file, std::size_t format) {
    constexpr std::uint32_t kPcm = 1;
    const std::uint32_t channels = Word16(file, format + 2);
    const bool usable = Word16(file, format) == kPcm && Word16(file, format + 14) == 16 && channels <= 2;
    return usable ? channels : 0;
}

void AppendStereo(Sound& sound, std::span<const std::uint8_t> file, std::size_t offset, std::size_t size) {
    const std::size_t old = sound.samples.size();
    sound.samples.resize(old + size / 4 * 2);
    std::memcpy(sound.samples.data() + old, file.data() + offset, size / 4 * 4);
}

void AppendMono(Sound& sound, std::span<const std::uint8_t> file, std::size_t offset, std::size_t size) {
    for (std::size_t at = offset; at + 2 <= offset + size; at += 2) {
        std::int16_t sample;
        std::memcpy(&sample, file.data() + at, 2);
        sound.samples.insert(sound.samples.end(), 2, sample);
    }
}

}  // namespace

std::optional<Film> ReadFilm(std::vector<std::uint8_t> file) {
    if (!IsRiff(file, "AVI ")) {
        return std::nullopt;
    }
    Film film;
    enum class Stream { kNone, kPictures, kSound, kOther } stream = Stream::kNone;
    bool isIndeo = false;
    bool usable = true;
    bool inPictures = false;
    // Streams are numbered in the order of their headers; a data chunk is "00iv", "00db", "01wb".
    int streams = 0;
    int pictureStream = -1;
    int soundStream = -1;
    ForEachChunk(file, 12, file.size(), [&](std::string_view name, std::size_t offset, std::size_t size) {
        if (name == "avih") {
            film.microsecondsPerFrame = Word32(file, offset);
        } else if (name == "strh" && size >= 8) {
            const std::string_view type = NameAt(file, offset);
            stream = Stream::kOther;
            if (type == "vids") {
                stream = Stream::kPictures;
                pictureStream = streams;
            } else if (type == "auds") {
                stream = Stream::kSound;
                soundStream = streams;
            }
            ++streams;
        } else if (name == "strf" && stream == Stream::kPictures && size >= 20) {
            film.width = static_cast<int>(Word32(file, offset + 4));
            film.height = static_cast<int>(Word32(file, offset + 8));
            isIndeo = NameAt(file, offset + 16) == "IV50";
        } else if (name == "strf" && stream == Stream::kSound && size >= 16) {
            film.sound.rate = Word32(file, offset + 4);
            usable = usable && Channels(file, offset) == 2;
        } else if (name == "movi") {
            inPictures = true;
        } else if (name == "idx1") {
            inPictures = false;
        } else if (inPictures && name[0] >= '0' && name[0] <= '9' && name[1] >= '0' && name[1] <= '9') {
            const int number = (name[0] - '0') * 10 + (name[1] - '0');
            if (number == pictureStream) {
                film.frames.push_back({offset, size});
            } else if (number == soundStream) {
                AppendStereo(film.sound, file, offset, size);
            }
        }
    });
    if (!isIndeo || !usable || film.microsecondsPerFrame == 0) {
        return std::nullopt;
    }
    film.file = std::move(file);
    return film;
}

std::optional<Sound> ReadWave(std::span<const std::uint8_t> file) {
    if (!IsRiff(file, "WAVE")) {
        return std::nullopt;
    }
    Sound sound;
    std::uint32_t channels = 0;
    ForEachChunk(file, 12, file.size(), [&](std::string_view name, std::size_t offset, std::size_t size) {
        if (name == "fmt " && size >= 16) {
            sound.rate = Word32(file, offset + 4);
            channels = sound.rate != 0 ? Channels(file, offset) : 0;
        } else if (name == "data" && channels != 0) {
            (channels == 2 ? AppendStereo : AppendMono)(sound, file, offset, size);
        }
    });
    return channels != 0 ? std::optional(std::move(sound)) : std::nullopt;
}

}  // namespace s3re::films
