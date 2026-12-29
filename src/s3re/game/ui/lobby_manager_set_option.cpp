// CLobbyManager::SetOption (0x004564a0, Dirk\LobbyManager.cpp; r20-part2;
// was Lobby_sub_4564a0). thiscall (on, type) ret 8; EAX is what the last
// call left (the one caller, SetOptionMask 0x457030, ignores it).
// The option groups live in the sorted vector +0x6c8 (vtable slot 3 =
// find(group, mode, &position); count +0x6dc; data +0x6d0; index mapping
// 0x44d600).
//   on == 0: if the vector contains (0x5dfba0) the group of `type`, its
//     index (0x5dfca0) is looked up, the element released (ReleaseGroup
//     0x451eb0) and removed (removeAt 0x4588d0);
//   on != 0: unless the vector is not empty and find(group, 0) succeeds:
//     the group is inserted at the position find(group, 3) gives (0
//     when empty; insertAt 0x4591f0); its position p = find(group, 1)
//     (-1 when empty or not found); SetGroup 0x451120(element p, a
//     fresh group of `type`, "").
// Each lookup uses a fresh CGroup(type, 0, &second, &first, 0,
// CGroupEntry(), 0, 0) with empty strings: for on != 0 built by
// string(allocator) and "" through two temporaries, destroyed by erase +
// _Tidy(true); for on == 0 by string("", -1) 0x401a10 and ~string.
// Known differences (uninitialized stack data): the strings' allocator
// bytes and the CGroupEntry's frame leftovers (ours 0; see
// lobby_manager_status.cpp). Not mirrored: the unwinding (funcinfo of
// 0x638c1f; only out-of-memory can throw).

#include "game/call.h"
#include "game/ui/lobby_kit.h"
#include "game/ui/lobby_manager_layout.h"
#include "hooks.h"

#include <cstring>

// The functions called here.
namespace s3re::watcom {
struct VectorBase;
std::uint32_t __fastcall SortedVector_Contains_5dfba0(s3re::watcom::VectorBase* self, void*, const void* value);  // 0x5dfba0
std::uint32_t __fastcall SortedVector_Index_5dfca0(s3re::watcom::VectorBase* self, void*, const void* value);  // 0x5dfca0
}  // namespace s3re::watcom

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace so {
constexpr Dword kFindExisting = 0;
constexpr Dword kFindPosition = 1;
constexpr Dword kFindInsertAt = 3;
constexpr Dword kNotFound = 0xffffffffu;

S3RE_CODE_CONSTANT std::uintptr_t kContains = S3RE_CODE(0x005dfba0, SortedVector_Contains_5dfba0);  // WCValSortedVector::contains
S3RE_CODE_CONSTANT std::uintptr_t kIndexOf = S3RE_CODE(0x005dfca0, SortedVector_Index_5dfca0);   // WCValSortedVector::index
S3RE_CODE_CONSTANT std::uintptr_t kSlot = S3RE_CODE(0x0044d600, LobbyGroupVector_FixIndex);      // the element slot of an index
S3RE_CODE_CONSTANT std::uintptr_t kReleaseGroup = S3RE_CODE(0x00451eb0, CLobbyManager_ReleaseGroup);
S3RE_CODE_CONSTANT std::uintptr_t kRemoveAt = S3RE_CODE(0x004588d0, LobbyGroupVector_RemoveAt);
S3RE_CODE_CONSTANT std::uintptr_t kInsertAt = S3RE_CODE(0x004591f0, LobbyGroupVector_InsertAt);
S3RE_CODE_CONSTANT std::uintptr_t kSetGroup = S3RE_CODE(0x00451120, CLobbyManager_SetGroup);
}  // namespace so

enum class Strings { kBuilt, kFromChars };

// A CGroup(type, ...) with empty strings, alive for one lookup.
class TypeGroup {
public:
    TypeGroup(Dword type, Strings how) : how_(how) {
        if (how == Strings::kBuilt) {
            BuildEmpty(&first_, EmptyStart::kDefault);
            BuildEmpty(&second_, EmptyStart::kDefault);
        } else {
            FromEmptyText(&first_);
            FromEmptyText(&second_);
        }
        BuildGroup(group_.get(), &entry_, type, &second_, &first_);
    }
    ~TypeGroup() {
        group_->Destroy();
        Destroy(&entry_.address->host);
        if (how_ == Strings::kBuilt) {
            EraseAndTidy(&second_);
            EraseAndTidy(&first_);
        } else {
            Destroy(&second_);
            Destroy(&first_);
        }
    }
    TypeGroup(const TypeGroup&) = delete;
    TypeGroup& operator=(const TypeGroup&) = delete;

    const Group* get() const { return group_.get(); }

private:
    Strings how_;
    String first_;
    String second_;
    GroupRecord entry_;
    msvc6::ObjectBytes<Group> group_;
};

Group* Element(CLobbyManager* self, Dword index) {
    const Dword slot = self->zone_groups.FixIndex(index);
    return self->zone_groups.Elements() + slot;
}

// 0x456e40..0x45700c.
void RemoveOption(CLobbyManager* self, Dword type) {
    GroupVector& options = self->zone_groups;
    Dword contains;
    {
        TypeGroup group(type, Strings::kFromChars);
        contains = S3RE_CALL(so::kContains, watcom::SortedVector_Contains_5dfba0)(&options, nullptr, group.get());
    }
    if (contains == 0) {
        return;
    }
    Dword index;
    {
        TypeGroup group(type, Strings::kFromChars);
        index = S3RE_CALL(so::kIndexOf, watcom::SortedVector_Index_5dfca0)(&options, nullptr, group.get());
    }
    self->ReleaseGroup(Element(self, index));
    options.RemoveAt(index);
}

// 0x4564d9..0x456e3b.
void AddOption(CLobbyManager* self, Dword type) {
    GroupVector& options = self->zone_groups;
    bool found;
    {
        TypeGroup group(type, Strings::kBuilt);
        Dword position = 0;
        found = options.length != 0 &&
                options.Virtual().Find(group.get(), so::kFindExisting, &position) != 0;
    }
    if (found) {
        return;
    }
    {
        TypeGroup group(type, Strings::kBuilt);
        Dword position = 0;
        if (options.length != 0) {
            options.Virtual().Find(group.get(), so::kFindInsertAt, &position);
        }
        options.InsertAt(position, group.get());
    }
    Dword index;
    {
        TypeGroup group(type, Strings::kBuilt);
        Dword position = 0;
        index = options.length != 0 &&
                        options.Virtual().Find(group.get(), so::kFindPosition, &position) != 0
                    ? position
                    : so::kNotFound;
    }
    String name;
    BuildEmpty(&name, EmptyStart::kDefault);
    {
        TypeGroup group(type, Strings::kBuilt);
        self->SetGroup(Element(self, index), group.get(), &name);
    }
    EraseAndTidy(&name);
}

}  // namespace

std::uint32_t __fastcall CLobbyManager_SetOption(CLobbyManager* self, void* edx, Dword on, Dword type);
using SetOptionFn = decltype(&CLobbyManager_SetOption);

S3RE_HOOK(0x004564a0, CLobbyManager_SetOption, SetOptionFn, Original_CLobbyManager_SetOption,
          CLobbyManager_SetOption);

// Purpose: Turns one game option on or off in the lobby: adds or removes the
// option's group (type 30 + option) in the manager's list of option groups.
std::uint32_t __fastcall CLobbyManager_SetOption(CLobbyManager* self, void*, Dword on, Dword type) {
    if (on == 0) {
        RemoveOption(self, type);
    } else {
        AddOption(self, type);
    }
    return 0;
}

}  // namespace s3re::game::ui
