// The game's exceptions: caught by their base they keep their text and their number, also from one thread to another.

#include "game/framework/directx_input_layout.h"
#include "game/framework/exceptions.h"
#include "game/framework/network_error.h"
#include "game/net/lobby_errors_layout.h"

#include <gtest/gtest.h>

#include <exception>
#include <string>
#include <thread>

namespace s3re {
namespace {

using namespace game;

// What the base class says about a thrown exception.
template <class Thrown>
std::uint32_t CodeThroughBase(const Thrown& thrown) {
    try {
        throw Thrown(thrown);
    } catch (const framework::CException& exception) {
        return exception.GetCode();
    }
}

TEST(Exceptions, NumberThroughTheBaseClass) {
    EXPECT_EQ(CodeThroughBase(framework::CHResult("call", 0x80070005, "place")), 0x80070005);
    EXPECT_EQ(CodeThroughBase(framework::CMCIException("call", 263)), 263u);
    EXPECT_EQ(CodeThroughBase(framework::CDirectDrawException(-5, "Flip")), 0xfffffffb);
    EXPECT_EQ(CodeThroughBase(lobby::CSocketError("bind", 10048)), 10048u);
    EXPECT_EQ(CodeThroughBase(lobby::CLobbyClientError("list", 7)), 7u);
    EXPECT_EQ(CodeThroughBase(framework::NetworkException(framework::NetworkError::kTimeout, "Open")), 0x887700f0);
    EXPECT_EQ(CodeThroughBase(framework::CTimeout("wait")), 0u);
}

TEST(Exceptions, KeepsItsClassOnTheWayToAnotherThread) {
    std::exception_ptr sent;
    std::thread thrower([&sent] {
        try {
            throw framework::CFileNotFound("SND/Siedler3_00.dat");
        } catch (...) {
            sent = std::current_exception();
        }
    });
    thrower.join();
    try {
        std::rethrow_exception(sent);
    } catch (const framework::CException& exception) {
        EXPECT_NE(exception.Describe().find("SND/Siedler3_00.dat"), std::string::npos);
        return;
    }
    FAIL() << "not caught by its base class";
}

}  // namespace
}  // namespace s3re
