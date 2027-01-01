// The game's linked lists of pointers (a drawer's surfaces, the threads, what a thread waits for): their order, what
// a wrong index gives, and what a walk sees of a list that changes under it.

#include "containers/vector.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <string>

namespace s3re {
namespace {

// The list under test, with the operations the game uses.
class Names {
public:
    void Append(const char* name) { list_.Append(name); }
    // Takes the element at `index` out and returns it; null: the list is empty.
    const char* Take(std::int32_t index) {
        const char* const name = list_.ValueAt(index);
        list_.RemoveAt(index);
        return name;
    }
    std::int32_t Size() const { return static_cast<std::int32_t>(list_.size()); }
    void Clear() { list_.Clear(); }
    template <typename Visit>
    void ForEach(Visit visit) {
        for (std::uint32_t i = 0; i < list_.size(); ++i) {
            visit(list_[i]);
        }
    }

private:
    containers::Vector<const char*> list_;
};

std::string Text(Names& names) {
    std::string text;
    names.ForEach([&](const char* name) { text += name; });
    return text;
}

class Lists : public testing::Test {
protected:
    void SetUp() override {
        for (const char* const name : {"a", "b", "c", "d"}) {
            names.Append(name);
        }
    }
    Names names;
};

TEST_F(Lists, ElementsStayInTheOrderTheyCame) {
    EXPECT_EQ(std::string("abcd"), Text(names));
    EXPECT_EQ(4, names.Size());
}

TEST_F(Lists, TakeGivesTheElementAtTheIndex) {
    EXPECT_STREQ("c", names.Take(2));
    EXPECT_STREQ("d", names.Take(2));
    EXPECT_STREQ("a", names.Take(0));
    names.Append("e");
    EXPECT_EQ(std::string("be"), Text(names));
}

// A surface that isn't in the drawer's list is looked up as -1, and the first one goes.
TEST_F(Lists, TakeWithAWrongIndexGivesTheNearestElement) {
    EXPECT_STREQ("a", names.Take(-1));
    EXPECT_STREQ("d", names.Take(99));
    EXPECT_EQ(std::string("bc"), Text(names));
}

TEST_F(Lists, TakeFromAnEmptyListGivesNothing) {
    names.Clear();
    EXPECT_EQ(nullptr, names.Take(0));
    EXPECT_EQ(nullptr, names.Take(-1));
    EXPECT_EQ(0, names.Size());
    names.Append("x");
    EXPECT_EQ(std::string("x"), Text(names));
}

TEST_F(Lists, AWalkSeesWhatIsAppendedMeanwhile) {
    std::string seen;
    names.ForEach([&](const char* name) {
        seen += name;
        if (seen == "ab") {
            names.Append("e");
        }
    });
    EXPECT_EQ(std::string("abcde"), seen);
}

// An object in a list that owns it: it says what is left in the list when it goes.
struct Owned {
    containers::Vector<Owned*>* list;
    std::string* told;
    ~Owned() { *told += std::to_string(list->size()) + (list->Contains(this) ? "! " : " "); }
};

TEST(OwningList, EachOneIsOutOfTheListBeforeItGoes) {
    containers::Vector<Owned*> list;
    std::string told;
    for (int i = 0; i < 3; ++i) {
        list.Append(new Owned{&list, &told});
    }
    containers::DeleteAll(list);
    EXPECT_EQ(std::string("2 1 0 "), told);
}

}  // namespace
}  // namespace s3re
