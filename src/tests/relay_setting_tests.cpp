// Where the relay's address comes from (host/relay_settings.h, portable/launch_options.h, settings_command.h).

#include "host/network_session.h"
#include "host/relay_settings.h"
#include "launch_options.h"
#include "settings_command.h"

#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace s3re::host {
namespace {

using Words = std::vector<std::string>;
using Variables = std::vector<std::pair<std::string, std::string>>;

// Empty: not set any more.
void SetVariable(const char* name, const std::string& value) {
#ifdef _WIN32
    _putenv_s(name, value.c_str());
#else
    if (value.empty()) {
        unsetenv(name);
    } else {
        setenv(name, value.c_str(), 1);
    }
#endif
}

TEST(RelayAddress, ANameOrANumberWithOrWithoutAPort) {
    EXPECT_EQ(RelayAddressOf("relay.example.org"), (ServerAddress{"relay.example.org", 3346, std::nullopt}));
    EXPECT_EQ(RelayAddressOf("192.0.2.7:1"), (ServerAddress{"192.0.2.7", 1, std::nullopt}));
    EXPECT_EQ(RelayAddressOf("My-PC_2:65535"), (ServerAddress{"My-PC_2", 65535, std::nullopt}));
}

TEST(RelayAddress, EverythingElseIsRefused) {
    for (const char* const text :
         {"", ":3346", "host:", "host:0", "host:65536", "host:-1", "host:+1", "host: 1", "host:12x", "host:1:2",
          "a host", " host", "host ", "http://host", "host/relay", "[::1]:3346", "h\xc3\xb6st"}) {
        EXPECT_EQ(RelayAddressOf(text), std::nullopt) << text;
    }
}

TEST(RelayChoice, TheOptionGoesBeforeTheStoredOne) {
    const RelayChoice stored{"stored:1", "stored key"};
    EXPECT_EQ(ChooseRelay({}, {}), RelayChoice{});
    EXPECT_EQ(ChooseRelay({}, stored), stored);
    EXPECT_EQ(ChooseRelay({"option:2", "option key"}, stored), (RelayChoice{"option:2", "option key"}));
    EXPECT_EQ(ChooseRelay({"option:2", ""}, stored), (RelayChoice{"option:2", ""}));  // (not the other relay's key)
    EXPECT_EQ(ChooseRelay({"", "option key"}, stored), (RelayChoice{"stored:1", "option key"}));
    EXPECT_EQ(ChooseRelay({"none", ""}, stored), RelayChoice{});
    EXPECT_EQ(ChooseRelay({}, {"none", "stored key"}), RelayChoice{});
    // A wrong address is not replaced by another one: the network layer says what is wrong with it.
    EXPECT_EQ(ChooseRelay({"wrong:0", ""}, stored).address, "wrong:0");
}

TEST(LaunchOptions, TheRelaysAreTakenOutOfTheLine) {
    Words words{"s3re",
                "-map",
                "a.map",
                "--network-relay",
                "my-play.org:7",
                "-nopatch",
                "--network-relay-key=a=b",
                "--lobby-server",
                "my-lobby.org:8#abcd"};
    Variables variables;
    EXPECT_EQ(portable::TakeLaunchOptions(&words, &variables), "");
    EXPECT_EQ(words, (Words{"s3re", "-map", "a.map", "-nopatch"}));
    EXPECT_EQ(variables, (Variables{{"S3RE_NETWORK_RELAY", "my-play.org:7"},
                                    {"S3RE_NETWORK_RELAY_KEY", "a=b"},
                                    {"S3RE_LOBBY_SERVER", "my-lobby.org:8#abcd"}}));
}

TEST(LaunchOptions, AnOptionWithoutItsValueIsAnError) {
    for (const Words& line : {Words{"s3re", "--network-relay"}, Words{"s3re", "--network-relay="},
                              Words{"s3re", "--network-relay", "--network-relay-key", "x"}}) {
        Words words = line;
        Variables variables;
        EXPECT_EQ(portable::TakeLaunchOptions(&words, &variables), "--network-relay needs a value");
    }
}

// The stored setting, in a file of the test's own.
class StoredRelaySetting : public testing::Test {
protected:
    StoredRelaySetting()
        : file_(std::filesystem::temp_directory_path() /
                (std::string("s3re-") + testing::UnitTest::GetInstance()->current_test_info()->name() + ".txt")) {
        SetVariable("S3RE_SETTINGS", file_.string());
        SetVariable("S3RE_NETWORK_RELAY", "");
        SetVariable("S3RE_NETWORK_RELAY_KEY", "");
    }
    ~StoredRelaySetting() noexcept override {
        Change({"NetworkRelay=none", "NetworkRelayKey=none"});
        SetVariable("S3RE_SETTINGS", "");
        SetVariable("S3RE_NETWORK_RELAY", "");
        std::error_code ignored;
        std::filesystem::remove(file_, ignored);
    }

    // "s3re --settings ..."; the program's exit code.
    static int Change(Words changes) {
        changes.insert(changes.begin(), {"s3re", "--settings"});
        std::vector<char*> arguments;
        for (std::string& word : changes) {
            arguments.push_back(word.data());
        }
        int code = -1;
        EXPECT_TRUE(portable::SettingsCommand(static_cast<int>(arguments.size()), arguments.data(), &code));
        return code;
    }

    std::filesystem::path file_;
};

TEST_F(StoredRelaySetting, IsUsedWithoutAnOption) {
    EXPECT_EQ(Change({"NetworkRelay=relay.example.org:7000", "NetworkRelayKey=a \"key\""}), 0);
    EXPECT_EQ(StoredRelay(), (RelayChoice{"relay.example.org:7000", "a \"key\""}));
    EXPECT_EQ(NetworkOptionsOfLauncher().relay, "relay.example.org:7000");
    EXPECT_EQ(NetworkOptionsOfLauncher().relay_key, "a \"key\"");
    SetVariable("S3RE_NETWORK_RELAY", "other.example.org");
    EXPECT_EQ(NetworkOptionsOfLauncher().relay, "other.example.org");
    EXPECT_EQ(NetworkOptionsOfLauncher().relay_key, "");
    SetVariable("S3RE_NETWORK_RELAY", "none");
    EXPECT_EQ(NetworkOptionsOfLauncher().relay, "");
}

TEST_F(StoredRelaySetting, AWrongAddressIsNotStored) {
    EXPECT_EQ(Change({"NetworkRelay=relay.example.org"}), 0);
    EXPECT_EQ(Change({"NetworkRelay=relay.example.org:none"}), 1);
    EXPECT_EQ(StoredRelay().address, "relay.example.org");
    EXPECT_EQ(Change({"NetworkRelay=none"}), 0);
    EXPECT_EQ(StoredRelay(), RelayChoice{});
    // Neither is one whose fingerprint is none, for the lobby server as well.
    EXPECT_EQ(Change({"LobbyServer=lobby.example.org:3344"}), 0);
    EXPECT_EQ(Change({"LobbyServer=lobby.example.org#abcd", "NetworkRelay=relay.example.org#"}), 1);
    EXPECT_EQ(StoredLobbyServer(), "lobby.example.org:3344");
    EXPECT_EQ(StoredRelay(), RelayChoice{});
    EXPECT_EQ(Change({"LobbyServer=none"}), 0);
    EXPECT_EQ(StoredLobbyServer(), "");
}

// A wrong one in the environment (or written into the settings by hand): said in the log, and games go on without.
TEST(WrongRelay, IsNotUsed) {
    const std::string tooLong(300, 'a');
    SetVariable("S3RE_NETWORK_RELAY", tooLong + ":x");
    EXPECT_EQ(NetworkOptionsOfLauncher().relay, tooLong + ":x");
    SetVariable("S3RE_NETWORK_RELAY", "");
    NetworkSession host("", {.loopback_only = true, .relay = "host:0"});
    host.Host({.name = "The game"}, "");
    EXPECT_EQ(host.Description().name, "The game");
    host.Close();
}

}  // namespace
}  // namespace s3re::host
