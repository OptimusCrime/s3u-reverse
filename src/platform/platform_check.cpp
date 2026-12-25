// Tells what this platform does with the same key presses, mouse movements and pictures, a
// line each. Linked once with each of the two platforms on Windows (platform_check.exe with SDL,
// platform_check_windows.exe); tools/check_platform.py compares what they print.
//
//   platform_check formats            dates, numbers and the time zone; no window
//   platform_check sound              plays three seconds of silence
//   platform_check window FILE        opens the window for some seconds; FILE.*: what the screen showed

#include "platform/platform.h"
#include "platform/platform_check.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

using namespace s3re::platform;
namespace check = s3re::platform_check;

namespace {

void Formats() {
    std::printf("date %s\ntime %s\ndecimals %s\n", DatePattern().c_str(), TimePattern().c_str(), DecimalSign().c_str());
    const Zone zone = LocalZone();
    std::printf("zone %ld west, summer %d by %ld\nzone names '%s' '%s'\n", zone.secondsWest, zone.hasDaylight,
                zone.daylightBias, zone.names[0].c_str(), zone.names[1].c_str());
    constexpr std::int64_t kHalfHour = 1800;
    constexpr std::int64_t kYear = 365 * 24 * 3600;
    for (std::int64_t year = 0; year < 67; ++year) {  // (1970 to 2036: the game does not start later)
        std::uint32_t sum = 0;
        for (std::int64_t at = year * kYear; at < (year + 1) * kYear; at += kHalfHour) {
            std::tm fields{};
            sum = sum * 31 + (LocalTime(at, &fields) ? 1u : 0u);
            for (const int part : {fields.tm_year, fields.tm_mon, fields.tm_mday, fields.tm_hour, fields.tm_min,
                                   fields.tm_sec, fields.tm_wday, fields.tm_yday, fields.tm_isdst}) {
                sum = sum * 31 + static_cast<std::uint32_t>(part);
            }
        }
        std::printf("local times of year %d: %08x\n", static_cast<int>(1970 + year), sum);
    }
}

bool g_held = false;  // (movement is of interest while the pointer is held)

// The pace: a device asks for 44,100 frames a second, and a little more at the start.
void Sound() {
    std::atomic<long> frames{0};
    std::atomic<std::size_t> largest{0};
    const auto start = std::chrono::steady_clock::now();
    SoundOutput* const output = OpenSound([&](std::int16_t* samples, std::size_t count) {
        std::fill_n(samples, count * 2, std::int16_t{0});
        frames += static_cast<long>(count);
        largest = (std::max)(largest.load(), count);
    });
    if (output == nullptr) {
        std::printf("no sound device\n");
        return;
    }
    const auto passed = [&] {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    };
    std::this_thread::sleep_for(std::chrono::seconds(1));
    const long early = frames;
    const double from = passed();
    std::this_thread::sleep_for(std::chrono::seconds(2));
    const double rate = static_cast<double>(frames - early) / (passed() - from);
    std::printf("frames a second: %s, blocks of %zu\n", rate > 43000 && rate < 45200 ? "44,100" : "WRONG", largest.load());
    std::fprintf(stderr, "measured %.0f, ahead by %.0f ms\n", rate, (static_cast<double>(early) / 44100 - from) * 1000);
    delete output;
}

// Everything that comes within a moment. Movements are added up: how often a system
// tells them is its own affair.
void Tell(const std::string& step, int milliseconds = 60) {
    std::string line = step + ":";
    int moves = 0;
    int x = 0;
    int y = 0;
    int deltaX = 0;
    int deltaY = 0;
    const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(milliseconds);
    while (std::chrono::steady_clock::now() < end) {
        Event event;
        while (Poll(&event)) {
            char text[80] = {};
            switch (event.kind) {
                case EventKind::MouseMove:
                    ++moves;
                    x = event.x;
                    y = event.y;
                    break;
                case EventKind::MouseDelta:
                    deltaX += event.x;
                    deltaY += event.y;
                    break;
                case EventKind::MouseButton:
                    std::snprintf(text, sizeof(text), " button %u %s at %d,%d", event.code, event.down ? "down" : "up",
                                  event.x, event.y);
                    break;
                case EventKind::Key:
                    std::snprintf(text, sizeof(text), " key %02x/%03x %s%s", event.code, event.scanCode,
                                  event.down ? "down" : "up", event.repeated ? " again" : "");
                    break;
                case EventKind::Character: std::snprintf(text, sizeof(text), " letter %04x", event.code); break;
                case EventKind::Active: std::snprintf(text, sizeof(text), " active %d", event.down); break;
                case EventKind::Close: std::snprintf(text, sizeof(text), " close"); break;
            }
            line += text;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    static int lastX = -1;
    static int lastY = -1;
    if (moves != 0 && (x != lastX || y != lastY)) {  // (Windows also tells the same place again)
        lastX = x;
        lastY = y;
        line += " to " + std::to_string(x) + "," + std::to_string(y);
    }
    if (g_held && (deltaX != 0 || deltaY != 0)) {
        line += " moved " + std::to_string(deltaX) + "," + std::to_string(deltaY);
    }
    std::printf("%s\n", line.c_str());
}

std::string Number(std::uint32_t value) {
    char text[16];
    std::snprintf(text, sizeof(text), "%03x", value);
    return text;
}

void Stroke(const std::string& name, std::uint32_t key, std::initializer_list<std::uint32_t> held = {}) {
    for (const std::uint32_t with : held) {
        check::PressKey(with, true);
    }
    check::PressKey(key, true);
    check::PressKey(key, false);
    for (const std::uint32_t with : held) {
        check::PressKey(with, false);
    }
    Tell(name + " " + Number(key));
}

void Keys() {
    constexpr std::uint32_t kShift = 0x2a;
    constexpr std::uint32_t kControl = 0x1d;
    constexpr std::uint32_t kAlt = 0x38;
    constexpr std::uint32_t kAltGr = 0x138;
    constexpr std::uint32_t kTab = 0x0f;
    constexpr std::uint32_t kNumLock = 0x145;
    constexpr std::uint32_t kExtended[] = {0x11c, 0x11d, 0x135, 0x138, 0x147, 0x148, 0x149, 0x14b,
                                           0x14d, 0x14f, 0x150, 0x151, 0x152, 0x153};
    for (std::uint32_t key = 0x01; key <= 0x58; ++key) {
        if (key == 0x45 || key == 0x54 || key == 0x55) {
            continue;  // (Num Lock: below; the others: none)
        }
        Stroke("key", key);
        if (key == 0x3a || key == 0x46) {
            Stroke("key once more", key);  // (the locks: as they were)
        }
    }
    for (const std::uint32_t key : kExtended) {
        Stroke("key", key);
    }
    Stroke("num lock", kNumLock);
    for (std::uint32_t key = 0x47; key <= 0x53; ++key) {
        Stroke("pad", key);
    }
    Stroke("num lock", kNumLock);
    for (std::uint32_t key = 0x02; key <= 0x35; ++key) {
        if (key != kControl && key != kShift) {
            Stroke("shift", key, {kShift});
        }
    }
    for (const std::uint32_t key : {0x10, 0x1e, 0x2c, 0x2e, 0x2f, 0x0e, 0x1c, 0x39, 0x02, 0x3b, 0x1a}) {
        Stroke("control", key, {kControl});
    }
    for (const std::uint32_t key : {0x1e, 0x1f, 0x02, 0x3b}) {
        Stroke("alt", key, {kAlt});
    }
    for (std::uint32_t key = 0x02; key <= 0x35; ++key) {
        if (key != kControl && key != kShift && key != kTab) {  // (Tab: Windows' switcher)
            Stroke("alt gr", key, {kAltGr});
        }
    }
    check::PressKey(0x1e, true);
    check::PressKey(0x1e, true);
    check::PressKey(0x1e, true);
    check::PressKey(0x1e, false);
    Tell("held A");
}

void Mouse(const std::string& name) {
    const Size screen = ScreenSize();
    check::PutPointer(screen.width / 2, screen.height / 2);
    Tell(name + " pointer in the middle");
    for (int k = 1; k < 20; ++k) {
        const int x = screen.width * k / 20 + k;
        const int y = screen.height * (k * 7 % 20) / 20 + k;
        check::PutPointer(x, y);
        Tell(name + " pointer at " + std::to_string(x) + "," + std::to_string(y));
    }
    for (int button = 0; button < 3; ++button) {
        check::PressButton(button, true);
        check::PutPointer(500 + button, 501);
        check::PressButton(button, false);
        Tell(name + " button " + std::to_string(button));
    }
    check::PutPointer(0, 0);
    Tell(name + " pointer to the corner");
    int x = 0;
    int y = 0;
    PointerPosition(&x, &y);
    std::printf("%s pointer position %d,%d\n", name.c_str(), x, y);
    check::PutPointer(screen.width / 2 + 100, screen.height / 2 + 50);
    Tell(name + " pointer back");
    HoldPointer(true);
    g_held = true;
    Tell(name + " held");
    for (const auto& [moveX, moveY] : {std::pair{7, 3}, {-50, 20}, {2, 2}}) {
        check::MoveMouse(moveX, moveY);
        Tell(name + " held move " + std::to_string(moveX) + "," + std::to_string(moveY));
    }
    check::WherePointer(&x, &y);
    std::printf("%s held pointer at %d,%d from the middle\n", name.c_str(), x - screen.width / 2, y - screen.height / 2);
    HoldPointer(false);
    g_held = false;
    Tell(name + " let go");
    check::WherePointer(&x, &y);
    std::printf("%s pointer at %d,%d from the middle\n", name.c_str(), x - screen.width / 2, y - screen.height / 2);
    check::PutPointer(screen.width / 2, screen.height / 2);
    Tell(name + " free again");
}

void Picture(Size size, const std::string& file) {
    SetSize(size, true);
    Tell("size " + std::to_string(size.width), 300);
    std::vector<std::uint16_t> pixels(static_cast<std::size_t>(size.width * size.height));
    std::uint32_t random = 1;
    for (std::uint16_t& pixel : pixels) {
        random = random * 1103515245 + 12345;
        pixel = static_cast<std::uint16_t>(random >> 16);
    }
    std::thread([&] { Show(pixels.data(), size); }).join();  // (as the game's drawing thread does)
    Tell("picture shown", 300);
    int width = 0;
    int height = 0;
    const std::vector<std::uint32_t> seen = check::ReadScreen(&width, &height);
    std::ofstream out(file + "." + std::to_string(size.width), std::ios::binary);
    out.write(reinterpret_cast<const char*>(seen.data()), static_cast<std::streamsize>(seen.size() * sizeof(seen[0])));
    std::printf("screen %dx%d\n", width, height);
}

void Pointer() {
    PointerPicture picture{32, 32, 3, 5, std::vector<std::uint32_t>(32 * 32)};
    for (std::size_t k = 0; k < picture.pixels.size(); ++k) {
        picture.pixels[k] = k % 3 == 0 ? 0 : 0xff000000 | static_cast<std::uint32_t>(k * 5003);
    }
    SetPointer(true, &picture);
    Tell("pointer of our own");
    std::printf("pointer %s\n", check::DescribePointer().c_str());
    SetPointer(false, nullptr);
    Tell("no pointer");
    std::printf("pointer %s\n", check::DescribePointer().c_str());
    SetPointer(true, nullptr);
    Tell("arrow");
    std::printf("pointer %s\n", check::DescribePointer().c_str());
}

// A message is answered by a key press as soon as it is in front.
void Messages() {
    constexpr std::uint32_t kEnter = 0x1c;
    constexpr std::uint32_t kTab = 0x0f;
    const auto answer = [](std::initializer_list<std::uint32_t> keys) {
        return std::thread([keys = std::vector<std::uint32_t>(keys)] {
            std::this_thread::sleep_for(std::chrono::milliseconds(700));
            for (const std::uint32_t key : keys) {
                check::PressKey(key, true);
                check::PressKey(key, false);
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        });
    };
    std::thread first = answer({kEnter});
    std::printf("question, Enter: %d\n", Message("Platform check", "Yes, by Enter?", true));
    first.join();
    std::thread second = answer({kTab, kEnter});
    std::printf("question, Tab and Enter: %d\n", Message("Platform check", "No, by Tab and Enter?", true));
    second.join();
    std::thread third = answer({kEnter});
    std::printf("message: %d\n", Message("Platform check", "A message, closed by Enter.", false));
    third.join();
    Tell("after the messages", 300);
}

int Window(const std::string& file) {
    int x = 0;
    int y = 0;
    check::WherePointer(&x, &y);
    const Size screen = ScreenSize();
    std::printf("screen %d,%d\n", screen.width, screen.height);
    check::PutPointer(screen.width / 2, screen.height / 2);
    if (!Open("Settlers 3 platform check")) {
        std::printf("no window\n");
        return 1;
    }
    Picture({640, 480}, file);
    if (!check::IsInFront()) {
        std::printf("the window is not in front: no keys sent\n");
        return 2;
    }
    std::printf("active %d\n", IsActive());
    Mouse("640");
    Pointer();
    Messages();
    Keys();
    Picture({1024, 768}, file);
    Mouse("1024");
    const bool inFront = check::IsInFront();
    check::CloseWindow();
    Tell("closed by the user");
    Close();
    check::PutPointer(x, y);
    return inFront ? 0 : 2;
}

}  // namespace

int main(int count, char** arguments) {
    if (count == 2 && std::strcmp(arguments[1], "formats") == 0) {
        Formats();
        return 0;
    }
    if (count == 2 && std::strcmp(arguments[1], "sound") == 0) {
        Sound();
        return 0;
    }
    return count == 3 && std::strcmp(arguments[1], "window") == 0 ? Window(arguments[2]) : 1;
}
