// The game's lists: the order of their elements, equal ones, and what a wrong index gives, as in the original's
// library (Watcom's vectors, which gave the same results in these tests before containers/vector.h took their place). The simulation and the network depend on it.

#include "containers/vector.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <initializer_list>
#include <string>

namespace s3re {
namespace {

template <typename T>
using List = containers::Vector<T>;
template <typename T>
using SortedList = containers::SortedVector<T>;
template <typename T>
using SortedPointerList = containers::SortedPointerVector<T>;

template <typename Vector>
std::string Text(const Vector& list) {
    std::string text;
    for (const auto& value : list) {
        text += std::to_string(value) + ' ';
    }
    return text;
}

template <typename Vector>
Vector Filled(std::initializer_list<int> values) {
    Vector list;
    for (const int value : values) {
        list.Append(value);
    }
    return list;
}

TEST(Containers, List_InsertAtPutsBeforeAndClampsTheIndex) {
    auto list = Filled<List<int>>({1, 2, 3});
    list.InsertAt(1, 10);
    list.InsertAt(-5, 20);
    list.InsertAt(99, 30);
    EXPECT_EQ(std::string("20 1 10 2 3 30 "), Text(list));
}

TEST(Containers, List_WrongIndexGivesTheNearestElement) {
    auto list = Filled<List<int>>({1, 2, 3});
    EXPECT_EQ(1, list.At(-1));
    EXPECT_EQ(2, list.At(1));
    EXPECT_EQ(3, list.At(3));
    EXPECT_EQ(3, list.ValueAt(1000));
    EXPECT_EQ(3u, list.size());
}

TEST(Containers, List_IndexIntoAnEmptyListMakesAnElement) {
    List<int> list;
    EXPECT_EQ(0, list.ValueAt(7));
    EXPECT_EQ(0u, list.size());
    list.At(7) = 5;
    EXPECT_EQ(std::string("5 "), Text(list));

    List<int> cleared = Filled<List<int>>({1, 2});
    cleared.Clear();
    cleared.At(-1) = 6;
    EXPECT_EQ(std::string("6 "), Text(cleared));
}

TEST(Containers, List_RemoveAtKeepsTheOrder) {
    auto list = Filled<List<int>>({1, 2, 3, 4});
    list.RemoveAt(1);
    list.RemoveAt(2);
    list.RemoveAt(0);
    EXPECT_EQ(std::string("3 "), Text(list));
}

TEST(Containers, List_FindsTheFirstEqualFromAnIndexOn) {
    const auto list = Filled<List<int>>({4, 7, 4, 7});
    EXPECT_EQ(1, list.IndexOf(7));
    EXPECT_EQ(3, list.IndexOf(7, 2));
    EXPECT_EQ(-1, list.IndexOf(4, 3));
    EXPECT_EQ(-1, list.IndexOf(5));
    EXPECT_EQ(-1, List<int>().IndexOf(0));
}

TEST(Containers, List_ElementsAddedWhileWalkingAreVisited) {
    auto list = Filled<List<int>>({3});
    for (std::uint32_t i = 0; i < list.size(); ++i) {
        if (list[i] > 0) {
            list.Append(list[i] - 1);
        }
        if (list[i] == 2) {
            list.InsertAt(0, 9);  // (this one moves the others: the 2 comes again)
        }
        if (list.size() > 12) {
            break;
        }
    }
    EXPECT_EQ(std::string("9 9 9 9 9 9 3 2 1 1 1 1 1 1 "), Text(list));
}

TEST(Containers, List_ACopyIsItsOwn) {
    const auto list = Filled<List<int>>({1, 2});
    auto copy = list;
    copy.Append(3);
    copy[0] = 8;
    EXPECT_EQ(std::string("1 2 "), Text(list));
    copy = list;
    EXPECT_EQ(std::string("1 2 "), Text(copy));
}

// An element that counts: some of the game's (DirkPlayer, PlayerIndex) aren't the same after a copy, so when they
// are copied can be seen.
struct Counted {
    static inline int copies = 0;
    static inline int assignments = 0;
    static inline int alive = 0;

    explicit Counted(int number = 0) : value(number) { ++alive; }
    Counted(const Counted& other) : value(other.value) {
        ++copies;
        ++alive;
    }
    Counted& operator=(const Counted& other) {
        value = other.value;
        ++assignments;
        return *this;
    }
    ~Counted() { --alive; }
    bool operator==(const Counted& other) const { return value == other.value; }

    int value;
};

TEST(Containers, List_CopiesItsElementsOnlyWhenItGrowsByFive) {
    Counted::copies = Counted::assignments = Counted::alive = 0;
    {
        const Counted element(1);
        List<Counted> list;
        for (int i = 0; i < 10; ++i) {
            list.Append(element);
        }
        EXPECT_EQ(10, Counted::copies);
        list.Append(element);  // room for 15
        EXPECT_EQ(21, Counted::copies);
        for (int i = 0; i < 4; ++i) {
            list.Append(element);
        }
        EXPECT_EQ(25, Counted::copies);
        list.Append(element);
        EXPECT_EQ(41, Counted::copies);
        EXPECT_EQ(0, Counted::assignments);
        EXPECT_EQ(17, Counted::alive);

        list.Clear();  // gives the memory back: then room for 5
        EXPECT_EQ(1, Counted::alive);
        Counted::copies = 0;
        for (int i = 0; i < 6; ++i) {
            list.Append(element);
        }
        EXPECT_EQ(11, Counted::copies);
    }
    EXPECT_EQ(0, Counted::alive);
}

TEST(Containers, List_InsertingAndRemovingMovesByAssignment) {
    List<Counted> list;
    for (int i = 0; i < 4; ++i) {
        list.Append(Counted(i));
    }
    const Counted element(9);
    Counted::copies = Counted::assignments = 0;
    list.InsertAt(1, element);
    EXPECT_EQ(1, Counted::copies);       // the last one, behind itself
    EXPECT_EQ(3, Counted::assignments);  // two moved on, and the new one
    Counted::copies = Counted::assignments = 0;
    list.RemoveAt(1);
    EXPECT_EQ(0, Counted::copies);
    EXPECT_EQ(3, Counted::assignments);
    EXPECT_EQ(3, list[3].value);

    Counted::copies = 0;
    const List<Counted> copy = list;
    EXPECT_EQ(4, Counted::copies);
}

struct Entry {
    int key = 0;
    int mark = 0;
    bool operator==(const Entry& other) const { return key == other.key; }
    bool operator<(const Entry& other) const { return key < other.key; }
};

template <typename Vector>
std::string Entries(const Vector& list) {
    std::string text;
    for (const Entry& entry : list) {
        text += std::to_string(entry.key) + ':' + std::to_string(entry.mark) + ' ';
    }
    return text;
}

TEST(Containers, SortedList_EqualElementsStayInTheOrderTheyCame) {
    SortedList<Entry> list;
    EXPECT_EQ(-1, list.IndexOf(Entry{1}));
    int mark = 0;
    for (const int key : {5, 1, 5, 3, 1, 5, 9}) {
        list.Insert(Entry{key, ++mark});
    }
    EXPECT_EQ(std::string("1:2 1:5 3:4 5:1 5:3 5:6 9:7 "), Entries(list));
    EXPECT_EQ(0, list.IndexOf(Entry{1}));
    EXPECT_EQ(3, list.IndexOf(Entry{5}));
    EXPECT_EQ(6, list.IndexOf(Entry{9}));
    EXPECT_EQ(-1, list.IndexOf(Entry{4}));
    EXPECT_EQ(-1, list.IndexOf(Entry{10}));
}

TEST(Containers, SortedList_NothingSortsWhatWasPutAtAnIndex) {
    SortedList<int> list;
    for (const int value : {5, 1, 9, 2}) {
        list.Append(value);
    }
    list.InsertAt(1, 7);
    EXPECT_EQ(std::string("5 7 1 9 2 "), Text(list));
    EXPECT_EQ(-1, list.IndexOf(1));
    list.Insert(3);
    list.Insert(6);
    EXPECT_EQ(std::string("5 7 1 3 6 9 2 "), Text(list));
}

// framework::CPlayer's order: true as soon as one of three comparisons says less.
struct Person {
    int name;
    int id;
    bool operator==(const Person& other) const { return id == other.id; }
    bool operator<(const Person& other) const { return name < other.name || id < other.id; }
};

TEST(Containers, SortedList_AnOrderThatContradictsItself) {
    Person people[] = {{3, 1}, {1, 3}, {2, 2}, {1, 1}, {4, 0}, {2, 5}};
    SortedPointerList<Person> list;
    for (Person& person : people) {
        list.Insert(&person);
    }
    std::string text;
    for (const Person* const person : list) {
        text += std::to_string(person->name) + ':' + std::to_string(person->id) + ' ';
    }
    EXPECT_EQ(std::string("3:1 1:1 1:3 2:2 4:0 2:5 "), text);
}

}  // namespace
}  // namespace s3re
