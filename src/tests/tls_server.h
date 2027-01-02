#pragma once

// The other side of an encrypted connection (platform/connection.h), as s3lobby is: a key of its own, made at run time,
// and connections over sockets that never wait.

#include "platform/connection.h"
#include "platform/encryption_library.h"
#include "platform/sockets.h"

#include <mbedtls/ssl.h>
#include <mbedtls/x509_crt.h>
#include <psa/crypto.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <stdexcept>
#include <utility>
#include <vector>

namespace s3re::testing_tls {

inline void Require(bool right, const char* what) {
    if (!right) {
        throw std::runtime_error(what);
    }
}

// A server's key and its certificate, which has signed itself.
class ServerKey {
public:
    ServerKey() {
        const std::lock_guard lock(platform::EncryptionLibrary());
        Require(platform::EncryptionLibraryStarted(), "the library doesn't start");
        mbedtls_pk_init(&key_);
        mbedtls_x509_crt_init(&certificate_);
        psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
        psa_set_key_type(&attributes, PSA_KEY_TYPE_ECC_KEY_PAIR(PSA_ECC_FAMILY_SECP_R1));
        psa_set_key_bits(&attributes, 256);
        psa_set_key_algorithm(&attributes, PSA_ALG_ECDSA(PSA_ALG_ANY_HASH));
        psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_SIGN_HASH | PSA_KEY_USAGE_SIGN_MESSAGE |
                                                 PSA_KEY_USAGE_EXPORT | PSA_KEY_USAGE_COPY | PSA_KEY_USAGE_VERIFY_HASH);
        Require(psa_generate_key(&attributes, &id_) == PSA_SUCCESS, "no key");
        Require(mbedtls_pk_wrap_psa(&key_, id_) == 0, "the key can't be used");

        mbedtls_x509write_cert draft;
        mbedtls_x509write_crt_init(&draft);
        mbedtls_x509write_crt_set_version(&draft, MBEDTLS_X509_CRT_VERSION_3);
        mbedtls_x509write_crt_set_md_alg(&draft, MBEDTLS_MD_SHA256);
        mbedtls_x509write_crt_set_subject_key(&draft, &key_);
        mbedtls_x509write_crt_set_issuer_key(&draft, &key_);
        unsigned char serial[] = {1};
        std::vector<unsigned char> der(4096);
        // (Long over: the dates don't count.)
        const bool drafted = mbedtls_x509write_crt_set_serial_raw(&draft, serial, sizeof(serial)) == 0 &&
                             mbedtls_x509write_crt_set_validity(&draft, "20000101000000", "20000102000000") == 0 &&
                             mbedtls_x509write_crt_set_subject_name(&draft, "CN=test") == 0 &&
                             mbedtls_x509write_crt_set_issuer_name(&draft, "CN=test") == 0;
        const int size = drafted ? mbedtls_x509write_crt_der(&draft, der.data(), der.size()) : -1;
        mbedtls_x509write_crt_free(&draft);
        Require(size > 0, "no certificate");  // (it stands at the end of the buffer)
        Require(mbedtls_x509_crt_parse_der(&certificate_, der.data() + der.size() - size,
                                           static_cast<std::size_t>(size)) == 0,
                "the certificate can't be read");
        std::size_t length = 0;
        Require(psa_hash_compute(PSA_ALG_SHA_256, certificate_.pk_raw.p, certificate_.pk_raw.len, fingerprint_.data(),
                                 fingerprint_.size(), &length) == PSA_SUCCESS,
                "no fingerprint");
    }
    ~ServerKey() {
        const std::lock_guard lock(platform::EncryptionLibrary());
        mbedtls_x509_crt_free(&certificate_);
        mbedtls_pk_free(&key_);
        psa_destroy_key(id_);
    }
    ServerKey(const ServerKey&) = delete;
    ServerKey& operator=(const ServerKey&) = delete;

    const platform::KeyFingerprint& Fingerprint() const { return fingerprint_; }
    mbedtls_pk_context* Key() { return &key_; }
    mbedtls_x509_crt* Certificate() { return &certificate_; }

private:
    psa_key_id_t id_ = 0;
    mbedtls_pk_context key_;
    mbedtls_x509_crt certificate_;
    platform::KeyFingerprint fingerprint_{};
};

// One connection, from the accepted socket on. The handshake is part of the first Receive or Send; both are like a
// Socket's.
class ServerConnection {
public:
    // `signer`: whose key signs (a thief of the certificate has another one than it belongs to).
    ServerConnection(platform::Socket socket, ServerKey* key, ServerKey* signer = nullptr)
        : socket_(std::move(socket)) {
        const std::lock_guard lock(platform::EncryptionLibrary());
        mbedtls_ssl_init(&ssl_);
        mbedtls_ssl_config_init(&settings_);
        Require(mbedtls_ssl_config_defaults(&settings_, MBEDTLS_SSL_IS_SERVER, MBEDTLS_SSL_TRANSPORT_STREAM,
                                            MBEDTLS_SSL_PRESET_DEFAULT) == 0 &&
                    mbedtls_ssl_conf_own_cert(&settings_, key->Certificate(), (signer ? signer : key)->Key()) == 0 &&
                    mbedtls_ssl_setup(&ssl_, &settings_) == 0,
                "no server side");
        mbedtls_ssl_set_bio(&ssl_, this, SendToSocket, ReceiveFromSocket, nullptr);
    }
    ~ServerConnection() {
        const std::lock_guard lock(platform::EncryptionLibrary());
        mbedtls_ssl_free(&ssl_);
        mbedtls_ssl_config_free(&settings_);
    }
    ServerConnection(const ServerConnection&) = delete;
    ServerConnection& operator=(const ServerConnection&) = delete;

    int Send(const void* bytes, std::size_t size) {
        const std::lock_guard lock(platform::EncryptionLibrary());
        const std::size_t part = sending_ != 0 ? sending_ : (std::min)(size, std::size_t{16384});
        const int sent = Outcome(mbedtls_ssl_write(&ssl_, static_cast<const unsigned char*>(bytes), part));
        sending_ = sent == 0 ? part : 0;
        return sent;
    }
    int Receive(void* bytes, std::size_t size) {
        const std::lock_guard lock(platform::EncryptionLibrary());
        return Outcome(mbedtls_ssl_read(&ssl_, static_cast<unsigned char*>(bytes), size));
    }
    void Goodbye() {
        const std::lock_guard lock(platform::EncryptionLibrary());
        mbedtls_ssl_close_notify(&ssl_);
    }
    // Ends the connection without a goodbye.
    void CutOff() { socket_.Close(); }

    // Everything that went over the wire, both ways, as somebody on the way sees it.
    std::vector<std::uint8_t> Wire() const {
        const std::lock_guard lock(platform::EncryptionLibrary());
        return wire_;
    }
    // At most so many bytes at once go in or out: a slow network.
    void Trickle(std::size_t most) { most_ = most; }

private:
    static int Outcome(int done) {
        return done > 0 ? done : done == MBEDTLS_ERR_SSL_WANT_READ || done == MBEDTLS_ERR_SSL_WANT_WRITE ? 0 : -1;
    }
    int Passed(int count, const unsigned char* bytes, int none) {
        if (count <= 0) {
            return count == 0 ? none : MBEDTLS_ERR_SSL_CONN_EOF;
        }
        wire_.insert(wire_.end(), bytes, bytes + count);
        return count;
    }
    static int SendToSocket(void* self, const unsigned char* bytes, std::size_t size) {
        auto* const side = static_cast<ServerConnection*>(self);
        return side->Passed(side->socket_.Send(bytes, (std::min)(size, side->most_)), bytes,
                            MBEDTLS_ERR_SSL_WANT_WRITE);
    }
    static int ReceiveFromSocket(void* self, unsigned char* bytes, std::size_t size) {
        auto* const side = static_cast<ServerConnection*>(self);
        return side->Passed(side->socket_.Receive(bytes, (std::min)(size, side->most_)), bytes,
                            MBEDTLS_ERR_SSL_WANT_READ);
    }

    platform::Socket socket_;
    mbedtls_ssl_context ssl_;
    mbedtls_ssl_config settings_;
    std::size_t sending_ = 0;
    std::size_t most_ = ~std::size_t{0};
    std::vector<std::uint8_t> wire_;
};

}  // namespace s3re::testing_tls
