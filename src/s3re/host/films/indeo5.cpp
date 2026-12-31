// The Indeo 5 decoder (indeo5.h).
//
// A frame: a header, then the three planes; a plane is a header and one tile; a tile is the
// descriptions of all its macroblocks followed by the coefficients of all their blocks. A block is
// the difference to the last kept picture, moved by the macroblock's vector, or stands for itself.

#include "host/films/indeo5.h"

#include "host/films/indeo5_tables.h"

#include <algorithm>
#include <optional>

namespace s3re::films {
namespace {

constexpr int kSteps = 24;  // quantiser steps

enum class FrameType { kOwn = 0, kChange = 1, kScalable = 2, kNotKept = 3, kRepeat = 4 };

// Bits, the lowest of each byte first. Reading past the end gives zeros and is remembered.
class BitReader {
public:
    explicit BitReader(std::span<const std::uint8_t> data) : data_(data) {}

    std::uint32_t Bits(int count) {
        std::uint32_t value = 0;
        for (int k = 0; k < count; ++k) {
            value |= Bit() << k;
        }
        return value;
    }
    std::uint32_t Bit() {
        const std::size_t at = position_ >> 3;
        const std::uint32_t bit = at < data_.size() ? (data_[at] >> (position_ & 7)) & 1u : 0u;
        ++position_;
        return bit;
    }
    void Align() { position_ = (position_ + 7) & ~std::size_t{7}; }
    bool Overrun() const { return position_ > data_.size() * 8; }

private:
    std::span<const std::uint8_t> data_;
    std::size_t position_ = 0;
};

int ReadSymbol(BitReader& reader, const tables::CodeBook& book) {
    int first = 0;
    int row = 0;
    while (row < book.rows - 1 && reader.Bit() != 0) {
        first += 1 << book.bits[static_cast<std::size_t>(row)];
        ++row;
    }
    int within = 0;
    for (int k = 0; k < book.bits[static_cast<std::size_t>(row)]; ++k) {
        within = within * 2 + static_cast<int>(reader.Bit());  // the highest bit first
    }
    return first + within;
}

// 0, 1, -1, 2, -2, ...
int Signed(int symbol) { return (symbol & 1) != 0 ? (symbol + 1) / 2 : -(symbol / 2); }

std::optional<tables::CodeBook> ReadCodeBook(BitReader& reader, bool given,
                                             const std::array<tables::CodeBook, 8>& books) {
    if (!given) {
        return books[7];
    }
    const std::uint32_t which = reader.Bits(3);
    if (which != 7) {
        return books[which];
    }
    tables::CodeBook own{};
    own.rows = static_cast<int>(reader.Bits(4));
    for (int k = 0; k < own.rows; ++k) {
        own.bits[static_cast<std::size_t>(k)] = static_cast<std::uint8_t>(reader.Bits(4));
    }
    if (own.rows == 0) {
        return std::nullopt;
    }
    return own;
}

// What each coefficient symbol means.
struct RunValue {
    enum class Kind : std::uint8_t { kValue, kEnd, kEscape } kind = Kind::kValue;
    std::uint8_t run = 0;
    std::int16_t value = 0;
};
using RunValues = std::array<RunValue, 256>;

RunValues Expand(const tables::RunValueMap& map) {
    RunValues meanings{};  // by number
    meanings[0].kind = RunValue::Kind::kEnd;
    meanings[1].kind = RunValue::Kind::kEscape;
    std::size_t number = 2;
    for (std::size_t run = 0; map.limits[run] != 0; ++run) {
        const int limit = map.limits[run];
        for (int value = -limit; value <= limit; ++value) {
            if (value != 0) {
                meanings[number++] = {RunValue::Kind::kValue, static_cast<std::uint8_t>(run + 1),
                                      static_cast<std::int16_t>(value)};
            }
        }
    }
    RunValues symbols{};
    for (std::size_t symbol = 0; symbol < symbols.size(); ++symbol) {
        symbols[symbol] = meanings[map.meaning[symbol]];
    }
    return symbols;
}

const RunValues& MapOf(std::size_t which) {
    static const std::array<RunValues, 9> maps = [] {
        std::array<RunValues, 9> all{};
        for (std::size_t k = 0; k < all.size(); ++k) {
            all[k] = Expand(tables::kRunValueMaps[k]);
        }
        return all;
    }();
    return maps[which];
}

// --- the slant transform -------------------------------------------------------------------------

void Butterfly(int& a, int& b) {
    const int difference = a - b;
    a += b;
    b = difference;
}

void Reflect(int& a, int& b) {
    const int first = ((a + b * 2 + 2) >> 2) + a;
    b = ((a * 2 - b + 2) >> 2) - b;
    a = first;
}

void SlantPart(int& a, int& b) {
    const int first = b + ((a * 4 - b + 4) >> 3);
    b = a + ((-a - b * 4 + 4) >> 3);
    a = first;
}

void InverseSlant(std::array<int, 8>& v) {
    int s1 = v[0], s4 = v[1], s8 = v[2], s5 = v[3], s2 = v[4], s6 = v[5], s3 = v[6], s7 = v[7];
    SlantPart(s4, s5);
    Butterfly(s1, s5);
    Butterfly(s2, s6);
    Butterfly(s7, s3);
    Butterfly(s4, s8);
    Butterfly(s1, s2);
    Reflect(s4, s3);
    Butterfly(s5, s6);
    Reflect(s8, s7);
    Butterfly(s1, s4);
    Butterfly(s2, s3);
    Butterfly(s5, s8);
    Butterfly(s6, s7);
    v = {s1, s2, s3, s4, s5, s6, s7, s8};
}

void InverseSlant(std::array<int, 4>& v) {
    int s1 = v[0], s4 = v[1], s2 = v[2], s3 = v[3];
    Butterfly(s1, s2);
    Reflect(s4, s3);
    Butterfly(s1, s4);
    Butterfly(s2, s3);
    v = {s1, s2, s3, s4};
}

// The columns first, then the rows, which also halve.
template <std::size_t N>
void InverseTransform(std::array<int, 64>& block) {
    std::array<int, N> line;
    for (std::size_t x = 0; x < N; ++x) {
        for (std::size_t y = 0; y < N; ++y) {
            line[y] = block[y * N + x];
        }
        InverseSlant(line);
        for (std::size_t y = 0; y < N; ++y) {
            block[y * N + x] = line[y];
        }
    }
    for (std::size_t y = 0; y < N; ++y) {
        std::copy_n(block.begin() + static_cast<std::ptrdiff_t>(y * N), N, line.begin());
        InverseSlant(line);
        for (std::size_t x = 0; x < N; ++x) {
            block[y * N + x] = (line[x] + 1) >> 1;
        }
    }
}

// --- the parts of a frame ------------------------------------------------------------------------

struct Macroblock {
    bool own = false;         // stands for itself (no earlier picture)
    std::uint32_t coded = 0;  // one bit per block that has coefficients
    int step = 0;             // added to the band's quantiser step
    int x = 0;                // the vector, in half or whole samples
    int y = 0;
};

// What a film says about a plane at each picture that stands for itself.
struct BandFormat {
    bool halfSamples = false;
    int macroblock = 0;
    int block = 0;
};

struct Band {
    bool empty = false;
    bool inheritVectors = false;
    bool inheritSteps = false;
    bool hasSteps = false;
    int step = 0;
    RunValues symbols{};
    tables::CodeBook book{};
};

struct BandTables {
    const std::uint8_t* weights;
    const std::uint8_t* scales;
};

BandTables TablesFor(bool luma, bool own) {
    if (luma) {
        return own ? BandTables{tables::kLumaIntraWeights.data(), tables::kLumaIntraScales.data()}
                   : BandTables{tables::kLumaInterWeights.data(), tables::kLumaInterScales.data()};
    }
    return own ? BandTables{tables::kChromaIntraWeights.data(), tables::kChromaIntraScales.data()}
               : BandTables{tables::kChromaInterWeights.data(), tables::kChromaInterScales.data()};
}

int Dequantise(int value, int weight, int scale) {
    const int q = (weight * 2 * scale) >> 9;
    if (q <= 1) {
        return value;
    }
    const int rounding = ((q ^ 1) - 1) >> 1;
    return value * q + (value > 0 ? rounding : value < 0 ? -rounding : 0);
}

void SkipExtension(BitReader& reader) {
    for (std::uint32_t length = reader.Bits(8); length != 0 && !reader.Overrun(); length = reader.Bits(8)) {
        for (std::uint32_t k = 0; k < length; ++k) {
            reader.Bits(8);
        }
    }
}

int RoundUp(int value, int to) { return (value + to - 1) / to * to; }

}  // namespace

struct Indeo5Decoder::State {
    bool hasFormat = false;
    bool hasPicture = false;
    std::array<BandFormat, 2> formats;  // luma, chroma
    int width = 0;
    int height = 0;

    // The last kept picture and the one being made. A picture that isn't kept stays in "next" and is
    // written over by the one after it.
    Picture kept;
    Picture next;
    bool showNext = false;

    FrameType type = FrameType::kOwn;
    std::uint32_t flags = 0;
    tables::CodeBook macroblockBook{};
    std::vector<Macroblock> luma;  // chroma takes over from these

    bool ReadFormat(BitReader& reader);
    bool ReadFrame(BitReader& reader);
    bool ReadBand(BitReader& reader, Band& band);
    bool ReadPlane(BitReader& reader, std::size_t plane);
    void ReadMacroblocks(BitReader& reader, const Band& band, std::size_t plane, std::vector<Macroblock>& all);
    bool ReadBlocks(BitReader& reader, const Band& band, std::size_t plane, const std::vector<Macroblock>& all);
    void Predict(std::size_t plane, int x, int y, int size, const Macroblock& macroblock,
                 std::array<int, 64>& to) const;
    int FromLuma(std::size_t plane, int step) const;
    int Columns(std::size_t plane) const;
    int Rows(std::size_t plane) const;
    int PlaneWidth(std::size_t plane) const { return plane == 0 ? width : (width + 3) / 4; }
    int PlaneHeight(std::size_t plane) const { return plane == 0 ? height : (height + 3) / 4; }
    const BandFormat& Format(std::size_t plane) const { return formats[plane == 0 ? 0 : 1]; }
};

int Indeo5Decoder::State::Columns(std::size_t plane) const {
    return RoundUp(PlaneWidth(plane), Format(plane).macroblock) / Format(plane).macroblock;
}
int Indeo5Decoder::State::Rows(std::size_t plane) const {
    return RoundUp(PlaneHeight(plane), Format(plane).macroblock) / Format(plane).macroblock;
}

// A luma vector's step in the (smaller) chroma planes.
int Indeo5Decoder::State::FromLuma(std::size_t plane, int step) const {
    const int shrink = (formats[0].macroblock >> 3) - (Format(plane).macroblock >> 3);
    return shrink == 0 ? step : (step + (step > 0 ? 1 : 0) + shrink - 1) >> shrink;
}

// The film's format, at the start of every picture that stands for itself.
bool Indeo5Decoder::State::ReadFormat(BitReader& reader) {
    constexpr std::uint32_t kHasSize = 0x01, kFullChroma = 0x02, kTransparent = 0x08, kLocked = 0x20, kTiles = 0x40;
    const std::uint32_t format = reader.Bits(8);
    if ((format & (kFullChroma | kTransparent | kLocked | kTiles)) != 0) {
        return false;
    }
    if ((format & kHasSize) != 0) {
        reader.Bits(16);
    }
    if (reader.Bits(2) != 0 || reader.Bit() != 0) {  // more than one band
        return false;
    }
    constexpr std::uint32_t k320x240 = 1;
    if (reader.Bits(4) != k320x240) {
        return false;
    }
    std::array<BandFormat, 2> read;
    for (BandFormat& band : read) {
        band.halfSamples = reader.Bit() != 0;
        const bool oneBlock = reader.Bit() != 0;
        band.block = reader.Bit() != 0 ? 4 : 8;
        band.macroblock = oneBlock ? band.block : band.block * 2;
        if (reader.Bit() != 0 || reader.Bits(2) != 0) {  // another transform; the end mark
            return false;
        }
    }
    if (read[0].block != 8 || read[1].block != 4) {
        return false;
    }
    reader.Align();
    reader.Bits(23);  // unknown
    if (reader.Bit() != 0) {
        while ((reader.Bits(16) & 0x8000) != 0 && !reader.Overrun()) {
        }
    }
    reader.Align();

    formats = read;
    width = 320;
    height = 240;
    hasFormat = true;
    for (Picture* picture : {&kept, &next}) {
        for (std::size_t plane = 0; plane < 3; ++plane) {
            Plane& p = picture->planes[plane];
            p.width = PlaneWidth(plane);
            p.height = PlaneHeight(plane);
            p.stride = Columns(plane) * Format(plane).macroblock;
            p.samples.resize(static_cast<std::size_t>(p.stride) * Rows(plane) * Format(plane).macroblock);
        }
    }
    return true;
}

bool Indeo5Decoder::State::ReadBand(BitReader& reader, Band& band) {
    constexpr std::uint32_t kEmpty = 0x01, kInheritVectors = 0x02, kHasSteps = 0x04, kInheritSteps = 0x08,
                            kCorrections = 0x10, kExtension = 0x20, kOwnMap = 0x40, kOwnBook = 0x80;
    constexpr std::uint32_t kFrameHasBandSizes = 0x80;
    const std::uint32_t bits = reader.Bits(8);
    band.empty = (bits & kEmpty) != 0;
    if (band.empty) {
        return true;
    }
    if ((flags & kFrameHasBandSizes) != 0) {
        reader.Bits(24);
    }
    band.inheritVectors = (bits & kInheritVectors) != 0;
    band.hasSteps = (bits & kHasSteps) != 0;
    band.inheritSteps = (bits & kInheritSteps) != 0 || !band.hasSteps;
    std::vector<std::uint8_t> corrections;
    if ((bits & kCorrections) != 0) {
        corrections.resize(2 * reader.Bits(8));
        for (std::uint8_t& c : corrections) {
            c = static_cast<std::uint8_t>(reader.Bits(8));
        }
    }
    band.symbols = MapOf((bits & kOwnMap) != 0 ? reader.Bits(3) : 8);
    for (std::size_t k = 0; k + 1 < corrections.size(); k += 2) {
        std::swap(band.symbols[corrections[k]], band.symbols[corrections[k + 1]]);
    }
    const std::optional<tables::CodeBook> book = ReadCodeBook(reader, (bits & kOwnBook) != 0, tables::kBlockBooks);
    if (!book) {
        return false;
    }
    band.book = *book;
    if (reader.Bit() != 0) {
        reader.Bits(16);  // a checksum
    }
    band.step = static_cast<int>(reader.Bits(5));
    if ((bits & kExtension) != 0) {
        reader.Align();
        SkipExtension(reader);
    }
    reader.Align();
    return !reader.Overrun();
}

void Indeo5Decoder::State::ReadMacroblocks(BitReader& reader, const Band& band, std::size_t plane,
                                           std::vector<Macroblock>& all) {
    constexpr std::uint32_t kStepsWithoutBlocks = 0x08;  // of the frame's flags
    const BandFormat& format = Format(plane);
    const bool alwaysSteps = plane == 0 && (flags & kStepsWithoutBlocks) != 0;
    const int blocks = format.macroblock == format.block ? 1 : 4;
    int x = 0;
    int y = 0;
    for (std::size_t k = 0; k < all.size(); ++k) {
        Macroblock& m = all[k];
        m = {};
        const Macroblock* const from = plane != 0 && k < luma.size() ? &luma[k] : nullptr;
        const auto inheritVector = [&] {
            if (from != nullptr) {
                m.x = FromLuma(plane, from->x);
                m.y = FromLuma(plane, from->y);
            }
        };
        if (reader.Bit() != 0) {  // nothing changes
            if (alwaysSteps) {
                m.step = Signed(ReadSymbol(reader, macroblockBook));
            }
            if (band.inheritVectors) {
                inheritVector();
            }
            continue;
        }
        if (band.inheritVectors && from != nullptr) {
            m.own = from->own;
        } else {
            m.own = type == FrameType::kOwn || reader.Bit() == 0;
        }
        m.coded = reader.Bits(blocks);
        if (band.hasSteps) {
            if (band.inheritSteps) {
                m.step = from != nullptr ? from->step : 0;
            } else if (m.coded != 0 || alwaysSteps) {
                m.step = Signed(ReadSymbol(reader, macroblockBook));
            }
        }
        if (m.own) {
            continue;
        }
        if (band.inheritVectors && from != nullptr) {
            inheritVector();
        } else {
            y += Signed(ReadSymbol(reader, macroblockBook));
            x += Signed(ReadSymbol(reader, macroblockBook));
            m.x = x;
            m.y = y;
        }
    }
    reader.Align();
}

// The block of the kept picture that the vector points to; half samples are averages, rounded down.
void Indeo5Decoder::State::Predict(std::size_t plane, int x, int y, int size, const Macroblock& macroblock,
                                   std::array<int, 64>& to) const {
    const Plane& from = kept.planes[plane];
    const int rows = static_cast<int>(from.samples.size()) / from.stride;
    const bool half = Format(plane).halfSamples;
    const int right = half ? macroblock.x & 1 : 0;
    const int below = half ? macroblock.y & 1 : 0;
    const int left = x + (half ? macroblock.x >> 1 : macroblock.x);
    const int top = y + (half ? macroblock.y >> 1 : macroblock.y);
    const auto at = [&](int column, int row) -> int {
        return from.Row(std::clamp(row, 0, rows - 1))[std::clamp(column, 0, from.stride - 1)];
    };
    for (int row = 0; row < size; ++row) {
        for (int column = 0; column < size; ++column) {
            const int cx = left + column;
            const int cy = top + row;
            int value = at(cx, cy);
            if (right != 0 && below != 0) {
                value = (value + at(cx + 1, cy) + at(cx, cy + 1) + at(cx + 1, cy + 1)) >> 2;
            } else if (right != 0) {
                value = (value + at(cx + 1, cy)) >> 1;
            } else if (below != 0) {
                value = (value + at(cx, cy + 1)) >> 1;
            }
            to[static_cast<std::size_t>(row * size + column)] = value;
        }
    }
}

bool Indeo5Decoder::State::ReadBlocks(BitReader& reader, const Band& band, std::size_t plane,
                                      const std::vector<Macroblock>& all) {
    const BandFormat& format = Format(plane);
    const int size = format.block;
    const int coefficients = size * size;
    const std::uint8_t* const order = size == 8 ? tables::kZigzag8.data() : tables::kZigzag4.data();
    const int columns = Columns(plane);
    const int blocks = format.macroblock == format.block ? 1 : 4;
    Plane& to = next.planes[plane];
    int lastMean = 0;  // the first coefficient of own blocks counts from the last one
    for (std::size_t k = 0; k < all.size(); ++k) {
        const Macroblock& m = all[k];
        const BandTables quantiser = TablesFor(plane == 0, m.own);
        const int scale = quantiser.scales[std::clamp(band.step + m.step, 0, kSteps - 1)];
        for (int b = 0; b < blocks; ++b) {
            const int x = static_cast<int>(k) % columns * format.macroblock + (b & 1) * size;
            const int y = static_cast<int>(k) / columns * format.macroblock + (b >> 1) * size;
            std::array<int, 64> block{};
            if ((m.coded >> b & 1) != 0) {
                int position = -1;
                for (;;) {
                    const int symbol = ReadSymbol(reader, band.book);
                    if (symbol > 255 || reader.Overrun()) {
                        return false;
                    }
                    const RunValue& meaning = band.symbols[static_cast<std::size_t>(symbol)];
                    if (meaning.kind == RunValue::Kind::kEnd) {
                        break;
                    }
                    int value = meaning.value;
                    if (meaning.kind == RunValue::Kind::kEscape) {
                        position += ReadSymbol(reader, band.book) + 1;
                        const int low = ReadSymbol(reader, band.book);
                        const int high = ReadSymbol(reader, band.book);
                        value = Signed(high << 6 | low);
                    } else {
                        position += meaning.run;
                    }
                    if (position >= coefficients) {
                        return false;
                    }
                    const std::size_t place = order[position];
                    block[place] = Dequantise(value, quantiser.weights[place], scale);
                }
                if (m.own) {
                    lastMean += block[0];
                    block[0] = lastMean;
                }
                size == 8 ? InverseTransform<8>(block) : InverseTransform<4>(block);
            } else if (m.own) {
                block.fill((lastMean + 1) >> 1);
            }
            if (!m.own) {
                std::array<int, 64> before;
                Predict(plane, x, y, size, m, before);
                for (std::size_t n = 0; n < static_cast<std::size_t>(coefficients); ++n) {
                    block[n] += before[n];
                }
            }
            for (int row = 0; row < size; ++row) {
                std::int16_t* const line = to.Row(y + row) + x;
                for (int column = 0; column < size; ++column) {
                    line[column] = static_cast<std::int16_t>(block[static_cast<std::size_t>(row * size + column)]);
                }
            }
        }
    }
    reader.Align();
    return !reader.Overrun();
}

bool Indeo5Decoder::State::ReadPlane(BitReader& reader, std::size_t plane) {
    Band band;
    if (!ReadBand(reader, band)) {
        return false;
    }
    std::vector<Macroblock> all(static_cast<std::size_t>(Columns(plane)) * Rows(plane));
    if (band.empty) {
        next.planes[plane].samples = kept.planes[plane].samples;
    } else if (reader.Bit() != 0) {  // an empty tile: nothing but the vectors taken over
        reader.Align();
        if (plane != 0 && band.inheritVectors) {
            for (std::size_t k = 0; k < all.size() && k < luma.size(); ++k) {
                all[k].x = FromLuma(plane, luma[k].x);
                all[k].y = FromLuma(plane, luma[k].y);
            }
        }
        BitReader nothing({});
        if (!ReadBlocks(nothing, band, plane, all)) {
            return false;
        }
    } else {
        if (reader.Bit() != 0 && reader.Bits(8) == 255) {  // the tile's size
            reader.Bits(24);
        }
        reader.Align();
        ReadMacroblocks(reader, band, plane, all);
        if (!ReadBlocks(reader, band, plane, all)) {
            return false;
        }
    }
    if (plane == 0) {
        luma = std::move(all);
    }
    return true;
}

bool Indeo5Decoder::State::ReadFrame(BitReader& reader) {
    constexpr std::uint32_t kStart = 0x1f;
    constexpr std::uint32_t kHasSize = 0x01, kHasChecksum = 0x10, kExtension = 0x20, kOwnBook = 0x40;
    if (reader.Bits(5) != kStart) {
        return false;
    }
    type = static_cast<FrameType>(reader.Bits(3));
    reader.Bits(8);  // the frame's number
    if (type == FrameType::kRepeat) {
        return hasPicture;
    }
    if (type == FrameType::kOwn) {
        if (!ReadFormat(reader)) {
            return false;
        }
    } else if (!hasPicture || (type != FrameType::kChange && type != FrameType::kNotKept)) {
        return false;
    }
    flags = reader.Bits(8);
    if ((flags & kHasSize) != 0) {
        reader.Bits(24);
    }
    if ((flags & kHasChecksum) != 0) {
        reader.Bits(16);
    }
    if ((flags & kExtension) != 0) {
        SkipExtension(reader);
    }
    const std::optional<tables::CodeBook> book =
        ReadCodeBook(reader, (flags & kOwnBook) != 0, tables::kMacroblockBooks);
    if (!book) {
        return false;
    }
    macroblockBook = *book;
    reader.Bits(3);
    reader.Align();
    // (the stream has the planes as Y, V, U)
    for (const std::size_t plane : {std::size_t{0}, std::size_t{2}, std::size_t{1}}) {
        if (!ReadPlane(reader, plane)) {
            return false;
        }
    }
    if (type == FrameType::kNotKept) {
        showNext = true;
    } else {
        std::swap(kept, next);
        showNext = false;
    }
    hasPicture = true;
    return true;
}

Indeo5Decoder::Indeo5Decoder() : state_(std::make_unique<State>()) {}
Indeo5Decoder::~Indeo5Decoder() = default;

bool Indeo5Decoder::Decode(std::span<const std::uint8_t> frame) {
    if (frame.empty()) {
        return state_->hasPicture;  // the picture stays
    }
    BitReader reader(frame);
    return state_->ReadFrame(reader);
}

const Picture* Indeo5Decoder::Current() const {
    if (!state_->hasPicture) {
        return nullptr;
    }
    return state_->showNext ? &state_->next : &state_->kept;
}

}  // namespace s3re::films
