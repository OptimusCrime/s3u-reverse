// Runs the unit tests (unit_test.h).

#include "tests/unit_test.h"

#include <cstdio>
#include <exception>
#include <string_view>

namespace s3re::tests {

namespace {
int g_failures = 0;  // of the test that runs
}  // namespace

std::vector<Test>& Tests() {
    static std::vector<Test> tests;
    return tests;
}

void Failed(const char* file, int line, const std::string& what) {
    ++g_failures;
    std::printf("%s:%d: %s\n", file, line, what.c_str());
}

namespace {

bool IsWanted(std::string_view name, int count, char** parts) {
    for (int i = 1; i < count; ++i) {
        if (name.find(parts[i]) != std::string_view::npos) {
            return true;
        }
    }
    return count <= 1;
}

bool Passes(const Test& test) {
    g_failures = 0;
    try {
        test.run();
    } catch (const std::exception& error) {
        Failed(test.name, 0, std::string("exception: ") + error.what());
    } catch (...) {
        Failed(test.name, 0, "an unknown exception");
    }
    return g_failures == 0;
}

}  // namespace
}  // namespace s3re::tests

int main(int count, char** arguments) {
    int run = 0;
    int failed = 0;
    for (const auto& test : s3re::tests::Tests()) {
        if (!s3re::tests::IsWanted(test.name, count, arguments)) {
            continue;
        }
        ++run;
        if (!s3re::tests::Passes(test)) {
            ++failed;
            std::printf("FAILED %s\n", test.name);
        }
    }
    std::printf("%d tests, %d failed\n", run, failed);
    return run > 0 && failed == 0 ? 0 : 1;
}
