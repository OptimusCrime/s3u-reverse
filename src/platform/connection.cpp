// platform/connection.h with Mbed TLS (cmake/MbedTls.cmake).

#include "platform/connection.h"
#include "platform/encryption_library.h"

#include <mbedtls/ssl.h>
#include <mbedtls/x509_crt.h>
#include <psa/crypto.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <mutex>
#include <utility>

namespace s3re::platform {

namespace {

using Clock = std::chrono::steady_clock;

constexpr std::string_view kLetters = "abcdefghijklmnopqrstuvwxyz234567";  // five bits each
constexpr std::size_t kTextLetters = 52;                                   // without the hyphens
constexpr std::size_t kGroup = 4;
constexpr int kSlice = 100;  // milliseconds: how soon a wait sees that it should stop

std::string Problem(const char* what, int error) {
    char text[120];
    std::snprintf(text, sizeof(text), "%s (TLS error -0x%04x)", what, static_cast<unsigned>(-error));
    return text;
}

int SendToSocket(void* socket, const unsigned char* bytes, std::size_t size) {
    const int sent = static_cast<const Socket*>(socket)->Send(bytes, size);
    return sent > 0 ? sent : sent == 0 ? MBEDTLS_ERR_SSL_WANT_WRITE : MBEDTLS_ERR_SSL_CONN_EOF;
}
int ReceiveFromSocket(void* socket, unsigned char* bytes, std::size_t size) {
    const int got = static_cast<const Socket*>(socket)->Receive(bytes, size);
    return got > 0 ? got : got == 0 ? MBEDTLS_ERR_SSL_WANT_READ : MBEDTLS_ERR_SSL_CONN_EOF;
}

}  // namespace

std::mutex& EncryptionLibrary() {
    static std::mutex mutex;
    return mutex;
}

bool EncryptionLibraryStarted() {
    static const bool started = psa_crypto_init() == PSA_SUCCESS;
    return started;
}

std::string TextOf(const KeyFingerprint& fingerprint) {
    std::string text;
    for (std::size_t letter = 0; letter < kTextLetters; ++letter) {
        unsigned value = 0;
        for (std::size_t bit = letter * 5; bit < letter * 5 + 5; ++bit) {  // (past the end: zeros)
            value <<= 1;
            if (bit / 8 < fingerprint.size()) {
                value |= fingerprint[bit / 8] >> (7 - bit % 8) & 1;
            }
        }
        if (letter != 0 && letter % kGroup == 0) {
            text += '-';
        }
        text += kLetters[value];
    }
    return text;
}

std::optional<KeyFingerprint> FingerprintOf(std::string_view text) {
    KeyFingerprint fingerprint{};
    std::size_t letter = 0;
    for (const char c : text) {
        if (c == '-') {
            continue;
        }
        const std::size_t value = kLetters.find(c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c);
        if (value == std::string_view::npos || letter == kTextLetters) {
            return std::nullopt;
        }
        for (std::size_t k = 0; k < 5; ++k) {
            const std::size_t bit = letter * 5 + k;
            const bool set = (value >> (4 - k) & 1) != 0;
            if (bit / 8 < fingerprint.size()) {
                fingerprint[bit / 8] |= static_cast<std::uint8_t>((set ? 1 : 0) << (7 - bit % 8));
            } else if (set) {
                return std::nullopt;  // (the last letter holds only one bit)
            }
        }
        ++letter;
    }
    return letter == kTextLetters ? std::optional(fingerprint) : std::nullopt;
}

// --- The connection ----------------------------------------------------------

struct Connection::Tls {
    Tls() {
        mbedtls_ssl_init(&ssl);
        mbedtls_ssl_config_init(&settings);
    }
    ~Tls() {
        const std::lock_guard lock(EncryptionLibrary());
        mbedtls_ssl_free(&ssl);
        mbedtls_ssl_config_free(&settings);
    }
    Tls(const Tls&) = delete;
    Tls& operator=(const Tls&) = delete;

    mbedtls_ssl_context ssl;
    mbedtls_ssl_config settings;
    Socket socket;            // (here, because the library keeps its address; Connection::socket_ only borrows it)
    std::size_t sending = 0;  // bytes the library has taken and not got rid of yet
    bool ended = false;
    bool ended_properly = false;
};

Connection::Connection() = default;
Connection::Connection(Socket socket) : socket_(std::move(socket)) {}
Connection::Connection(Connection&& other) noexcept = default;
Connection& Connection::operator=(Connection&& other) noexcept {
    if (this != &other) {
        Close();
        socket_ = std::move(other.socket_);
        tls_ = std::move(other.tls_);
    }
    return *this;
}
Connection::~Connection() { Close(); }

void Connection::Close() {
    if (tls_) {
        socket_.Release();
        tls_.reset();
    }
    socket_.Close();
}

int Connection::Send(const void* bytes, std::size_t size) {
    if (!tls_) {
        return socket_.Send(bytes, size);
    }
    if (size == 0) {
        return 0;
    }
    const std::lock_guard lock(EncryptionLibrary());
    const std::size_t part =
        tls_->sending != 0 ? tls_->sending : (std::min)(size, std::size_t{MBEDTLS_SSL_OUT_CONTENT_LEN});
    const int sent = mbedtls_ssl_write(&tls_->ssl, static_cast<const unsigned char*>(bytes), part);
    if (sent == MBEDTLS_ERR_SSL_WANT_WRITE || sent == MBEDTLS_ERR_SSL_WANT_READ) {
        tls_->sending = part;
        return 0;
    }
    tls_->sending = 0;
    return sent > 0 ? sent : -1;
}

int Connection::Receive(void* bytes, std::size_t size) {
    if (!tls_) {
        return socket_.Receive(bytes, size);
    }
    const std::lock_guard lock(EncryptionLibrary());
    while (!tls_->ended) {
        const int got = mbedtls_ssl_read(&tls_->ssl, static_cast<unsigned char*>(bytes), size);
        if (got > 0) {
            return got;
        }
        if (got == MBEDTLS_ERR_SSL_WANT_READ || got == MBEDTLS_ERR_SSL_WANT_WRITE) {
            return 0;
        }
        if (got == MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET) {
            continue;  // (for taking up the connection later: not used)
        }
        tls_->ended = true;
        tls_->ended_properly = got == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY;
    }
    return -1;
}

void Connection::EndSending() {
    if (tls_) {
        const std::lock_guard lock(EncryptionLibrary());
        mbedtls_ssl_close_notify(&tls_->ssl);
    }
    socket_.EndSending();
}

bool Connection::EndedProperly() const { return tls_ && tls_->ended_properly; }

SecureResult ConnectSecurely(const NetAddress& address, int milliseconds, const std::optional<KeyFingerprint>& wanted,
                             const std::atomic<bool>* stop) {
    SecureResult result;
    const auto end = Clock::now() + std::chrono::milliseconds(milliseconds);
    Socket socket = ConnectTo(address, milliseconds, stop);
    if (!socket.valid()) {
        result.problem = "it can't be reached";
        return result;
    }
    auto tls = std::make_unique<Connection::Tls>();
    tls->socket = std::move(socket);
    {
        const std::lock_guard lock(EncryptionLibrary());
        int error = EncryptionLibraryStarted() ? 0 : MBEDTLS_ERR_SSL_INTERNAL_ERROR;
        if (error == 0) {
            error = mbedtls_ssl_config_defaults(&tls->settings, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM,
                                                MBEDTLS_SSL_PRESET_DEFAULT);
        }
        // Who signed the certificate, its name and dates don't matter. That the server holds its key is checked all the
        // same: that is no part of the "verification" turned off here.
        mbedtls_ssl_conf_authmode(&tls->settings, MBEDTLS_SSL_VERIFY_NONE);
        if (error == 0) {
            error = mbedtls_ssl_setup(&tls->ssl, &tls->settings);
        }
        if (error != 0) {
            result.problem = Problem("the encryption can't be set up", error);
            return result;
        }
        mbedtls_ssl_set_bio(&tls->ssl, &tls->socket, SendToSocket, ReceiveFromSocket, nullptr);
    }
    for (;;) {
        int done = 0;
        {
            const std::lock_guard lock(EncryptionLibrary());
            done = mbedtls_ssl_handshake(&tls->ssl);
        }
        if (done == 0) {
            break;
        }
        if (done != MBEDTLS_ERR_SSL_WANT_READ && done != MBEDTLS_ERR_SSL_WANT_WRITE) {
            result.problem =
                done == MBEDTLS_ERR_SSL_CONN_EOF
                    ? "it closed the connection at once: it may be full, or no server of ours"
                    : Problem("it offers no encrypted connection that we can use: an older server, or none of ours",
                              done);
            return result;
        }
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(end - Clock::now()).count();
        if (left <= 0 || (stop != nullptr && *stop)) {
            result.problem = "it doesn't answer";
            return result;
        }
        const std::vector<std::intptr_t> handle{tls->socket.get()};
        const bool reading = done == MBEDTLS_ERR_SSL_WANT_READ;
        WaitForSockets(reading ? handle : std::vector<std::intptr_t>{}, reading ? std::vector<std::intptr_t>{} : handle,
                       static_cast<int>((std::min)(left, decltype(left){kSlice})));
    }
    {
        const std::lock_guard lock(EncryptionLibrary());
        const mbedtls_x509_crt* const certificate = mbedtls_ssl_get_peer_cert(&tls->ssl);
        std::size_t length = 0;
        if (certificate == nullptr ||
            psa_hash_compute(PSA_ALG_SHA_256, certificate->pk_raw.p, certificate->pk_raw.len, result.server.data(),
                             result.server.size(), &length) != PSA_SUCCESS) {
            result.problem = "it has shown no key";
            return result;
        }
    }
    if (wanted && *wanted != result.server) {
        result.problem = "its key is not the one the fingerprint in the address belongs to";
        return result;
    }
    result.connection.socket_ = Socket(tls->socket.get());
    result.connection.tls_ = std::move(tls);
    return result;
}

}  // namespace s3re::platform
