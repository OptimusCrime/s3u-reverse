# Mbed TLS (Apache License 2.0 or GPL 2.0 or later, at the user's choice): TLS 1.3 for the connections to our lobby server
# and relay (src/platform/tls_connection.cpp; user decision 2027-01-02). The 4.1 branch gets security fixes until March
# 2029. Only what TLS 1.3 needs is built (mbedtls/*.h here), linked in statically.

include(FetchContent)

enable_language(C)

set(ENABLE_PROGRAMS OFF)
set(ENABLE_TESTING OFF)
set(GEN_FILES OFF)
set(MBEDTLS_FATAL_WARNINGS OFF)
set(MBEDTLS_CONFIG_FILE "${CMAKE_CURRENT_LIST_DIR}/mbedtls/tls_config.h")
set(TF_PSA_CRYPTO_CONFIG_FILE "${CMAKE_CURRENT_LIST_DIR}/mbedtls/crypto_config.h")
FetchContent_Declare(mbedtls
    URL https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-4.1.2/mbedtls-4.1.2.tar.bz2
    URL_HASH SHA256=392215e5e4846df04e2f4c4516079303bd73edde837d8f3e68fb4d4d7ddf0126
    DOWNLOAD_EXTRACT_TIMESTAMP ON
    EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(mbedtls)
