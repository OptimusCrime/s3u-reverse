// The pictures of a game film as the game's own Indeo 5 codec (ir50_32.dll, 32-bit) decodes them:
// what our decoder is compared with (tools/check_films.py).
//
//   reference <ir50_32.dll> <film> <output> [rgb]
//
// Writes every frame's planes (I420: Y, U, V one after the other), or 24-bit RGB with "rgb".
// The codec needs no installation: Video for Windows is given its DriverProc.

#include <windows.h>
#include <vfw.h>

#include <cstdio>
#include <cstring>
#include <vector>

#pragma comment(lib, "vfw32.lib")
#pragma comment(lib, "user32.lib")

int main(int argc, char** argv) {
    if (argc < 4) {
        return 2;
    }
    const bool rgb = argc > 4 && std::strcmp(argv[4], "rgb") == 0;
    const HMODULE dll = LoadLibraryA(argv[1]);
    const auto driver = reinterpret_cast<DRIVERPROC>(dll != nullptr ? GetProcAddress(dll, "DriverProc") : nullptr);
    if (driver == nullptr) {
        std::printf("no codec\n");
        return 1;
    }
    driver(0, nullptr, DRV_LOAD, 0, 0);
    driver(0, nullptr, DRV_ENABLE, 0, 0);
    const HIC codec = ICOpenFunction(ICTYPE_VIDEO, mmioFOURCC('I', 'V', '5', '0'), ICMODE_DECOMPRESS,
                                     reinterpret_cast<FARPROC>(driver));
    AVIFileInit();
    PAVISTREAM film = nullptr;
    PAVIFILE file = nullptr;
    // (the films are called .DAT, so the handler is named)
    CLSID avi = {0x00020000, 0, 0, {0xc0, 0, 0, 0, 0, 0, 0, 0x46}};  // CLSID_AVIFile
    if (codec == nullptr || AVIFileOpenA(&file, argv[2], OF_READ | OF_SHARE_DENY_NONE, &avi) != 0 ||
        AVIFileGetStream(file, &film, streamtypeVIDEO, 0) != 0) {
        std::printf("codec %p, film not opened\n", codec);
        return 1;
    }
    BITMAPINFOHEADER in = {};
    LONG size = sizeof(in);
    AVIStreamReadFormat(film, 0, &in, &size);
    BITMAPINFOHEADER out = in;
    out.biSize = sizeof(out);
    out.biCompression = rgb ? BI_RGB : mmioFOURCC('I', '4', '2', '0');
    out.biBitCount = rgb ? 24 : 12;
    out.biSizeImage = rgb ? static_cast<DWORD>(in.biWidth * in.biHeight * 3) : static_cast<DWORD>(in.biWidth * in.biHeight * 3 / 2);
    if (argc > 4 && std::strcmp(argv[4], "formats") == 0) {
        const char* const names[] = {"YVU9", "IF09", "YV12", "I420", "IYUV", "YUY2", "UYVY", "Y41P", "IV50"};
        for (const char* name : names) {
            for (WORD bits : {9, 12, 16, 24}) {
                out.biCompression = mmioFOURCC(name[0], name[1], name[2], name[3]);
                out.biBitCount = bits;
                std::printf("%s %d: %ld\n", name, bits, static_cast<long>(ICDecompressQuery(codec, &in, &out)));
            }
        }
        for (WORD bits : {8, 16, 24, 32}) {
            out.biCompression = BI_RGB;
            out.biBitCount = bits;
            std::printf("rgb %d: %ld\n", bits, static_cast<long>(ICDecompressQuery(codec, &in, &out)));
        }
        return 0;
    }
    const LRESULT begin = ICDecompressExBegin(codec, 0, &in, nullptr, 0, 0, in.biWidth, in.biHeight, &out, nullptr, 0, 0, in.biWidth, in.biHeight);
    std::printf("%ld x %ld, begin %ld\n", in.biWidth, in.biHeight, static_cast<long>(begin));
    if (begin != ICERR_OK) {
        return 1;
    }
    FILE* const pictures = std::fopen(argv[3], "wb");
    std::vector<unsigned char> frame, picture(out.biSizeImage + 64);
    const LONG count = AVIStreamLength(film);
    int failed = 0;
    for (LONG k = 0; k < count; ++k) {
        LONG bytes = 0;
        AVIStreamRead(film, k, 1, nullptr, 0, &bytes, nullptr);
        frame.assign(static_cast<std::size_t>(bytes) + 64, 0);
        AVIStreamRead(film, k, 1, frame.data(), bytes, &bytes, nullptr);
        in.biSizeImage = static_cast<DWORD>(bytes);
        const DWORD result = ICDecompressEx(codec, AVIStreamIsKeyFrame(film, k) ? 0 : ICDECOMPRESS_NOTKEYFRAME, &in,
                                            frame.data(), 0, 0, in.biWidth, in.biHeight, &out, picture.data(), 0, 0,
                                            in.biWidth, in.biHeight);
        if (result != ICERR_OK && failed++ < 3) {
            std::printf("frame %ld (%ld bytes): %ld\n", k, bytes, static_cast<long>(static_cast<int>(result)));
        }
        std::fwrite(picture.data(), 1, out.biSizeImage, pictures);
    }
    std::fclose(pictures);
    ICDecompressEnd(codec);
    std::printf("%ld frames, %d failed\n", count, failed);
    return failed != 0;
}
