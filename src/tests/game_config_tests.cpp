// The game's configuration: which folder holds which files. Expected values: the original's tables and comparisons
// (0x414050, 0x412830), whose unsigned numbers made the ones below zero the highest of all.

#include "game/globals.h"

#include <gtest/gtest.h>

#include <string>

namespace s3re::game {
namespace {

TEST(GameConfig, TheSlotOfAKindOfFiles) {
    const GameConfig config;
    EXPECT_EQ(0, config.PathIndexForFileKind(1));
    EXPECT_EQ(-1, config.PathIndexForFileKind(2));
    EXPECT_EQ(-2, config.PathIndexForFileKind(15));
    EXPECT_EQ(3, config.PathIndexForFileKind(16));
    for (const int unknown : {0, -1, 17}) {
        EXPECT_ANY_THROW(static_cast<void>(config.PathIndexForFileKind(unknown))) << unknown;
    }
}

TEST(GameConfig, AnUnknownSlotIsTheLast) {
    GameConfig config;
    config.SetCDDrive(0, "first");
    config.SetCDDrive(4, "fifth");
    config.SetCDDrive(-1, "below");
    EXPECT_EQ("below", config.PathString(5));
    config.SetCDDrive(7, "above");
    EXPECT_EQ("above", config.PathString(5));
    EXPECT_EQ("first", config.PathString(0));
    EXPECT_EQ("fifth", config.PathString(4));
}

}  // namespace
}  // namespace s3re::game
