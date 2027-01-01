// The game's linked lists of pointers (a drawer's surfaces, the threads, what a thread waits for): their order, what
// a wrong index gives, and what a walk sees of a list that changes under it.

#include "game/framework/waitable_bag.h"
#include "watcom/value_slist.h"
#include "watcom/value_slist_iter.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <string>

namespace s3re {
namespace watcom {
SLink* WCPtrListBase_NewLink(IsvSList* self, void* const* value);
}
namespace {

// The list under test, with the operations the game uses.
class Names {
public:
    void Append(const char* name) {
        void* const element = const_cast<char*>(name);
        game::framework::AppendLink(&list_, watcom::WCPtrListBase_NewLink(&list_, &element));
    }
    // Takes the element at `index` out and returns it; null: the list is empty.
    const char* Take(std::int32_t index) {
        watcom::SLink* const link = list_.Get(index);
        if (link == nullptr) {
            return nullptr;
        }
        const auto* const name = static_cast<const char*>(link->element);
        list_.DestroyLink(link);
        return name;
    }
    std::int32_t Size() const { return list_.count; }
    void Clear() { list_.ClearAndDestroy(); }
    template <typename Visit>
    void ForEach(Visit visit) {
        for (watcom::WCPtrSListIter<char> walk(&list_); walk.Advance(1) != nullptr;) {
            visit(walk.Current());
        }
    }

private:
    watcom::WCPtrSList<char> list_;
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

}  // namespace
}  // namespace s3re
