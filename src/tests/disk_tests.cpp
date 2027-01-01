// Files and folders as the game asks the system for them (src/portable/system/files.cpp), on every system with the
// answers and the error numbers of Windows' functions. In a folder of the test's own.

#include "system/files.h"
#include "system/program.h"
#include "system/threads.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace s3re {
namespace {

namespace fs = std::filesystem;

// Windows' error numbers.
constexpr std::uint32_t kFileNotFound = 2;
constexpr std::uint32_t kPathNotFound = 3;
constexpr std::uint32_t kAccessDenied = 5;
constexpr std::uint32_t kFileExists = 80;
constexpr std::uint32_t kAlreadyExists = 183;

constexpr std::uint32_t kReadOnly = 1;

class Disk : public testing::Test {
protected:
    Disk()
        : folder_(fs::temp_directory_path() /
                  (std::string("s3re-") + testing::UnitTest::GetInstance()->current_test_info()->name())) {
        fs::remove_all(folder_);
        fs::create_directory(folder_);
    }
    ~Disk() noexcept override {
        std::error_code error;
        fs::permissions(folder_ / "locked", fs::perms::owner_write, fs::perm_options::add, error);
        fs::remove_all(folder_, error);
    }

    // The game's way to name a file there.
    std::string Name(const std::string& file) const { return folder_.string() + "\\" + file; }
    void Put(const std::string& file, const std::string& contents) const {
        std::ofstream(folder_ / file, std::ios::binary) << contents;
    }
    // "-": no such file.
    std::string Contents(const std::string& file) const {
        std::ifstream stream(folder_ / file, std::ios::binary);
        return stream ? std::string(std::istreambuf_iterator<char>(stream), {}) : "-";
    }
    static std::vector<std::string> Found(const std::string& pattern) {
        std::vector<std::string> names;
        FoundFile found;
        void* const search = FindFirst(pattern.c_str(), &found);
        if (search != NoFile()) {
            names.emplace_back(found.name);
            FindEnd(search);
        }
        return names;
    }

private:
    fs::path folder_;
};

TEST_F(Disk, AFileIsMovedButNeverOverAnother) {
    Put("old", "1");
    Put("there", "2");
    EXPECT_EQ(0, MoveFileTo(Name("old").c_str(), Name("there").c_str()));
    EXPECT_EQ(kAlreadyExists, LastSystemError());
    EXPECT_EQ("2", Contents("there"));
    EXPECT_NE(0, MoveFileTo(Name("old").c_str(), Name("new").c_str()));
    EXPECT_EQ("-", Contents("old"));
    EXPECT_EQ("1", Contents("new"));
    EXPECT_EQ(0, MoveFileTo(Name("old").c_str(), Name("newer").c_str()));
    EXPECT_EQ(kFileNotFound, LastSystemError());
}

TEST_F(Disk, ACopyMayReplace) {
    Put("from", "new");
    Put("to", "older");
    EXPECT_EQ(0, CopyFileTo(Name("from").c_str(), Name("to").c_str(), 1));
    EXPECT_EQ(kFileExists, LastSystemError());
    EXPECT_NE(0, CopyFileTo(Name("from").c_str(), Name("to").c_str(), 0));
    EXPECT_EQ("new", Contents("to"));
    EXPECT_EQ("new", Contents("from"));
}

TEST_F(Disk, AReadOnlyFileIsKept) {
    Put("from", "new");
    Put("locked", "old");
    ASSERT_NE(0, SetFileFlags(Name("locked").c_str(), kReadOnly));
    EXPECT_EQ(0, RemoveFile(Name("locked").c_str()));
    EXPECT_EQ(kAccessDenied, LastSystemError());
    EXPECT_EQ(0, CopyFileTo(Name("from").c_str(), Name("locked").c_str(), 0));
    EXPECT_EQ(kAccessDenied, LastSystemError());
    EXPECT_EQ("old", Contents("locked"));
    ASSERT_NE(0, SetFileFlags(Name("locked").c_str(), kFileNormal));
    EXPECT_NE(0, RemoveFile(Name("locked").c_str()));
    EXPECT_EQ("-", Contents("locked"));
}

TEST_F(Disk, WhatIsMissingHasItsNumber) {
    EXPECT_EQ(0, RemoveFile(Name("nothing").c_str()));
    EXPECT_EQ(kFileNotFound, LastSystemError());
    EXPECT_EQ(NoFile(), OpenFileHandle(Name("no folder\\file").c_str(), kFileReadAccess, 0, nullptr, kFileOpenExisting,
                                       0, nullptr));
    EXPECT_EQ(kPathNotFound, LastSystemError());
}

TEST_F(Disk, CapitalsDontMatter) {
    // The game names its files in other capitals than they have on the disk.
    Put("Map.DAT", "here");
    void* const file = OpenFileHandle(Name("MAP.dat").c_str(), kFileReadAccess, kFileShareRead, nullptr,
                                      kFileOpenExisting, 0, nullptr);
    ASSERT_NE(NoFile(), file);
    EXPECT_EQ(4u, SizeOfFile(file, nullptr));
    char last[2] = {};
    std::uint32_t done = 0;
    EXPECT_EQ(2u, MoveInFile(file, -2, nullptr, kSeekFromEnd));
    EXPECT_NE(0, ReadFromFile(file, last, 2, &done, nullptr));
    EXPECT_EQ("re", std::string(last, done));
    EXPECT_NE(0, ReadFromFile(file, last, 2, &done, nullptr));  // at the end: nothing, and no error
    EXPECT_EQ(0u, done);
    CloseObject(file);
    EXPECT_NE(0, RemoveFile(Name("map.dat").c_str()));
}

TEST_F(Disk, ASearchGivesTheFirstByCapitals) {
    Put("b.map", "");
    Put("C.map", "");
    Put("a.txt", "");
    EXPECT_EQ((std::vector<std::string>{"b.map"}), Found(Name("*.MAP")));
    EXPECT_EQ((std::vector<std::string>{"."}), Found(Name("*.*")));
    EXPECT_EQ((std::vector<std::string>{}), Found(Name("*.sav")));
    EXPECT_EQ(kFileNotFound, LastSystemError());
}

TEST_F(Disk, TemporaryNames) {
    char name[512];
    EXPECT_EQ(0x12abu, TemporaryFileName(Name("").c_str(), "save", 0x12ab, name));
    // three letters of the prefix, the number in hexadecimal; only without a number the file is made
    EXPECT_TRUE(std::string(name).ends_with("sav12AB.tmp")) << name;
    EXPECT_EQ("-", Contents("sav12AB.tmp"));
}

}  // namespace
}  // namespace s3re
