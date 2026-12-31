// platform.h's fonts with FreeType (https://freetype.org) from the system's font files, on
// every system. Written to draw as Windows' GDI does, whose rules are in the comments;
// fonts_check.cpp compares the two, letter by letter.

#include "platform/platform.h"
#include "platform/sharp_letters.h"

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_ADVANCES_H
#include FT_DRIVER_H
#include FT_MODULE_H
#include FT_OUTLINE_H
#include FT_TRUETYPE_TABLES_H
#include FT_WINFONTS_H

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <map>
#include <memory>
#include <mutex>
#include <string_view>
#include <utility>

namespace s3re::platform {

namespace {

FT_Library Library() {
    static const FT_Library made = [] {
        FT_Library library = nullptr;
        FT_Init_FreeType(&library);
        // As GDI hints letters without soft edges: the fonts' own programs ask for this.
        FT_UInt hinting = TT_INTERPRETER_VERSION_35;
        FT_Property_Set(library, "truetype", "interpreter-version", &hinting);
        return library;
    }();
    return made;
}
std::recursive_mutex& Lock() {  // (of the library and everything made with it)
    static std::recursive_mutex lock;
    return lock;
}

// ---------------------------------------------------------------------------
// The fonts of this computer
// ---------------------------------------------------------------------------

struct FontFile {
    std::string name;    // of the family
    std::string family;  // the same in small letters
    bool bold = false;
    bool italic = false;
    int pixelHeight = 0;  // of a font of fixed pictures (Windows' .fon), else 0
    int pixelSize = 0;    // the same without the space above the letters
    bool usual = true;    // made for 96 dots an inch
    std::string path;
    FT_Long index = 0;
};

std::string Small(std::string_view text) {
    std::string small(text);
    for (char& letter : small) {
        letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
    }
    return small;
}

std::vector<std::filesystem::path> FontFolders() {
    std::vector<std::filesystem::path> folders{"/System/Library/Fonts", "/Library/Fonts", "/usr/share/fonts",
                                               "/usr/local/share/fonts"};
    const auto below = [&](const char* variable, std::initializer_list<const char*> names) {
        if (const char* const base = std::getenv(variable)) {
            for (const char* const name : names) {
                folders.push_back(std::filesystem::path(base) / name);
            }
        }
    };
    below("WINDIR", {"Fonts"});
    below("LOCALAPPDATA", {"Microsoft/Windows/Fonts"});
    below("HOME", {"Library/Fonts", ".local/share/fonts", ".fonts"});
    return folders;
}

void AddFonts(const std::string& path, std::vector<FontFile>* fonts) {
    FT_Long count = 1;
    for (FT_Long k = 0; k < count; ++k) {
        FT_Face face = nullptr;
        if (FT_New_Face(Library(), path.c_str(), k, &face) != 0) {
            return;
        }
        count = face->num_faces;
        FontFile font;
        font.name = face->family_name != nullptr ? face->family_name : "";
        font.family = Small(font.name);
        font.bold = (face->style_flags & FT_STYLE_FLAG_BOLD) != 0;
        font.italic = (face->style_flags & FT_STYLE_FLAG_ITALIC) != 0;
        font.path = path;
        font.index = k;
        bool wanted = FT_IS_SCALABLE(face);
        FT_WinFNT_HeaderRec header{};
        if (FT_Get_WinFNT_Header(face, &header) == 0) {
            constexpr FT_UShort kUsualResolution = 96;
            font.pixelHeight = header.pixel_height;
            font.pixelSize = header.pixel_height - header.internal_leading;
            font.usual = header.vertical_resolution == kUsualResolution;
            wanted = header.charset == FT_WinFNT_ID_CP1252 && header.pixel_height > 0;
        }
        FT_Done_Face(face);
        if (wanted) {
            fonts->push_back(std::move(font));
        }
    }
}

const std::vector<FontFile>& Fonts() {
    static const std::vector<FontFile> fonts = [] {
        std::vector<FontFile> found;
        for (const std::filesystem::path& folder : FontFolders()) {
            std::error_code error;
            constexpr auto kLinksToo = std::filesystem::directory_options::follow_directory_symlink;
            for (std::filesystem::recursive_directory_iterator at(folder, kLinksToo, error), end; at != end && !error;
                 at.increment(error)) {
                const std::string kind = Small(at->path().extension().string());
                if (kind == ".ttf" || kind == ".ttc" || kind == ".otf" || kind == ".fon") {
                    AddFonts(at->path().string(), &found);
                }
            }
        }
        return found;
    }();
    return fonts;
}

// The names Windows keeps for other fonts, and what to take where Windows' own are missing.
constexpr std::pair<std::string_view, std::string_view> kSubstitutes[] = {{"ms shell dlg", "microsoft sans serif"},
                                                                          {"ms shell dlg 2", "tahoma"},
                                                                          {"helv", "ms sans serif"},
                                                                          {"helvetica", "arial"},
                                                                          {"tms rmn", "ms serif"},
                                                                          {"times", "times new roman"}};
constexpr std::string_view kNextPictures[] = {"ms sans serif", "small fonts"};
// The free ones on Linux; the first two of each list have letters as wide as Microsoft's.
constexpr std::string_view kNextWithSerifs[] = {"liberation serif", "tinos",     "times",
                                                "nimbus roman",     "freeserif", "dejavu serif"};
constexpr std::string_view kNext[] = {"arial",     "liberation sans", "arimo",    "microsoft sans serif",
                                      "helvetica", "nimbus sans",     "freesans", "dejavu sans"};

// How often each pixel of a font of pictures is drawn to come nearest to the wish.
int TimesFor(const FontFile& font, const FontWish& wish) {
    return (std::max)(1, std::abs(wish.height) / (wish.height < 0 ? font.pixelSize : font.pixelHeight));
}

const FontFile* FindFont(std::string_view family, const FontWish& wish) {
    const FontFile* best = nullptr;
    int bestPoints = 0;
    for (const FontFile& font : Fonts()) {
        if (font.family != family) {
            continue;
        }
        int points = 1000 + (font.bold == wish.bold ? 2 : 0) + (font.italic == wish.italic ? 4 : 0);
        if (font.pixelHeight != 0) {  // the largest that is not higher than asked for, else the smallest
            const int times = TimesFor(font, wish);
            const int height = times * (wish.height < 0 ? font.pixelSize : font.pixelHeight);
            points += height <= std::abs(wish.height) ? height * 32 - times * 2 : -height * 4;
            points += font.usual ? 1 : 0;
        }
        if (points > bestPoints) {
            best = &font;
            bestPoints = points;
        }
    }
    return best;
}

// MS Sans Serif is a font of pictures with these heights, and only Windows has it. Its
// successor with outlines has nearly the same letters, and macOS has it too: taken where the
// pictures are missing, in the size the picture would have had.
struct PictureSize {
    int height = 0;      // of a line, pixels
    int pixelsAnEm = 0;  // the height without the room above for accents
};
constexpr PictureSize kSansSerifSizes[] = {{13, 11}, {16, 13}, {20, 16}, {24, 20}, {29, 24}, {37, 32}};

FontWish WithoutPictures(FontWish wish) {
    const std::string family = Small(wish.face);
    if (wish.systemDefault || (family != "ms sans serif" && family != "helv") || wish.height == 0 ||
        FindFont("ms sans serif", wish) != nullptr || FindFont("microsoft sans serif", wish) == nullptr) {
        return wish;
    }
    wish.face = "Microsoft Sans Serif";
    int height = 0;
    for (const PictureSize& size : kSansSerifSizes) {
        const int each = wish.height < 0 ? size.pixelsAnEm : size.height;
        if (each <= std::abs(wish.height) || height == 0) {
            height = each;
        }
    }
    wish.height = wish.height < 0 ? -height : height;
    return wish;
}

const FontFile* FindFont(const FontWish& wish) {
    std::string family = wish.systemDefault ? "ms shell dlg" : Small(wish.face);
    for (const auto& [name, instead] : kSubstitutes) {
        if (family == name) {
            family = instead;
        }
    }
    if (const FontFile* const found = FindFont(family, wish)) {
        return found;
    }
    if (family == "times new roman" || family == "ms serif") {
        for (const std::string_view next : kNextWithSerifs) {
            if (const FontFile* const found = FindFont(next, wish)) {
                return found;
            }
        }
    }
    // For a name that isn't there Windows takes a font of pictures if one has exactly the
    // height (none is bold), else Arial.
    for (const std::string_view next : kNextPictures) {
        const FontFile* const found = wish.bold || wish.italic ? nullptr : FindFont(next, wish);
        if (found != nullptr && TimesFor(*found, wish) == 1 &&
            std::abs(wish.height) == (wish.height < 0 ? found->pixelSize : found->pixelHeight)) {
            return found;
        }
    }
    for (const std::string_view next : kNext) {
        if (const FontFile* const found = FindFont(next, wish)) {
            return found;
        }
    }
    return Fonts().empty() ? nullptr : &Fonts().front();
}

// ---------------------------------------------------------------------------
// One font
// ---------------------------------------------------------------------------

// Code page 1252 where it differs from Unicode (the same number: no character).
constexpr std::array<std::uint16_t, 32> kFrom0x80 = {
    0x20ac, 0x0081, 0x201a, 0x0192, 0x201e, 0x2026, 0x2020, 0x2021, 0x02c6, 0x2030, 0x0160,  // raw-ok: Unicode
    0x2039, 0x0152, 0x008d, 0x017d, 0x008f, 0x0090, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022,  // raw-ok: Unicode
    0x2013, 0x2014, 0x02dc, 0x2122, 0x0161, 0x203a, 0x0153, 0x009d, 0x017e, 0x0178};         // raw-ok: Unicode

int Scaled(long units, int size, long unitsPerEm) {
    return static_cast<int>(std::lround(static_cast<double>(units) * size / unitsPerEm));
}

std::uint16_t Word(const std::vector<FT_Byte>& bytes, std::size_t at) {
    return at + 2 > bytes.size() ? std::uint16_t{0} : static_cast<std::uint16_t>(bytes[at] << 8 | bytes[at + 1]);
}

struct Rows {
    int size = 0;  // pixels an em
    int above = 0;
    int below = 0;
};

// One of the tables of a font file; empty: it has none.
std::vector<FT_Byte> TableOf(FT_Face face, FT_ULong tag) {
    FT_ULong length = 0;
    if (FT_Load_Sfnt_Table(face, tag, 0, nullptr, &length) != 0) {
        return {};
    }
    std::vector<FT_Byte> table(length);
    FT_Load_Sfnt_Table(face, tag, 0, table.data(), &length);
    return table;
}

// The font's own table of its height at every size ("VDMX"), for square pixels.
std::vector<Rows> RowsOfSizes(FT_Face face) {
    const std::vector<FT_Byte> table = TableOf(face, FT_MAKE_TAG('V', 'D', 'M', 'X'));
    const std::size_t ratios = Word(table, 4);
    for (std::size_t k = 0; k < ratios; ++k) {
        const std::size_t ratio = 6 + k * 4;
        if (ratio + 4 > table.size()) {
            break;
        }
        const int across = table[ratio + 1];
        const int first = table[ratio + 2];
        const int last = table[ratio + 3];
        // (Tahoma's table is marked as for all kinds of letters; Windows doesn't use such a one.)
        const bool isForWindows = table[ratio] != 0;
        if (!isForWindows || (across != 0 && (first > across || last < across))) {
            continue;
        }
        const std::size_t group = Word(table, 6 + ratios * 4 + k * 2);
        std::vector<Rows> rows(Word(table, group));
        for (std::size_t n = 0; n < rows.size(); ++n) {
            const std::size_t at = group + 4 + n * 6;
            rows[n] = {Word(table, at), static_cast<std::int16_t>(Word(table, at + 2)),
                       -static_cast<std::int16_t>(Word(table, at + 4))};
        }
        return rows;
    }
    return {};
}

std::vector<OutlineContour> ContoursOf(const FT_Outline& outline) {
    std::vector<OutlineContour> contours;
    int at = 0;
    for (int k = 0; k < outline.n_contours; ++k) {
        OutlineContour contour;
        for (; at <= outline.contours[k]; ++at) {
            contour.push_back({static_cast<int>(outline.points[at].x), static_cast<int>(outline.points[at].y),
                               FT_CURVE_TAG(outline.tags[at]) == FT_CURVE_TAG_ON});
        }
        if (!contour.empty()) {
            contours.push_back(std::move(contour));
        }
    }
    return contours;
}

ThinParts ThinPartsOf(const FT_Outline& outline) {
    return {(outline.flags & FT_OUTLINE_IGNORE_DROPOUTS) == 0, (outline.flags & FT_OUTLINE_SMART_DROPOUTS) != 0,
            (outline.flags & FT_OUTLINE_INCLUDE_STUBS) != 0};
}

// The font's own widths of its letters at this size ("hdmx"); empty: not for this size.
std::vector<FT_Byte> WidthsOfSize(FT_Face face, int size) {
    const std::vector<FT_Byte> table = TableOf(face, FT_MAKE_TAG('h', 'd', 'm', 'x'));
    const std::size_t each = static_cast<std::size_t>(Word(table, 4)) << 16 | Word(table, 6);
    for (std::size_t k = 0; k < Word(table, 2); ++k) {
        const std::size_t at = 8 + k * each;
        if (at + each > table.size() || each < 2) {
            break;
        }
        if (table[at] == size) {
            return {table.begin() + static_cast<std::ptrdiff_t>(at + 2),
                    table.begin() + static_cast<std::ptrdiff_t>(at + each)};
        }
    }
    return {};
}

class FreeTypeFont final : public Font {
public:
    explicit FreeTypeFont(const FontWish& asked) {
        const std::lock_guard guard(Lock());
        const FontWish wish = WithoutPictures(asked);
        file_ = FindFont(wish);
        if (file_ == nullptr) {
            return;
        }
        FT_New_Face(Library(), file_->path.c_str(), file_->index, &sharp_);
        madeBold_ = wish.bold && !file_->bold && !wish.systemDefault;
        madeItalic_ = wish.italic && !file_->italic && !wish.systemDefault;
        if (file_->pixelHeight != 0) {
            UsePictures(wish);
        } else {
            FT_New_Face(Library(), file_->path.c_str(), file_->index, &smooth_);
            UseOutlines(wish);
        }
    }
    ~FreeTypeFont() override {
        const std::lock_guard guard(Lock());
        FT_Done_Face(sharp_);
        FT_Done_Face(smooth_);
    }

    std::string Name() const override { return file_ == nullptr ? "" : file_->name; }
    const FontMetrics& Metrics() const override { return metrics_; }

    const Glyph& Shape(unsigned char character, bool smooth) override {
        const std::lock_guard guard(Lock());
        const auto [it, added] = shapes_[smooth ? 1 : 0].try_emplace(character);
        if (added) {
            Draw(character, smooth, &it->second);
        }
        return it->second;
    }

    // From the font's own units, scaled to the size; none between a typographic quote and a letter.
    int PairSpace(unsigned char first, unsigned char second) const override {
        const auto isQuote = [](unsigned char letter) { return letter >= 0x91 && letter <= 0x94; };  // raw-ok
        const auto isLetter = [&](unsigned char letter) {
            return letter != ' ' && letter != 0xa0 && !isQuote(letter);  // raw-ok
        };
        const bool atQuote = (isQuote(first) && isLetter(second)) || (isLetter(first) && isQuote(second));
        if (size_ == 0 || atQuote || !FT_HAS_KERNING(sharp_)) {
            return 0;
        }
        const std::lock_guard guard(Lock());
        FT_Vector space{};
        FT_Get_Kerning(sharp_, IndexOf(first), IndexOf(second), FT_KERNING_UNSCALED, &space);
        return Scaled(space.x, size_, sharp_->units_per_EM);
    }

private:
    // A .fon file's font: as it is, or each pixel several times for larger sizes.
    void UsePictures(const FontWish& wish) {
        FT_WinFNT_HeaderRec header{};
        FT_Get_WinFNT_Header(sharp_, &header);
        FT_Select_Size(sharp_, 0);
        FT_Set_Charmap(sharp_, sharp_->charmaps[0]);  // (its only one, by Windows' letters)
        times_ = TimesFor(*file_, wish);
        const int height = header.pixel_height * times_;
        const int ascent = header.ascent * times_;
        const int line = (std::max)(1, header.pixel_height / 12);
        const int lineGap = (std::min)(line, 2);
        const int bold = madeBold_ ? 1 : 0;  // (each letter is wider by one pixel of the picture)
        metrics_ = {height,
                    ascent,
                    height - ascent,
                    header.external_leading * times_,
                    (header.avg_width + bold) * times_,
                    (header.max_width + bold) * times_,
                    ascent + lineGap * times_,
                    line * times_,
                    bold};
    }

    void UseOutlines(const FontWish& wish) {
        const auto* const os2 = static_cast<const TT_OS2*>(FT_Get_Sfnt_Table(sharp_, FT_SFNT_OS2));
        const auto* const across = static_cast<const TT_HoriHeader*>(FT_Get_Sfnt_Table(sharp_, FT_SFNT_HHEA));
        const auto* const line = static_cast<const TT_Postscript*>(FT_Get_Sfnt_Table(sharp_, FT_SFNT_POST));
        const int units = sharp_->units_per_EM;
        const long above = os2 != nullptr ? os2->usWinAscent : sharp_->ascender;
        const long below = os2 != nullptr ? os2->usWinDescent : -sharp_->descender;
        const std::vector<Rows> rows = RowsOfSizes(sharp_);
        Rows low;  // instead of the rows of its size
        const auto rowsAt = [&](int size) {
            if (low.size != 0 && low.size == size) {
                return low;
            }
            for (const Rows& row : rows) {
                if (row.size == size) {
                    return row;
                }
            }
            return Rows{size, Scaled(above, size, units), Scaled(below, size, units)};
        };
        constexpr int kDefaultSize = 11;  // (the dialogs' font: 8 points)
        size_ = wish.systemDefault ? kDefaultSize : -wish.height;
        // The first with lines of this height, else the last below it. (A larger size can have lower lines.)
        if (size_ <= 0) {
            const int height = wish.height == 0 ? 16 : wish.height;
            size_ = 1;
            const bool inTable =
                std::any_of(rows.begin(), rows.end(), [&](const Rows& row) { return row.above + row.below <= height; });
            if (!inTable) {  // no table, or lines lower than its sizes have: exactly as high as asked for
                size_ = rows.empty()
                            ? (std::max)(1, Scaled(units, height, above + below))
                            : std::clamp(static_cast<int>(height * units / (above + below)), 1, rows.front().size - 1);
                low = {size_, Scaled(above, height, above + below), Scaled(below, height, above + below)};
            }
            for (int size = 2; inTable && size <= 2 * height; ++size) {
                const Rows row = rowsAt(size);
                if (row.above + row.below <= height) {
                    size_ = size;
                }
                if (row.above + row.below == height) {
                    break;
                }
            }
        }
        FT_Set_Pixel_Sizes(sharp_, 0, static_cast<FT_UInt>(size_));
        FT_Set_Pixel_Sizes(smooth_, 0, static_cast<FT_UInt>(size_));
        widths_ = WidthsOfSize(sharp_, size_);
        plainFrom_ = TableOf(sharp_, FT_MAKE_TAG('L', 'T', 'S', 'H'));
        const Rows row = rowsAt(size_);
        const long gap =
            across == nullptr
                ? 0
                : (std::max)(0L, across->Line_Gap - (above + below - (across->Ascender - across->Descender)));
        metrics_ = {row.above + row.below,
                    row.above,
                    row.below,
                    Scaled(gap, size_, units),
                    Scaled(os2 != nullptr ? os2->xAvgCharWidth : units / 2, size_, units),
                    Scaled(sharp_->bbox.xMax - sharp_->bbox.xMin, size_, units),
                    row.above + 1,
                    1,
                    0};
        if (madeBold_) {
            ++metrics_.averageWidth;
            ++metrics_.widestWidth;
        }
        if (line != nullptr) {
            metrics_.underlineTop = row.above - Scaled(line->underlinePosition, size_, units);
            metrics_.underlineHeight = (std::max)(1, Scaled(line->underlineThickness, size_, units));
        }
    }

    FT_UInt IndexOf(unsigned char character) const {
        const bool byUnicode = file_->pixelHeight == 0;
        const FT_ULong code =
            byUnicode && character >= 0x80 && character < 0xa0 ? kFrom0x80[character - 0x80] : character;  // raw-ok
        return FT_Get_Char_Index(sharp_, code);
    }

    // The set pixels, twice a pixel apart when the font has to be made bold. Windows cuts off
    // what is above or below the line (accents on capitals in small sizes).
    void KeepShape(const PixelShape& shape, Glyph* glyph) const {
        const int bold = madeBold_ ? 1 : 0;
        int left = shape.width + bold;
        int right = 0;
        int top = shape.height;
        int bottom = 0;
        const auto isSet = [&](int x, int y) {
            const int row = shape.height - 1 - y;
            return shape.At(x, row) || (bold != 0 && shape.At(x - 1, row));
        };
        const int lineTop = metrics_.ascent - (shape.bottom + shape.height);  // of the shape's first row
        for (int y = (std::max)(0, -lineTop); y < (std::min)(shape.height, metrics_.height - lineTop); ++y) {
            for (int x = 0; x < shape.width + bold; ++x) {
                if (isSet(x, y)) {
                    left = (std::min)(left, x);
                    right = (std::max)(right, x + 1);
                    top = (std::min)(top, y);
                    bottom = y + 1;
                }
            }
        }
        if (left >= right) {
            return;
        }
        glyph->left = shape.left + left;
        glyph->top = lineTop + top;
        glyph->width = right - left;
        glyph->height = bottom - top;
        for (int y = top; y < bottom; ++y) {
            for (int x = left; x < right; ++x) {
                glyph->coverage.push_back(isSet(x, y) ? 255 : 0);
            }
        }
    }

    // How far it is to the next letter: from the font's tables, else as fitted to the pixels.
    int AdvanceOf(FT_UInt index) const {
        if (index < widths_.size()) {
            return widths_[index];
        }
        const std::size_t plain = 4 + static_cast<std::size_t>(index);  // (from this size on: simply scaled)
        if (plain < plainFrom_.size() && size_ >= plainFrom_[plain]) {
            return Scaled(AdvanceUnits(index), size_, sharp_->units_per_EM);
        }
        return static_cast<int>(sharp_->glyph->advance.x >> 6) * times_;
    }
    long AdvanceUnits(FT_UInt index) const {
        FT_Fixed units = 0;
        FT_Get_Advance(sharp_, index, FT_LOAD_NO_SCALE, &units);
        return units;
    }

    void Draw(unsigned char character, bool smooth, Glyph* glyph) {
        const bool isCharacter =
            character < 0x80 || character >= 0xa0 || kFrom0x80[character - 0x80] != character;  // raw-ok
        if (sharp_ == nullptr || !isCharacter) {
            return;
        }
        const FT_UInt index = IndexOf(character);
        // (The distance to the next letter is the one without soft edges in both cases.)
        FT_Load_Glyph(sharp_, index, FT_LOAD_TARGET_MONO);
        glyph->advance = AdvanceOf(index) + (madeBold_ ? 1 : 0);
        FT_Face face = sharp_;
        if (smooth && smooth_ != nullptr) {
            face = smooth_;
            FT_Load_Glyph(face, index, FT_LOAD_TARGET_NORMAL);
        }
        FT_GlyphSlot slot = face->glyph;
        if (slot->format == FT_GLYPH_FORMAT_OUTLINE) {
            if (madeItalic_) {
                FT_Matrix slant{0x10000, 0x5700, 0, 0x10000};  // raw-ok: 16.16 numbers, about 19 degrees
                FT_Outline_Transform(&slot->outline, &slant);
            }
            if (face == sharp_) {
                KeepShape(SharpLetter(ContoursOf(slot->outline), ThinPartsOf(slot->outline)), glyph);
                return;
            }
            FT_Render_Glyph(slot, FT_RENDER_MODE_NORMAL);
        }
        const FT_Bitmap& bitmap = slot->bitmap;
        const int width = static_cast<int>(bitmap.width);
        const int height = static_cast<int>(bitmap.rows);
        const auto covered = [&](int x, int y) -> int {
            if (x < 0 || x >= width) {
                return 0;
            }
            const FT_Byte* const row = bitmap.buffer + y * bitmap.pitch;
            if (bitmap.pixel_mode == FT_PIXEL_MODE_MONO) {
                return (row[x >> 3] & (0x80 >> (x & 7))) != 0 ? 255 : 0;
            }
            return row[x];
        };
        // Bold made of a normal font: drawn twice, a pixel apart.
        const int bold = madeBold_ ? 1 : 0;
        std::vector<std::uint8_t> pixels(static_cast<std::size_t>((width * times_ + bold) * height * times_));
        const int wide = width * times_ + bold;
        int left = wide;
        int right = 0;
        int top = height * times_;
        int bottom = 0;
        for (int y = 0; y < height * times_; ++y) {
            for (int x = 0; x < wide; ++x) {
                int cover = x < width * times_ ? covered(x / times_, y / times_) : 0;
                if (bold != 0 && x > 0) {
                    cover = (std::max)(cover, covered((x - 1) / times_, y / times_));
                }
                if (cover != 0) {
                    pixels[static_cast<std::size_t>(y * wide + x)] = static_cast<std::uint8_t>(cover);
                    left = (std::min)(left, x);
                    right = (std::max)(right, x + 1);
                    top = (std::min)(top, y);
                    bottom = (std::max)(bottom, y + 1);
                }
            }
        }
        if (left >= right) {
            return;
        }
        glyph->left = slot->bitmap_left * times_ + left;
        glyph->top = metrics_.ascent - slot->bitmap_top * times_ + top;
        glyph->width = right - left;
        glyph->height = bottom - top;
        for (int y = top; y < bottom; ++y) {
            const auto row = pixels.begin() + y * wide;
            glyph->coverage.insert(glyph->coverage.end(), row + left, row + right);
        }
    }

    const FontFile* file_ = nullptr;
    FT_Face sharp_ = nullptr;
    FT_Face smooth_ = nullptr;
    std::vector<FT_Byte> widths_;     // by the glyph's number
    std::vector<FT_Byte> plainFrom_;  // "LTSH": 4 bytes, then a size for each glyph
    int size_ = 0;                    // pixels an em; 0: fixed pictures
    int times_ = 1;                   // how often each pixel of a fixed picture is drawn
    bool madeBold_ = false;
    bool madeItalic_ = false;
    FontMetrics metrics_{};
    std::map<unsigned char, Glyph> shapes_[2];
};

}  // namespace

Font* OpenFont(const FontWish& wish) { return new FreeTypeFont(wish); }

}  // namespace s3re::platform
