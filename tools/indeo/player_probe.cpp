// How Windows plays a film for the game: the game's own MCI commands (CDrawer::PlayVideo 0x4988d0,
// StopVideo 0x498d60) in a 640x480 window, with the game's codec given to this process only.
//
//   player_probe <ir50_32.dll> <film> <seconds until close, 0: to the end> <picture.bmp> <picture after s>

#include <windows.h>
#include <mmsystem.h>
#include <vfw.h>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#pragma comment(lib, "vfw32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "winmm.lib")

static DWORD g_start;
static bool g_over = false;

// The codec's own state belongs to the driver id that its DRV_OPEN returned; Video for Windows
// passes another one to a codec that is only a function, so it is kept here.
static DRIVERPROC g_codec;
static DWORD_PTR g_opened = 0;
static bool g_trace = false;

static LRESULT CALLBACK Codec(DWORD_PTR id, HDRVR driver, UINT message, LPARAM a, LPARAM b) {
    if (g_trace && message != ICM_DRAW && message != ICM_DECOMPRESSEX && message != ICM_DECOMPRESS) {
        std::printf("   codec: id %lx message %x\n", static_cast<unsigned long>(id), message);
    }
    if (message == DRV_OPEN) {
        const LRESULT opened = g_codec(id, driver, message, a, b);
        if (b != 0 && opened != 0) {
            g_opened = static_cast<DWORD_PTR>(opened);
        }
        return opened;
    }
    if (message >= DRV_USER && id == 0) {
        id = g_opened;
    }
    return message >= DRV_USER && id == 0 ? ICERR_UNSUPPORTED : g_codec(id, driver, message, a, b);
}

static LRESULT CALLBACK Proc(HWND window, UINT message, WPARAM w, LPARAM l) {
    if (message == MM_MCINOTIFY) {
        std::printf("%5lu ms: notify %u, device %ld\n", timeGetTime() - g_start, static_cast<unsigned>(w), static_cast<long>(l));
        g_over = true;
    }
    return DefWindowProcA(window, message, w, l);
}

static void Send(const std::string& command, HWND window) {
    char answer[128] = "";
    const DWORD result = mciSendStringA(command.c_str(), answer, sizeof(answer), window);
    char error[200] = "";
    mciGetErrorStringA(result, error, sizeof(error));
    std::printf("%5lu ms: \"%s\": %lu \"%s\"%s%s\n", timeGetTime() - g_start, command.substr(0, 12).c_str(), result, answer,
                result != 0 ? " " : "", result != 0 ? error : "");
}

static void Capture(HWND window, const char* path) {
    RECT client;
    GetClientRect(window, &client);
    POINT corner{0, 0};
    ClientToScreen(window, &corner);
    const HDC screen = GetDC(nullptr);
    const HDC memory = CreateCompatibleDC(screen);
    BITMAPINFO info{};
    info.bmiHeader = {sizeof(BITMAPINFOHEADER), client.right, client.bottom, 1, 24, BI_RGB};
    void* bits;
    const HBITMAP bitmap = CreateDIBSection(memory, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    SelectObject(memory, bitmap);
    BitBlt(memory, 0, 0, client.right, client.bottom, screen, corner.x, corner.y, SRCCOPY);
    GdiFlush();
    const DWORD size = static_cast<DWORD>((client.right * 3 + 3) / 4 * 4 * client.bottom);
    BITMAPFILEHEADER header{0x4d42, 54 + size, 0, 0, 54};
    FILE* const file = std::fopen(path, "wb");
    std::fwrite(&header, 14, 1, file);
    std::fwrite(&info.bmiHeader, 40, 1, file);
    std::fwrite(bits, 1, size, file);
    std::fclose(file);
}

int main(int argc, char** argv) {
    if (argc < 6) {
        return 2;
    }
    SetProcessDPIAware();
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const HMODULE dll = LoadLibraryA(argv[1]);
    const auto driver = reinterpret_cast<DRIVERPROC>(GetProcAddress(dll, "DriverProc"));
    driver(0, nullptr, DRV_LOAD, 0, 0);
    driver(0, nullptr, DRV_ENABLE, 0, 0);
    g_codec = driver;
    g_trace = argc > 6;
    std::printf("codec for this process: %d\n", ICInstall(ICTYPE_VIDEO, mmioFOURCC('I', 'V', '5', '0'),
                                                          reinterpret_cast<LPARAM>(&Codec), nullptr, ICINSTALL_FUNCTION));
    WNDCLASSA type{};
    type.lpfnWndProc = Proc;
    type.lpszClassName = "film probe";
    type.hbrBackground = static_cast<HBRUSH>(GetStockObject(GRAY_BRUSH));
    RegisterClassA(&type);
    const HWND window = CreateWindowExA(WS_EX_TOPMOST, "film probe", "", WS_POPUP | WS_VISIBLE, 100, 100, 640, 480, nullptr,
                                        nullptr, nullptr, nullptr);
    UpdateWindow(window);
    g_start = timeGetTime();
    Send(std::string("open AVIVideo!") + argv[2] + " alias test", nullptr);
    char answer[128] = "";
    mciSendStringA("status test window handle", answer, sizeof(answer), nullptr);
    std::printf("its window: %s\n", std::atoi(answer) != 0 ? "yes" : "no");
    MoveWindow(reinterpret_cast<HWND>(static_cast<INT_PTR>(std::atoi(answer))), -100, -100, 640, 480, TRUE);
    Send("window test handle " + std::to_string(reinterpret_cast<UINT_PTR>(window)), window);
    Send("play test window notify", window);
    const DWORD closeAfter = static_cast<DWORD>(std::atof(argv[3]) * 1000);
    const DWORD pictureAfter = static_cast<DWORD>(std::atof(argv[5]) * 1000);
    bool taken = false, closed = false;
    DWORD end = 0;
    while (end == 0 || timeGetTime() - g_start < end) {
        MSG message;
        while (PeekMessageA(&message, nullptr, 0, 0, PM_REMOVE)) {
            DispatchMessageA(&message);
        }
        const DWORD now = timeGetTime() - g_start;
        if (!taken && now >= pictureAfter) {
            Capture(window, argv[4]);
            taken = true;
            Send("status test position", window);
            Send("where test destination", window);
        }
        if (!closed && (g_over || (closeAfter != 0 && now >= closeAfter) || now > 60000)) {
            Send("close test wait", window);
            closed = true;
            end = timeGetTime() - g_start + 500;
        }
        Sleep(5);
    }
    return 0;
}
