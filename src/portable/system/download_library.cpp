// "wininet.dll" for the lobby's downloads (game/framework/win32_internet.cpp loads it by name): the six functions the
// game uses, a plain FTP client over platform/sockets.h, with Windows' error numbers, because the download dialog
// chooses its message by them (game/ui/download_dialog_poll.cpp).
//
// Unlike Windows', it lets the server open the second port ("passive"): that also works behind a router.

#include "system/download_library.h"

#include "log.h"
#include "platform/sockets.h"
#include "system/c_library.h"
#include "system/compiler.h"
#include "system/files.h"
#include "system/numbers.h"
#include "system/program.h"
#include "system/threads.h"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace s3re::portable {

namespace {

using platform::NetAddress;
using platform::Socket;

constexpr std::uint32_t kTimeIsOver = 12002;       // ERROR_INTERNET_TIMEOUT
constexpr std::uint32_t kServerAnswered = 12003;   // ERROR_INTERNET_EXTENDED_ERROR: the text says why
constexpr std::uint32_t kNameNotFound = 12007;     // ERROR_INTERNET_NAME_NOT_RESOLVED
constexpr std::uint32_t kLogonRefused = 12014;     // ERROR_INTERNET_INCORRECT_PASSWORD
constexpr std::uint32_t kCannotConnect = 12029;    // ERROR_INTERNET_CANNOT_CONNECT
constexpr std::uint32_t kConnectionBroken = 12031;  // ERROR_INTERNET_CONNECTION_RESET
constexpr std::uint32_t kReceived = 41;            // INTERNET_STATUS_RESPONSE_RECEIVED

constexpr int kConnectWait = 20'000;  // milliseconds
constexpr int kAnswerWait = 60'000;
constexpr std::size_t kLongestAnswer = 64 * 1024;

using Report = std::uint32_t(__stdcall*)(void* handle, void* context, std::uint32_t status, const void* info,
                                         std::uint32_t length);

// The answer of the last command that failed on this thread.
thread_local std::uint32_t t_answerCode = 0;
thread_local std::string t_answer;

// One error of these functions, thrown inside this file only.
struct Failure {
    std::uint32_t error;
};

std::uint32_t Fail(std::uint32_t error) {
    SetLastSystemError(error);
    return 0;
}

int MillisecondsUntil(std::chrono::steady_clock::time_point end) {
    const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(end - std::chrono::steady_clock::now());
    return left.count() > 0 ? static_cast<int>(left.count()) : 0;
}

// Bytes that are there now or come within `milliseconds`; 0: the other side has ended the connection.
std::size_t ReceiveSome(const Socket& socket, char* bytes, std::size_t size, int milliseconds) {
    if (!socket.HasSomething(milliseconds)) {
        throw Failure{kTimeIsOver};
    }
    const int got = socket.Receive(bytes, size);
    return got > 0 ? static_cast<std::size_t>(got) : 0;
}

// The connection commands go over.
class Commands {
public:
    explicit Commands(const NetAddress& server) : server_(server), socket_(platform::ConnectTo(server, kConnectWait)) {
        if (!socket_.valid()) {
            throw Failure{kCannotConnect};
        }
    }

    // Reads an answer, "226 Transfer complete"; longer ones are "220-..." up to a line "220 ...".
    int Answer() {
        text_.clear();
        std::string line = Line();
        text_ = line;
        const std::string code = line.substr(0, 3);
        const bool isLonger = line.size() > 3 && line[3] == '-';
        while (isLonger && line.compare(0, 4, code + ' ') != 0) {
            line = Line();
            text_ += line;
            if (text_.size() > kLongestAnswer) {
                throw Failure{kConnectionBroken};
            }
        }
        int number = 0;
        if (std::sscanf(code.c_str(), "%3d", &number) != 1) {
            throw Failure{kConnectionBroken};
        }
        return number;
    }

    int Ask(const std::string& command) {
        const std::string line = command + "\r\n";
        const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(kAnswerWait);
        for (std::size_t sent = 0; sent < line.size();) {
            const int done = socket_.Send(line.data() + sent, line.size() - sent);
            if (done < 0) {
                throw Failure{kConnectionBroken};
            }
            sent += static_cast<std::size_t>(done);
            if (done == 0 && (MillisecondsUntil(end) == 0 || !platform::WaitForSockets({}, {socket_.get()}, 1000))) {
                throw Failure{kTimeIsOver};
            }
        }
        return Answer();
    }

    // The answer refuses what was asked: the game shows its text.
    [[noreturn]] void Refused() {
        t_answerCode = kServerAnswered;
        t_answer = text_;
        throw Failure{kServerAnswered};
    }

    void Must(const std::string& command) {
        if (Ask(command) >= 400) {
            Refused();
        }
    }

    // A second connection, for one file: always to the server itself, whatever address it names.
    Socket OpenData() {
        if (Ask("PASV") != 227) {
            Refused();
        }
        unsigned part[6];
        const std::size_t open = text_.find('(');
        if (open == std::string::npos || std::sscanf(text_.c_str() + open, "(%3u,%3u,%3u,%3u,%3u,%3u", &part[0], &part[1],
                                                     &part[2], &part[3], &part[4], &part[5]) != 6 ||
            part[4] > 255 || part[5] > 255) {
            Refused();
        }
        Socket data = platform::ConnectTo({server_.ip, static_cast<std::uint16_t>(part[4] << 8 | part[5])}, kConnectWait);
        if (!data.valid()) {
            throw Failure{kCannotConnect};
        }
        return data;
    }

private:
    std::string Line() {
        const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(kAnswerWait);
        for (;;) {
            const std::size_t length = waiting_.find('\n');
            if (length != std::string::npos) {
                std::string line = waiting_.substr(0, length + 1);
                waiting_.erase(0, length + 1);
                return line;
            }
            char bytes[1024];
            const std::size_t got = ReceiveSome(socket_, bytes, sizeof(bytes), MillisecondsUntil(end));
            if (got == 0 || waiting_.size() > kLongestAnswer) {
                throw Failure{kConnectionBroken};
            }
            waiting_.append(bytes, got);
        }
    }

    NetAddress server_;
    Socket socket_;
    std::string waiting_;  // received, but not read yet
    std::string text_;
};

// What the game holds as a handle: the "session" (without commands), or a connection opened from it.
struct Internet {
    Report report = nullptr;
    std::unique_ptr<Commands> commands;
    const Internet* session = nullptr;  // of a connection
};

// The open handles. The game closes the connection and then the session; as with Windows, closing a session also closes its
// connections, and a handle closed before is refused.
std::mutex g_handlesLock;
std::vector<std::unique_ptr<Internet>> g_handles;

Internet* NewHandle(std::unique_ptr<Internet> made) {
    std::lock_guard lock(g_handlesLock);
    return g_handles.emplace_back(std::move(made)).get();
}

std::uint32_t __stdcall Close(void* handle) {
    if (handle == nullptr) {
        return Fail(kErrorInvalidHandle);
    }
    const std::lock_guard lock(g_handlesLock);
    const std::size_t closed =
        std::erase_if(g_handles, [&](const auto& open) { return open.get() == handle || open->session == handle; });
    return closed != 0 ? 1 : Fail(kErrorInvalidHandle);
}

std::uintptr_t __stdcall SetReport(void* handle, Report report) {
    return reinterpret_cast<std::uintptr_t>(std::exchange(static_cast<Internet*>(handle)->report, report));
}

void* __stdcall Open(const char*, std::uint32_t, const char*, const char*, std::uint32_t) {
    static platform::Network network;  // (until the program ends)
    return NewHandle(std::make_unique<Internet>());
}

void* __stdcall Connect(void* handle, const char* server, std::uint32_t port, const char* user, const char* password,
                        std::uint32_t, std::uint32_t, void*) {
    auto* const internet = static_cast<Internet*>(handle);
    try {
        const std::vector<std::uint32_t> ips = platform::AddressesOf(server);
        if (ips.empty()) {
            throw Failure{kNameNotFound};
        }
        auto connection = std::make_unique<Internet>();
        connection->report = internet->report;
        connection->session = internet;
        connection->commands = std::make_unique<Commands>(NetAddress{ips[0], static_cast<std::uint16_t>(port)});
        Commands& commands = *connection->commands;
        if (commands.Answer() >= 400) {
            commands.Refused();
        }
        int answer = commands.Ask(std::string("USER ") + (user != nullptr ? user : "anonymous"));
        if (answer == 331) {
            answer = commands.Ask(std::string("PASS ") + (password != nullptr ? password : "guest@"));
        }
        if (answer >= 300) {
            throw Failure{kLogonRefused};
        }
        return NewHandle(std::move(connection));
    } catch (const Failure& failure) {
        S3RE_LOG("download: no connection to %s (error %u)", server, failure.error);
        Fail(failure.error);
        return nullptr;
    }
}

std::uint32_t __stdcall LastAnswer(std::uint32_t* error, char* text, std::uint32_t* length) {
    const std::size_t size = t_answer.size() < *length ? t_answer.size() : *length - 1;
    std::memcpy(text, t_answer.data(), size);
    text[size] = '\0';
    *length = static_cast<std::uint32_t>(size);
    *error = t_answerCode;
    return 1;
}

// A file being written, removed again unless it was kept.
class NewFile {
public:
    NewFile(const char* path, bool mustBeNew, std::uint32_t attributes) : path_(path) {
        constexpr std::uint32_t kMakeNew = 1;
        file_ = OpenFileHandle(path, kFileWriteAccess, 0, nullptr, mustBeNew ? kMakeNew : kFileCreateAlways, attributes, nullptr);
        if (file_ == NoFile()) {
            throw Failure{LastSystemError()};
        }
    }
    ~NewFile() {
        CloseObject(file_);
        if (!kept_) {
            RemoveFile(path_.c_str());
        }
    }
    NewFile(const NewFile&) = delete;
    NewFile& operator=(const NewFile&) = delete;

    void Write(const char* bytes, std::size_t size) {
        std::uint32_t done = 0;
        if (WriteToFile(file_, bytes, static_cast<std::uint32_t>(size), &done, nullptr) == 0 || done != size) {
            throw Failure{LastSystemError()};
        }
    }
    void Keep() { kept_ = true; }

private:
    std::string path_;
    void* file_;
    bool kept_ = false;
};

// The file's name comes from the server: it must neither leave the game's folder nor carry a command of its own.
bool IsSafe(const std::string& local, const std::string& remote) {
    return local.find("..") == std::string::npos && remote.find_first_of("\r\n") == std::string::npos;
}

std::uint32_t __stdcall GetFile(void* handle, const char* remote, const char* local, std::uint32_t failIfExists,
                                std::uint32_t attributes, std::uint32_t, void* context) {
    auto* const internet = static_cast<Internet*>(handle);
    Commands& commands = *internet->commands;
    if (!IsSafe(local, remote)) {
        S3RE_LOG("download: refused the file name %s", local);
        return Fail(kErrorAccessDenied);
    }
    try {
        commands.Must("TYPE I");  // (bytes as they are)
        NewFile file(local, failIfExists != 0, attributes);
        const Socket data = commands.OpenData();
        commands.Must(std::string("RETR ") + remote);
        std::uint32_t total = 0;
        char bytes[16 * 1024];
        while (const std::size_t got = ReceiveSome(data, bytes, sizeof(bytes), kAnswerWait)) {
            file.Write(bytes, got);
            total += static_cast<std::uint32_t>(got);
            if (internet->report != nullptr) {
                const auto part = static_cast<std::uint32_t>(got);
                internet->report(handle, context, kReceived, &part, sizeof(part));
            }
        }
        // (The answer tells whether that was the whole file.)
        if (commands.Answer() >= 400) {
            commands.Refused();
        }
        file.Keep();
        S3RE_LOG("download: %s, %u bytes", remote, total);
        return 1;
    } catch (const Failure& failure) {
        S3RE_LOG("download: %s failed (error %u)", remote, failure.error);
        return Fail(failure.error);
    }
}

struct Entry {
    const char* name;
    void* function;
};

}  // namespace

void* DownloadFunction(const char* name) {
    static const Entry kEntries[] = {
        {"InternetCloseHandle", reinterpret_cast<void*>(&Close)},
        {"InternetSetStatusCallback", reinterpret_cast<void*>(&SetReport)},
        {"InternetOpenA", reinterpret_cast<void*>(&Open)},
        {"InternetConnectA", reinterpret_cast<void*>(&Connect)},
        {"InternetGetLastResponseInfoA", reinterpret_cast<void*>(&LastAnswer)},
        {"FtpGetFileA", reinterpret_cast<void*>(&GetFile)},
    };
    for (const Entry& entry : kEntries) {
        if (std::strcmp(entry.name, name) == 0) {
            return entry.function;
        }
    }
    return nullptr;
}

}  // namespace s3re::portable
