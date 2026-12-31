// portable_files_check [seed [cases [shown case [FILE]]]]: the portable program's files (portable/system_c.cpp)
// against Microsoft's C library (msvc6/system_c.cpp, here in the namespace
// `microsoft`): the same random calls on two files, comparing every result, everything
// read, and the files' bytes at the end. Also local times.
// Exit code 0 when all is the same. The results also go into FILE: on another system, where ours is
// compared with itself, it must be the same as on Windows (tools/check_portable_system.py).
//
// Nothing is written after a gap (past the file's end): in a file just written and then emptied,
// Windows itself now and then leaves the old text there instead of zeros (Microsoft's
// library compared with itself: 1 case in 15,000). The game does not do that either.

#include "msvc6/system_c.h"

#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <random>
#include <string>
#include <vector>

#ifdef _WIN32
// The declarations once more under the other name (files_check_microsoft.cpp has the functions).
#undef S3RE_MSVC6_SYSTEM_C_H
#define system_c microsoft
#include "msvc6/system_c.h"
#undef system_c

namespace theirs = s3re::microsoft;
#else
namespace theirs = s3re::system_c;
#endif
namespace ours = s3re::system_c;

namespace {

std::mt19937 g_random;
std::ofstream g_results;
int g_different = 0;
std::string g_calls;  // this case's
int g_shown = -1;     // the case whose calls are printed (third argument)

// (Not the library's distributions: every C++ library has other numbers there.)
int Upto(int last) { return static_cast<int>(g_random() % static_cast<unsigned>(last + 1)); }

// Bytes in which line ends are frequent, whole, broken and at block edges; `ends`: Ctrl-Z too.
std::string Text(int length, bool ends) {
    static const char kPieces[] = {'a', 'b', '\r', '\n', '\n', ' ', '\0', '\xe4'};
    std::string text;
    while (static_cast<int>(text.size()) < length) {
        if (Upto(3) == 0) {
            text += "\r\n";
        } else {
            text += kPieces[Upto(static_cast<int>(std::size(kPieces)) - 1)];
        }
        if (ends && Upto(200) == 0) {
            text += '\x1a';
        }
    }
    return text;
}

std::string BytesOf(const char* name) {
    std::ifstream file(name, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), {}};
}

// Bytes as a number for the results.
long long Digest(const void* bytes, std::size_t size) {
    std::uint32_t digest = 2166136261;
    for (std::size_t k = 0; k < size; ++k) {
        digest = (digest ^ static_cast<const std::uint8_t*>(bytes)[k]) * 16777619;
    }
    return digest;
}

void Same(const char* what, long long a, long long b, int number) {
    g_results << number << ' ' << what << ' ' << a << '\n';
    g_calls += std::string("  ") + what + ": " + std::to_string(a) + " " + std::to_string(b) + "\n";
    if (number == g_shown) {
        std::printf("  %s: %lld %lld\n", what, a, b);
    }
    if (a != b) {
        ++g_different;
        if (g_different <= 20) {
            std::printf("case %d, %s: ours %lld, Microsoft's %lld\n", number, what, a, b);
        }
    }
}

constexpr const char* kOurs = "files-check-ours.tmp";
constexpr const char* kTheirs = "files-check-theirs.tmp";

void Prepare(bool ends) {
    std::remove(kOurs);
    std::remove(kTheirs);
    if (Upto(4) != 0) {
        const std::string text = Text(Upto(300), ends);
        for (const char* name : {kOurs, kTheirs}) {
            std::ofstream(name, std::ios::binary).write(text.data(), static_cast<std::streamsize>(text.size()));
        }
    }
}

void CompareFiles(int number) {
    const std::string a = BytesOf(kOurs), b = BytesOf(kTheirs);
    Same("the file's length", static_cast<long long>(a.size()), static_cast<long long>(b.size()), number);
    Same("the file's bytes", Digest(a.data(), a.size()), Digest(b.data(), b.size()), number);
    if (a != b && a.size() == b.size()) {
        std::printf("%s", g_calls.c_str());
        for (std::size_t k = 0; k < a.size(); ++k) {
            if (a[k] != b[k]) {
                std::printf("  at %u: %02x %02x\n", static_cast<unsigned>(k), a[k] & 0xff, b[k] & 0xff);
            }
        }
    }
}

void ByNumber(int number) {
    int flags = Upto(2) | (Upto(1) != 0 ? ours::kText : ours::kBinary);
    if (Upto(1) != 0) {
        flags |= ours::kCreate | (Upto(4) == 0 ? ours::kExclusive : 0);
    }
    const bool writes = (flags & (ours::kWriteOnly | ours::kReadWrite)) != 0;
    if (writes) {
        flags |= (Upto(3) == 0 ? ours::kTruncate : 0) | (Upto(3) == 0 ? ours::kAppend : 0);
    }
    // (A Ctrl-Z at the end is cut off by Microsoft's when a file is open for both: not in ours.)
    Prepare((flags & ours::kReadWrite) == 0);
    errno = 0;
    g_calls += "  flags " + std::to_string(flags) + "\n";
    const int a = ours::Open(kOurs, flags, ours::kDenyNone);
    const int errorA = a < 0 ? errno : 0;
    errno = 0;
    const int b = theirs::Open(kTheirs, flags, theirs::kDenyNone);
    Same("open", a >= 0, b >= 0, number);
    Same("open's error", errorA, b < 0 ? errno : 0, number);
    if (a < 0 || b < 0) {
        if (a >= 0) {
            ours::Close(a);
        }
        if (b >= 0) {
            theirs::Close(b);
        }
        return;
    }
    for (int step = Upto(12); step >= 0; --step) {
        const int action = Upto(3);
        if (action <= 1) {
            std::vector<char> x(200, 'x'), y(200, 'x');
            const int size = Upto(9) == 0 ? Upto(200) : Upto(20);
            const int readA = ours::Read(a, x.data(), static_cast<unsigned>(size));
            const int readB = theirs::Read(b, y.data(), static_cast<unsigned>(size));
            Same("read", readA, readB, number);
            if (readA == readB && readA > 0) {
                const auto length = static_cast<std::size_t>(readA);
                Same("what was read", Digest(x.data(), length), Digest(y.data(), length), number);
            }
        } else if (action == 2) {
            const std::string text = Text(Upto(30), false);
            const auto size = static_cast<unsigned>(text.size());
            Same("write", ours::Write(a, text.data(), size), theirs::Write(b, text.data(), size), number);
        } else {
            const int origin = Upto(2);
            const std::int32_t offset = origin == SEEK_SET ? Upto(120) : Upto(40) - 30;
            Same("seek", ours::Seek(a, offset, origin), theirs::Seek(b, offset, origin), number);
            const std::int32_t place = theirs::Seek(b, 0, SEEK_CUR), end = theirs::Seek(b, 0, SEEK_END);
            theirs::Seek(b, place, SEEK_SET);
            if (writes && place > end) {  // no gaps (see the top)
                Same("seek back", ours::Seek(a, 0, SEEK_END), theirs::Seek(b, 0, SEEK_END), number);
            }
        }
    }
    Same("close", ours::Close(a), theirs::Close(b), number);
    CompareFiles(number);
}

void Times(int number) {
    // From 1997 on: Windows applies today's rules for the summer time to every year, other systems
    // those of that year (Europe's are the same since 1996).
    constexpr std::int64_t kSince = 852'076'800;
    const std::int64_t seconds = kSince + static_cast<std::int64_t>(g_random() % (0x7fffffff - kSince));
    std::tm a{}, b{};
    Same("the time", seconds, seconds, number);
    Same("local time", ours::LocalTime(seconds, &a), theirs::LocalTime(seconds, &b), number);
    for (const auto field :
         {&std::tm::tm_year, &std::tm::tm_mon, &std::tm::tm_mday, &std::tm::tm_hour, &std::tm::tm_min, &std::tm::tm_sec,
          &std::tm::tm_wday, &std::tm::tm_yday, &std::tm::tm_isdst}) {
        Same("local time's field", a.*field, b.*field, number);
    }
    const std::string x = Text(Upto(4), false), y = Text(Upto(4), false);
    const auto sign = [](int value) { return (value > 0) - (value < 0); };
    Same("comparing names", sign(ours::CompareIgnoringCase(x.c_str(), y.c_str())),
         sign(theirs::CompareIgnoringCase(x.c_str(), y.c_str())), number);
}

}  // namespace

int main(int argc, char** argv) {
    g_random.seed(argc > 1 ? static_cast<unsigned>(std::atoi(argv[1])) : 1);
    const int cases = argc > 2 ? std::atoi(argv[2]) : 3000;
    g_shown = argc > 3 ? std::atoi(argv[3]) : -1;
    if (argc > 4) {
        g_results.open(argv[4], std::ios::binary);
    }
    for (int number = 0; number < cases; ++number) {
        g_calls.clear();
        ByNumber(number);
        Times(number);
    }
    std::remove(kOurs);
    std::remove(kTheirs);
    std::printf("%d cases, %d differences\n", cases, g_different);
    return g_different == 0 ? 0 : 1;
}
