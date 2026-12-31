# GoogleTest (BSD licence) for the unit tests in src/tests; nothing of it is in the game.

include(FetchContent)

set(INSTALL_GTEST OFF CACHE INTERNAL "")
set(BUILD_GMOCK OFF CACHE INTERNAL "")
# (The C++ runtime is linked statically, CMakeLists.txt.)
set(gtest_force_shared_crt OFF CACHE INTERNAL "")

FetchContent_Declare(googletest
    URL https://github.com/google/googletest/releases/download/v1.17.0/googletest-1.17.0.tar.gz
    URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
    EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(googletest)
