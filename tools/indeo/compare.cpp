// Our reading of a film against the game's own codec (ir50_32.dll) and Windows' AVI functions:
// every picture's luma and chroma, the sound, and how far the colours are from the codec's.
//
//   compare <ir50_32.dll> <film>          exit code 0: all the same (tools/check_films.py)
//
// The codec needs no installation: Video for Windows is given its DriverProc.

#define NOMINMAX
#include <windows.h>
#include <vfw.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>

#include "host/films/avi_file.h"
#include "host/films/film_picture.h"
#include "host/films/indeo5.h"

#pragma comment(lib, "vfw32.lib")
#pragma comment(lib, "user32.lib")

using s3re::films::Plane;

namespace {

HIC OpenCodec(DRIVERPROC driver) {
    return ICOpenFunction(ICTYPE_VIDEO, mmioFOURCC('I', 'V', '5', '0'), ICMODE_DECOMPRESS,
                          reinterpret_cast<FARPROC>(driver));
}

int Sample(const Plane& plane, int x, int y) { return std::clamp(plane.Row(y)[x] + 128, 0, 255); }

// The codec's colours are 160x120: the even columns are the film's own samples (each row twice), the
// odd ones an average it makes itself, both halved first. It takes other neighbours in columns 153,
// 155 and 157 (a slip of its own in the end of its loop), so these say nothing about the film.
bool SameColour(const Plane& plane, int x, int y, int codec) {
    const int first = Sample(plane, x / 2, y / 2);
    if ((x & 1) == 0 || x == plane.width * 2 - 1) {
        return codec == first;
    }
    return x > 152 || codec == (first >> 1) + (Sample(plane, x / 2 + 1, y / 2) >> 1);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        return 2;
    }
    const HMODULE dll = LoadLibraryA(argv[1]);
    const auto driver = reinterpret_cast<DRIVERPROC>(dll != nullptr ? GetProcAddress(dll, "DriverProc") : nullptr);
    if (driver == nullptr) {
        std::printf("no codec\n");
        return 2;
    }
    driver(0, nullptr, DRV_LOAD, 0, 0);
    driver(0, nullptr, DRV_ENABLE, 0, 0);
    AVIFileInit();
    PAVIFILE file = nullptr;
    PAVISTREAM film = nullptr;
    PAVISTREAM sound = nullptr;
    CLSID avi = {0x00020000, 0, 0, {0xc0, 0, 0, 0, 0, 0, 0, 0x46}};  // CLSID_AVIFile (the films are called .DAT)
    if (AVIFileOpenA(&file, argv[2], OF_READ | OF_SHARE_DENY_NONE, &avi) != 0 ||
        AVIFileGetStream(file, &film, streamtypeVIDEO, 0) != 0 || AVIFileGetStream(file, &sound, streamtypeAUDIO, 0) != 0) {
        std::printf("film not opened\n");
        return 2;
    }
    std::ifstream stream(argv[2], std::ios::binary);
    const auto ours = s3re::films::ReadFilm({std::istreambuf_iterator<char>(stream), {}});
    const LONG count = AVIStreamLength(film);
    if (!ours || ours->frames.size() != static_cast<std::size_t>(count)) {
        std::printf("our reader: %d pictures, not %ld\n", ours ? static_cast<int>(ours->frames.size()) : -1, count);
        return 1;
    }

    BITMAPINFOHEADER in = {};
    LONG size = sizeof(in);
    AVIStreamReadFormat(film, 0, &in, &size);
    const HIC planes = OpenCodec(driver);
    const HIC colours = OpenCodec(driver);
    BITMAPINFOHEADER planar = in;
    planar.biSize = sizeof(planar);
    planar.biCompression = mmioFOURCC('I', '4', '2', '0');
    planar.biBitCount = 12;
    planar.biSizeImage = static_cast<DWORD>(in.biWidth * in.biHeight * 3 / 2);
    BITMAPINFOHEADER rgb = planar;
    rgb.biCompression = BI_RGB;
    rgb.biBitCount = 24;
    rgb.biSizeImage = static_cast<DWORD>(in.biWidth * in.biHeight * 3);
    const auto begin = [&](HIC codec, BITMAPINFOHEADER* out) {
        return ICDecompressExBegin(codec, 0, &in, nullptr, 0, 0, in.biWidth, in.biHeight, out, nullptr, 0, 0, in.biWidth,
                                   in.biHeight) == ICERR_OK;
    };
    if (in.biWidth != 320 || in.biHeight != 240 || !begin(planes, &planar) || !begin(colours, &rgb)) {
        std::printf("the codec refuses\n");
        return 2;
    }

    int wrongLuma = 0, wrongChroma = 0, failed = 0, wrongBytes = 0;
    double colourError = 0;
    int compared = 0;
    s3re::films::Indeo5Decoder decoder;
    std::vector<unsigned char> data, reference(planar.biSizeImage), coloured(rgb.biSizeImage);
    std::vector<std::uint16_t> pixels;
    for (LONG k = 0; k < count; ++k) {
        LONG bytes = 0;
        AVIStreamRead(film, k, 1, nullptr, 0, &bytes, nullptr);
        data.assign(static_cast<std::size_t>(bytes) + 64, 0);
        AVIStreamRead(film, k, 1, data.data(), bytes, &bytes, nullptr);
        const auto frame = ours->Frame(static_cast<std::size_t>(k));
        wrongBytes += frame.size() != static_cast<std::size_t>(bytes) || std::memcmp(frame.data(), data.data(), frame.size()) != 0;
        in.biSizeImage = static_cast<DWORD>(bytes);
        const DWORD flags = AVIStreamIsKeyFrame(film, k) ? 0 : ICDECOMPRESS_NOTKEYFRAME;
        const auto decode = [&](HIC codec, BITMAPINFOHEADER* out, void* to) {
            failed += ICDecompressEx(codec, flags, &in, data.data(), 0, 0, in.biWidth, in.biHeight, out, to, 0, 0,
                                     in.biWidth, in.biHeight) != ICERR_OK;
        };
        decode(planes, &planar, reference.data());
        decode(colours, &rgb, coloured.data());
        failed += !decoder.Decode(frame);
        const s3re::films::Picture* const picture = decoder.Current();
        if (picture == nullptr) {
            continue;
        }
        bool luma = true, chroma = true;
        for (int y = 0; y < 240; ++y) {
            for (int x = 0; x < 320; ++x) {
                luma = luma && Sample(picture->planes[0], x, y) == reference[static_cast<std::size_t>(y * 320 + x)];
            }
        }
        for (int p = 0; p < 2; ++p) {
            for (int y = 0; y < 120; ++y) {
                for (int x = 0; x < 160; ++x) {
                    const std::size_t at = static_cast<std::size_t>(320 * 240 + p * 160 * 120 + y * 160 + x);
                    const bool same = SameColour(picture->planes[static_cast<std::size_t>(p) + 1], x, y, reference[at]);
                    if (chroma && !same && wrongChroma < 3) {
                        std::printf("picture %ld: chroma %d at %d,%d differs\n", k, p, x, y);
                    }
                    chroma = chroma && same;
                }
            }
        }
        if (!luma && wrongLuma < 3) {
            std::printf("picture %ld: luma differs\n", k);
        }
        wrongLuma += !luma;
        wrongChroma += !chroma;
        if (k % 25 == 12) {  // once a second of film
            s3re::films::DrawDoubled(*picture, pixels);
            double sum = 0;
            for (int y = 0; y < 240; ++y) {
                for (int x = 0; x < 320; ++x) {
                    const unsigned char* const theirs = &coloured[static_cast<std::size_t>((239 - y) * 960 + x * 3)];
                    const std::uint16_t mine = pixels[static_cast<std::size_t>(y * 2 * 640 + x * 2)];
                    sum += std::abs((mine >> 11) - (theirs[2] >> 3)) + std::abs((mine >> 5 & 63) - (theirs[1] >> 2)) / 2.0 +
                           std::abs((mine & 31) - (theirs[0] >> 3));
                }
            }
            colourError = std::max(colourError, sum / (320 * 240 * 3));
            ++compared;
        }
    }

    LONG soundBytes = 0, soundFrames = 0;
    const LONG soundLength = AVIStreamLength(sound);
    std::vector<std::int16_t> samples(static_cast<std::size_t>(soundLength) * 2);
    for (LONG at = 0; at < soundLength; at += soundFrames) {
        if (AVIStreamRead(sound, at, soundLength - at, samples.data() + at * 2, (soundLength - at) * 4, &soundBytes,
                          &soundFrames) != 0 || soundFrames == 0) {
            break;
        }
    }
    const bool sameSound = samples == ours->sound.samples;
    std::printf("%ld pictures: %d other data, %d not decoded, %d other luma, %d other chroma; colours at most %.2f of 31 "
                "off on average (%d pictures); sound %ld frames %s\n",
                count, wrongBytes, failed, wrongLuma, wrongChroma, colourError, compared, soundLength,
                sameSound ? "the same" : "DIFFERENT");
    return wrongBytes + failed + wrongLuma + wrongChroma != 0 || !sameSound;
}
