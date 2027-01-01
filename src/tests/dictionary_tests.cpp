// The game's dictionaries: the order of their keys, what happens to a key that is there already, and above all the
// random numbers they draw, which the original shares with the rest of the thread: each entry that is put in draws,
// one that is refused does not. Worked out by hand from the original's random level 0x60bca0, apart from our code.

#include "game/globals.h"
#include "msvc6/random.h"
#include "watcom/value_skip_list.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <initializer_list>
#include <memory>
#include <string>

namespace s3re {
namespace {

using game::g_skipListRandomBits;
using game::g_skipListRandomBitsLeft;

// The dictionary under test, with the operations the game uses.
class Numbers {
    using Dictionary = watcom::WCValSkipListDict<int, int>;
    using Node = Dictionary::Node;

public:
    Numbers() : dictionary_(std::make_unique<Dictionary>(3u, 8u)) {}
    Numbers(const Numbers& other) : dictionary_(std::make_unique<Dictionary>(*other.dictionary_)) {}

    bool Insert(int key, int value) {
        const Dictionary::Pair pair{key, value};
        return dictionary_->Plain()->BaseInsert(&pair) != nullptr;
    }
    int* Find(int key) {
        watcom::SkipLinks* const links = dictionary_->Plain()->BaseFind(&key);
        return links != nullptr ? Node::Of(links)->pair.Value() : nullptr;
    }
    int& ValueOf(int key) { return *dictionary_->ValueOf(key); }
    bool Remove(int key) { return dictionary_->Plain()->BaseRemove(&key) != 0; }
    void Clear() { dictionary_->Clear(); }
    int Size() const { return dictionary_->count; }
    template <typename Visit>
    void ForEach(Visit visit) {
        for (watcom::WCValSkipListDictIter<int, int> entry(*dictionary_); ++entry != 0;) {
            visit(entry.Entry().key, *entry.Entry().Value());
        }
    }

private:
    std::unique_ptr<Dictionary> dictionary_;
};

std::string Text(Numbers& numbers) {
    std::string text;
    numbers.ForEach([&](int key, int value) { text += std::to_string(key) + ':' + std::to_string(value) + ' '; });
    return text;
}

// The random numbers from a known start, and what is left of them.
class Dictionaries : public testing::Test {
protected:
    void SetUp() override { Seed(1); }

    static void Seed(std::uint32_t seed) {
        msvc6::SeedRand(seed);
        g_skipListRandomBits = 0;
        g_skipListRandomBitsLeft = 7;
    }
    static void ExpectDrawn(std::uint32_t bits, std::int32_t left, std::uint32_t nextRandom) {
        EXPECT_EQ(bits, g_skipListRandomBits);
        EXPECT_EQ(left, g_skipListRandomBitsLeft);
        EXPECT_EQ(nextRandom, msvc6::Rand());
    }
    static void Fill(Numbers& numbers, int count) {
        for (int key = 0; key < count; ++key) {
            EXPECT_TRUE(numbers.Insert(key, -key));
        }
    }
};

TEST_F(Dictionaries, EntriesAreInTheOrderOfTheirKeys) {
    Numbers numbers;
    for (const int key : {5, -3, 9, 0, 7}) {
        EXPECT_TRUE(numbers.Insert(key, key * 10));
    }
    EXPECT_EQ(std::string("-3:-30 0:0 5:50 7:70 9:90 "), Text(numbers));
    EXPECT_EQ(5, numbers.Size());
}

TEST_F(Dictionaries, AnExistingKeyIsRefusedAndKeepsItsValue) {
    Numbers numbers;
    EXPECT_TRUE(numbers.Insert(4, 1));
    EXPECT_FALSE(numbers.Insert(4, 2));
    EXPECT_EQ(std::string("4:1 "), Text(numbers));
}

TEST_F(Dictionaries, FindGivesTheValueOrNothing) {
    Numbers numbers;
    EXPECT_EQ(nullptr, numbers.Find(1));
    numbers.Insert(1, 10);
    numbers.Insert(3, 30);
    ASSERT_NE(nullptr, numbers.Find(3));
    *numbers.Find(3) = 31;
    EXPECT_EQ(31, *numbers.Find(3));
    EXPECT_EQ(nullptr, numbers.Find(2));
    EXPECT_EQ(2, numbers.Size());
}

TEST_F(Dictionaries, ValueOfAMissingKeyPutsItIn) {
    Numbers numbers;
    numbers.ValueOf(8) = 80;
    numbers.ValueOf(2) = 20;
    numbers.ValueOf(8) += 1;
    EXPECT_EQ(std::string("2:20 8:81 "), Text(numbers));
}

TEST_F(Dictionaries, RemoveTellsWhetherTheKeyWasThere) {
    Numbers numbers;
    Fill(numbers, 5);
    EXPECT_TRUE(numbers.Remove(0));
    EXPECT_TRUE(numbers.Remove(2));
    EXPECT_TRUE(numbers.Remove(4));
    EXPECT_FALSE(numbers.Remove(2));
    EXPECT_FALSE(numbers.Remove(77));
    EXPECT_EQ(std::string("1:-1 3:-3 "), Text(numbers));
}

TEST_F(Dictionaries, ClearedItTakesTheSameKeysAgain) {
    Numbers numbers;
    Fill(numbers, 30);
    numbers.Clear();
    EXPECT_EQ(0, numbers.Size());
    EXPECT_EQ(std::string(), Text(numbers));
    EXPECT_TRUE(numbers.Insert(3, 1));
    EXPECT_EQ(std::string("3:1 "), Text(numbers));
}

TEST_F(Dictionaries, AWalkSeesWhatIsPutInBehindItAndNotWhatIsTakenOut) {
    Numbers numbers;
    Fill(numbers, 6);
    std::string seen;
    numbers.ForEach([&](int key, int) {
        seen += std::to_string(key) + ' ';
        if (key == 1) {
            numbers.Remove(0);
            numbers.Remove(3);
            numbers.Insert(10, 0);
        }
    });
    EXPECT_EQ(std::string("0 1 2 4 5 10 "), seen);
}

TEST_F(Dictionaries, EveryEntryDrawsItsLevel) {
    struct Case {
        std::uint32_t seed;
        int count;
        std::uint32_t bits;
        std::int32_t left;
        std::uint32_t nextRandom;
    };
    for (const Case& expected :
         {Case{1, 0, 0, 7, 41}, Case{1, 1, 10, 6, 18467}, Case{1, 5, 288, 4, 6334}, Case{1, 6, 4, 1, 6334},
          Case{1, 7, 1583, 6, 26500}, Case{1, 20, 74, 3, 15724}, Case{1, 40, 26962, 7, 24464},
          Case{1, 100, 301, 5, 5436}, Case{77, 30, 218, 5, 3890}}) {
        SCOPED_TRACE(expected.count);
        Seed(expected.seed);
        Numbers numbers;
        Fill(numbers, expected.count);
        ExpectDrawn(expected.bits, expected.left, expected.nextRandom);
    }
}

TEST_F(Dictionaries, ValueOfDrawsForAMissingKeyOnly) {
    Numbers numbers;
    for (const int key : {1, 1, 2, 3, 2, 4, 5, 1}) {
        numbers.ValueOf(key) = 0;
    }
    ExpectDrawn(288, 4, 6334);  // five entries
}

TEST_F(Dictionaries, NothingElseDraws) {
    Numbers numbers;
    Fill(numbers, 5);
    EXPECT_FALSE(numbers.Insert(3, 0));
    numbers.Find(3);
    numbers.Find(33);
    numbers.Remove(1);
    numbers.Remove(33);
    numbers.Clear();
    ExpectDrawn(288, 4, 6334);
}

TEST_F(Dictionaries, ACopyDrawsForEachOfItsEntries) {
    Numbers numbers;
    Fill(numbers, 20);
    Numbers copy(numbers);
    EXPECT_EQ(Text(numbers), Text(copy));
    ExpectDrawn(26962, 7, 24464);  // forty entries
    copy.ValueOf(3) = 1;
    EXPECT_EQ(-3, *numbers.Find(3));
}

}  // namespace
}  // namespace s3re
