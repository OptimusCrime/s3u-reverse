// Small network helper types of the code between Dirk\netdialogs.cpp and
// Dirk\nethelp.cpp (wip/netdialogs-r15): the lobby's player-data message
// Dirk::priv::CLMPlayerdata, the queue keys CRequestType / CAnnounceType /
// CExecuteType / CAcknowledgeType, the pending packet record of CNetThread
// (NetPendingPacket, our name) and CEventFile's constructor and destructor.
// All thiscall unless noted.
//
// Dirk::priv::CLMPlayerdata (a Lobby::CLMGeneric, vtable 0x658568; message
// id 0) carries seven dwords and a text, in this order: a flag (written as
// its low byte, zero-extended), five values, the clan pack, the text.
// CLMPlayerdata(flag, v1..v5, clanPack, const string* text) (0x0049ca80):
//   ret 0x20: CLMGeneric(0), the vtable, WriteDword of the seven values,
//   WriteString(text), DebugLog("CLAN-Pack %i %s", clanPack, text or "").
//   EAX = this.
// CLMPlayerdata(data, size) (0x0049cb70): ret 8: CLMGeneric(data, size, 0),
//   the vtable. EAX = this.
// CLMPlayerdata_IsFlagSet (0x0049cba0; was Net_sub_49cba0): ReadDword at
//   offset 0 != 0. CLMPlayerdata_Value4 / Value5 / ClanPack (0x0049cbc0,
//   0x0049cbe0, 0x0049cc00; were Net_sub_49cbc0, Net_sub_49cbe0,
//   Unknown_sub_49cc00): ReadDword at offsets 0x10 / 0x14 / 0x18.
// CLMPlayerdata_Text (0x0049cc20; was Net_sub_49cc20): (string* result)
//   ret 4: ReadString at offset 0x1c into a local, *result = it (the
//   result's allocator byte is the low byte of the result pointer, a
//   leftover of the original's frame), then the local is erased and freed.
//   EAX = result.
//
// CRequestType (vtable 0x658570; a key of the network thread's request
// list): +4 an owned packet, +8 / +0xc two of its bytes, +0x10 a value.
// CRequestType(packet, value) (0x0049d760): ret 8: +4 = packet, +8 / +0xc =
//   packet bytes 4 / 5 (zero-extended), +0x10 = value, the vtable. EAX =
//   this.
// CRequestType(a, b) (0x0049d7b0): ret 8: +4 = 0, +8 = a, +0xc = b, the
//   vtable (+0x10 untouched). EAX = this.
// ~CRequestType (0x0049d7d0): the vtable, +8 = +0xc = -1, operator delete
//   of the packet. EAX: operator delete's.
// CRequestType scalar deleting destructor (0x0049d790): (flags) ret 4.
// CRequestType::operator== (0x0049d7f0): (other*) ret 4: +8 and +0xc equal.
// CAnnounceType::operator< (0x0049d900) / operator== (0x0049d940): ECX and
//   the argument point at pointers to the records: the dword +6, then the
//   bytes +4 and +5, compared unsigned (lexicographic) / for equality.
// CExecuteType::operator== (0x0049d990) / operator< (0x0049d9c0): +4 and +8,
//   equality / signed lexicographic.
// CAcknowledgeType::operator== (0x0049d9f0): pointers to records as for
//   CAnnounceType: bytes +4 and +5 equal.
//
// NetPendingPacket (a packet CNetThread sent and keeps until every player
// acknowledged it; 0x30 bytes, built by CNetThread::PlayEventsFromFile and
// CNetThread::OnNetRequest 0x46c8d0, freed by ~CNetThread):
// NetPendingPacket_Construct (0x0049d820; was Net_sub_49d820): (data, time,
//   const byte* present) ret 0xc: +0 = data, +0x2c = time, +4[i] = 1 for
//   the 20 players not present (present[i] == 0), else 0; the 20 resend
//   counters +0x18 = 0. EAX = this.
// NetPendingPacket_FreeData (0x0049d870; was Net_sub_49d870): operator
//   delete of +0, +0 = 0. EAX: operator delete's.
// NetPendingPacket_Acknowledge (0x0049d890; was Net_sub_49d890): (player)
//   ret 4: +4[player] = 1; AL = 1 when all 20 flags are set (the loop stops
//   at the first clear one). The rest of EAX is the caller's.
// NetPendingPacket_IsAcknowledged (0x0049d8c0; was Net_sub_49d8c0): (player)
//   ret 4: AL = +4[player]; the rest of EAX is from the argument.
// NetPendingPacket_CountResend (0x0049d8d0; was Net_sub_49d8d0): (player)
//   ret 4: ++(byte) +0x18[player]. EAX = player.
// NetPendingPacket_Resends (0x0049d8e0; was Net_sub_49d8e0): (player) ret 4:
//   AL = +0x18[player]; the rest of EAX is from the argument.
// GetMemberDword2C (0x0049d8f0): the folded getter of +0x2c (here the sent
//   time; 20 callers, most on g_config).
//
// CEventFile (the `-record` / `-play` event file; its other members are in
// net_player_setup.cpp): CEventFile() (0x0049da20): Win32::CObject at +0,
//   the MSVCIRT fstream (+4, its virtual base constructed: argument 1), +0x74
//   = 0, the vtable 0x658578, +0x6c = the header magic 0x47832443, +0x70 =
//   0. EAX = this. ~CEventFile (0x0049dab0): the vtable, the fstream's
//   destructors (0x61d28c and ios::~ios, both on +0x18, its ios part),
//   ~CObject. EAX: ~CObject's.
//
// Known difference: a failed protocol check inside a CLMPlayerdata
// constructor throws; the original's frame destroys the half-built message
// while unwinding, ours leaks it (as protocol_messages.cpp).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/host_crt_iostream.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Lobby_CLMGeneric_ReadDword(void* self, void*,
                                                    std::int32_t* offset);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_Construct(void* self, void*,
                                                    std::uint32_t id);  // game/net/lobby_memory_block.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_WriteDword(void* self, void*,
                                                     std::uint32_t value);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_WriteString(
    void* self, void*, const ::s3re::msvc6::String* s);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_ConstructFromData(
    void* self, void*, const void* data, std::uint32_t size,
    std::int32_t maxSize);  // game/net/protocol_messages.cpp
::s3re::msvc6::String* __fastcall Lobby_CLMGeneric_ReadString(
    void* self, void*, ::s3re::msvc6::String* result, std::int32_t* offset);  // game/net/protocol_messages.cpp
void* __fastcall Win32_CObject_Construct(void* self, void*);                  // game/framework/win32_classes.cpp
void __fastcall Win32_CObject_Destroy(void* self, void*);                     // game/framework/win32_classes.cpp
}  // namespace s3re::game
namespace s3re::msvc6::old_ios {
void* __fastcall Host_Fstream_Ctor(void* self, void*, std::int32_t mostDerived);  // msvc6/host_crt_iostream.cpp
void __fastcall Host_Fstream_Dtor(void* self, void*);                             // msvc6/host_crt_iostream.cpp
void __fastcall Host_Ios_Dtor(::s3re::msvc6::old_ios::Ios* self, void*);          // msvc6/host_crt_iostream.cpp
}  // namespace s3re::msvc6::old_ios

namespace s3re::game {

namespace {

using msvc6::String;

constexpr std::uintptr_t kGenericConstructId = 0x00601e80;    // Lobby::CLMGeneric::CLMGeneric(id) (ours)
constexpr std::uintptr_t kGenericConstructData = 0x00601ef0;  // Lobby::CLMGeneric::CLMGeneric(data, size, max) (ours)
constexpr std::uintptr_t kWriteDword = 0x006038e0;            // Lobby::CLMGeneric::WriteDword (ours)
constexpr std::uintptr_t kWriteString = 0x00602830;           // Lobby::CLMGeneric::WriteString (ours)
constexpr std::uintptr_t kReadDword = 0x00602e20;             // Lobby::CLMGeneric::ReadDword (ours)
constexpr std::uintptr_t kReadString = 0x00602af0;            // Lobby::CLMGeneric::ReadString (ours)
constexpr std::uintptr_t kStringAssignSubstr = 0x00401d60;    // std::string::assign(x, pos, n) (ours)
constexpr std::uintptr_t kObjectConstruct = 0x00610320;       // Win32::CObject::CObject (ours)
constexpr std::uintptr_t kObjectDestroy = 0x00610330;         // Win32::CObject::~CObject (ours)
constexpr std::uintptr_t kFstreamConstruct = 0x0061d1cb;      // MSVCIRT fstream::fstream() (platform)
constexpr std::uintptr_t kFstreamDestroy = 0x0061d28c;        // MSVCIRT fstream::~fstream (platform)
constexpr std::uintptr_t kIosDestroy = 0x0061cb9e;            // MSVCIRT ios::~ios (platform)

constexpr std::uint32_t kPlayerdataMessageId = 0;
constexpr std::int32_t kOffsetFlag = 0;
constexpr std::int32_t kOffsetValue4 = 0x10;
constexpr std::int32_t kOffsetValue5 = 0x14;
constexpr std::int32_t kOffsetClanPack = 0x18;
constexpr std::int32_t kOffsetText = 0x1c;

constexpr int kPlayers = 20;                    // NetPendingPacket's flag and counter arrays
constexpr std::uint32_t kEventFileMagic = 0x47832443u;
constexpr std::uint32_t kConstructVirtualBase = 1;  // fstream()'s "most derived" flag
constexpr std::uint32_t kFstreamPart = 4;           // CEventFile's fstream
constexpr std::uint32_t kIosPart = 0x18;            // its ios virtual base

#pragma pack(push, 1)
struct CRequestType {
    std::uint32_t vtable;   // +0x00
    std::uint32_t packet;   // +0x04 owned (operator delete in the destructor)
    std::uint32_t byte4;    // +0x08 the packet's byte 4
    std::uint32_t byte5;    // +0x0c the packet's byte 5
    std::uint32_t value;    // +0x10
};
static_assert(sizeof(CRequestType) == 0x14);

// CAnnounceType / CAcknowledgeType records (reached through a pointer).
struct AnnounceRecord {
    std::uint8_t unk00[4];
    std::uint8_t byte4;     // +0x04
    std::uint8_t byte5;     // +0x05
    std::uint32_t dword6;   // +0x06 (unaligned)
};
static_assert(offsetof(AnnounceRecord, dword6) == 6);

struct CExecuteType {
    std::uint32_t vtable;   // +0x00
    std::int32_t first;     // +0x04
    std::int32_t second;    // +0x08
};

struct NetPendingPacket {
    std::uint32_t data;                     // +0x00 the packet (owned)
    std::uint8_t acknowledged[kPlayers];    // +0x04 1: acknowledged or not in the game
    std::uint8_t resends[kPlayers];         // +0x18
    std::uint32_t sent_time;                // +0x2c
};
static_assert(offsetof(NetPendingPacket, resends) == 0x18);
static_assert(sizeof(NetPendingPacket) == 0x30);

struct CEventFile {
    std::uint32_t vtable;            // +0x00 (Win32::CObject's, then 0x658578)
    std::uint8_t stream[0x6c - 4];   // +0x04 the MSVCIRT fstream (its ios part at +0x18)
    std::uint32_t magic;             // +0x6c
    std::uint32_t header_value;      // +0x70
    std::uint32_t unk74;             // +0x74
};
static_assert(offsetof(CEventFile, magic) == 0x6c);
static_assert(offsetof(CEventFile, unk74) == 0x74);
#pragma pack(pop)

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);
using Member8 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c, std::uint32_t d, std::uint32_t e, std::uint32_t f,
                                           std::uint32_t g, std::uint32_t h);

template <typename T>
T* As(std::uintptr_t self) {
    return reinterpret_cast<T*>(self);
}


std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

std::uint32_t ReadDwordAt(std::uintptr_t message, std::int32_t offset) {
    return S3RE_CALL(kReadDword, Lobby_CLMGeneric_ReadDword)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(message)), nullptr,
        reinterpret_cast<std::int32_t*>(&offset));
}

}  // namespace

// ---------------------------------------------------------------------------
// Dirk::priv::CLMPlayerdata
// ---------------------------------------------------------------------------

// Purpose: Builds the lobby message with a player's data (seven values and a
// text; logged as the clan pack).
std::uint32_t __fastcall CLMPlayerdata_Construct(std::uintptr_t self, void*, std::uint32_t flag, std::uint32_t v1,
                                                 std::uint32_t v2, std::uint32_t v3, std::uint32_t v4,
                                                 std::uint32_t v5, std::uint32_t clanPack, std::uint32_t text) {
    S3RE_CALL(kGenericConstructId, Lobby_CLMGeneric_Construct)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr, kPlayerdataMessageId);
    *As<std::uint32_t>(self) = vtables::kCLMPlayerdata;
    for (const std::uint32_t value : {flag & 0xff, v1, v2, v3, v4, v5, clanPack}) {
        S3RE_CALL(kWriteDword, Lobby_CLMGeneric_WriteDword)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr, value);
    }
    S3RE_CALL(kWriteString, Lobby_CLMGeneric_WriteString)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr,
        reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(text)));
    const char* chars = As<String>(text)->ptr;
    GameDebugLog(texts::kClanPackLog, clanPack, chars != nullptr ? chars : g_stringNullBuffer.get());
    return static_cast<std::uint32_t>(self);
}

// Purpose: Builds a player-data message from received bytes.
std::uint32_t __fastcall CLMPlayerdata_ConstructFromData(std::uintptr_t self, void*, std::uint32_t data,
                                                         std::uint32_t size) {
    S3RE_CALL(kGenericConstructData, Lobby_CLMGeneric_ConstructFromData)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr,
        reinterpret_cast<const void*>(static_cast<std::uintptr_t>(data)), size, 0);
    *As<std::uint32_t>(self) = vtables::kCLMPlayerdata;
    return static_cast<std::uint32_t>(self);
}

// Purpose: Reads the player-data message's flag (its first value).
std::uint32_t __fastcall CLMPlayerdata_IsFlagSet(std::uintptr_t self, void*) {
    return ReadDwordAt(self, kOffsetFlag) != 0 ? 1 : 0;
}

// Purpose: Read the player-data message's fifth and sixth values.
std::uint32_t __fastcall CLMPlayerdata_Value4(std::uintptr_t self, void*) {
    return ReadDwordAt(self, kOffsetValue4);
}
std::uint32_t __fastcall CLMPlayerdata_Value5(std::uintptr_t self, void*) {
    return ReadDwordAt(self, kOffsetValue5);
}

// Purpose: Reads the player-data message's clan pack value.
std::uint32_t __fastcall CLMPlayerdata_ClanPack(std::uintptr_t self, void*) {
    return ReadDwordAt(self, kOffsetClanPack);
}

// Purpose: Reads the player-data message's text.
std::uint32_t __fastcall CLMPlayerdata_Text(std::uintptr_t self, void*, std::uint32_t resultAddress) {
    String* const result = As<String>(resultAddress);
    String text;  // its allocator byte is never read
    std::int32_t offset = kOffsetText;
    S3RE_CALL(kReadString, Lobby_CLMGeneric_ReadString)(reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)),
                                                        nullptr, reinterpret_cast<msvc6::String*>(&text),
                                                        reinterpret_cast<std::int32_t*>(&offset));
    result->allocator = static_cast<std::uint8_t>(resultAddress);  // a leftover of the original's frame
    result->ptr = nullptr;
    result->len = 0;
    result->res = 0;
    S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr)(
        reinterpret_cast<msvc6::String*>(static_cast<std::uintptr_t>(resultAddress)), nullptr,
        reinterpret_cast<const msvc6::String*>(&text), 0, 0xffffffffu);
    // The local's destructor, inlined: erase(0, npos), then drop its buffer.
    msvc6::detail::Erase(&text, 0, msvc6::detail::Npos());
    if (text.ptr != nullptr) {
        msvc6::detail::Release(text.ptr);
    }
    return resultAddress;
}

// ---------------------------------------------------------------------------
// The queue keys
// ---------------------------------------------------------------------------

// Purpose: Key of a received request packet (its bytes 4 and 5) with a value.
std::uint32_t __fastcall CRequestType_Construct(std::uintptr_t self, void*, std::uint32_t packet,
                                                std::uint32_t value) {
    CRequestType* const key = As<CRequestType>(self);
    key->packet = packet;
    key->byte4 = As<std::uint8_t>(packet)[4];
    key->byte5 = As<std::uint8_t>(packet)[5];
    key->value = value;
    key->vtable = vtables::kCRequestType;
    return static_cast<std::uint32_t>(self);
}

// Purpose: Key without a packet, for looking a request up.
std::uint32_t __fastcall CRequestType_ConstructKey(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t b) {
    CRequestType* const key = As<CRequestType>(self);
    key->packet = 0;
    key->byte4 = a;
    key->byte5 = b;
    key->vtable = vtables::kCRequestType;
    return static_cast<std::uint32_t>(self);
}

// Purpose: Destructor: frees the packet.
std::uint32_t __fastcall CRequestType_Destroy(std::uintptr_t self, void*) {
    CRequestType* const key = As<CRequestType>(self);
    key->vtable = vtables::kCRequestType;
    key->byte4 = 0xffffffffu;
    key->byte5 = 0xffffffffu;
    return msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(key->packet)));
}

std::uint32_t __fastcall CRequestType_ScalarDeletingDestructor(std::uintptr_t self, void*, std::uint32_t flags) {
    S3RE_CALL(0x0049d7d0, CRequestType_Destroy)(self, nullptr);  // ~CRequestType
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(self));
    }
    return static_cast<std::uint32_t>(self);
}

// Purpose: Request keys are equal when both packet bytes are.
std::uint32_t __fastcall CRequestType_Equal(std::uintptr_t self, void*, std::uint32_t other) {
    const CRequestType* const a = As<CRequestType>(self);
    const CRequestType* const b = As<CRequestType>(other);
    return a->byte4 == b->byte4 && a->byte5 == b->byte5 ? 1 : 0;
}

namespace {
const AnnounceRecord& Record(std::uintptr_t pointerToRecord) {
    return *As<AnnounceRecord>(*As<std::uint32_t>(pointerToRecord));
}
}  // namespace

// Purpose: Ordering of the announcement list (by the dword, then the two
// bytes; unsigned).
std::uint32_t __fastcall CAnnounceType_Less(std::uintptr_t self, void*, std::uint32_t other) {
    const AnnounceRecord& a = Record(self);
    const AnnounceRecord& b = Record(other);
    if (a.dword6 != b.dword6) {
        return a.dword6 < b.dword6 ? 1 : 0;
    }
    if (a.byte4 != b.byte4) {
        return a.byte4 < b.byte4 ? 1 : 0;
    }
    return a.byte5 < b.byte5 ? 1 : 0;
}

// Purpose: Equality of the announcement list's entries.
std::uint32_t __fastcall CAnnounceType_Equal(std::uintptr_t self, void*, std::uint32_t other) {
    const AnnounceRecord& a = Record(self);
    const AnnounceRecord& b = Record(other);
    return a.dword6 == b.dword6 && a.byte4 == b.byte4 && a.byte5 == b.byte5 ? 1 : 0;
}

// Purpose: Equality and ordering (signed) of the execution list's keys.
std::uint32_t __fastcall CExecuteType_Equal(std::uintptr_t self, void*, std::uint32_t other) {
    const CExecuteType* const a = As<CExecuteType>(self);
    const CExecuteType* const b = As<CExecuteType>(other);
    return a->first == b->first && a->second == b->second ? 1 : 0;
}
std::uint32_t __fastcall CExecuteType_Less(std::uintptr_t self, void*, std::uint32_t other) {
    const CExecuteType* const a = As<CExecuteType>(self);
    const CExecuteType* const b = As<CExecuteType>(other);
    if (a->first != b->first) {
        return a->first < b->first ? 1 : 0;
    }
    return a->second < b->second ? 1 : 0;
}

// Purpose: Equality of the acknowledgement list's entries (two bytes).
std::uint32_t __fastcall CAcknowledgeType_Equal(std::uintptr_t self, void*, std::uint32_t other) {
    const AnnounceRecord& a = Record(self);
    const AnnounceRecord& b = Record(other);
    return a.byte4 == b.byte4 && a.byte5 == b.byte5 ? 1 : 0;
}

// ---------------------------------------------------------------------------
// NetPendingPacket
// ---------------------------------------------------------------------------

// Purpose: Starts tracking a sent packet: players not in the game count as
// having acknowledged it.
std::uint32_t __fastcall NetPendingPacket_Construct(std::uintptr_t self, void*, std::uint32_t data,
                                                    std::uint32_t time, std::uint32_t present) {
    NetPendingPacket* const packet = As<NetPendingPacket>(self);
    packet->data = data;
    packet->sent_time = time;
    for (int i = 0; i < kPlayers; ++i) {
        packet->acknowledged[i] = As<std::uint8_t>(present)[i] != 0 ? 0 : 1;
    }
    std::memset(packet->resends, 0, sizeof(packet->resends));
    return static_cast<std::uint32_t>(self);
}

// Purpose: Frees the tracked packet's data.
std::uint32_t __fastcall NetPendingPacket_FreeData(std::uintptr_t self, void*) {
    NetPendingPacket* const packet = As<NetPendingPacket>(self);
    const std::uint32_t result =
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(packet->data)));
    packet->data = 0;
    return result;
}

// Purpose: Notes a player's acknowledgement; true when every player has.
std::uint32_t __fastcall NetPendingPacket_Acknowledge(std::uintptr_t self, void*, std::uint32_t player) {
    NetPendingPacket* const packet = As<NetPendingPacket>(self);
    packet->acknowledged[player] = 1;  // the index is not checked
    for (int i = 0; i < kPlayers; ++i) {
        if (packet->acknowledged[i] == 0) {
            return 0;
        }
    }
    return 1;
}

// Purpose: Whether a player acknowledged the packet (AL).
std::uint32_t __fastcall NetPendingPacket_IsAcknowledged(std::uintptr_t self, void*, std::uint32_t player) {
    return (player & 0xffffff00u) | As<NetPendingPacket>(self)->acknowledged[player];
}

// Purpose: Counts one more resend of the packet to a player.
std::uint32_t __fastcall NetPendingPacket_CountResend(std::uintptr_t self, void*, std::uint32_t player) {
    ++As<NetPendingPacket>(self)->resends[player];
    return player;
}

// Purpose: How often the packet was resent to a player (AL).
std::uint32_t __fastcall NetPendingPacket_Resends(std::uintptr_t self, void*, std::uint32_t player) {
    return (player & 0xffffff00u) | As<NetPendingPacket>(self)->resends[player];
}

// Purpose: The folded getter of the dword at +0x2c (the configuration's
// detach flag, a pending packet's sent time, ...).
std::uint32_t __fastcall GetMemberDword2C(std::uintptr_t self, void*) {
    return As<NetPendingPacket>(self)->sent_time;
}

// ---------------------------------------------------------------------------
// CEventFile
// ---------------------------------------------------------------------------

// Purpose: Constructor of the `-record` / `-play` event file.
std::uint32_t __fastcall CEventFile_Construct(std::uintptr_t self, void*) {
    S3RE_CALL(kObjectConstruct, Win32_CObject_Construct)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr);
    S3RE_CALL(kFstreamConstruct, msvc6::old_ios::Host_Fstream_Ctor)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self + kFstreamPart)), nullptr, kConstructVirtualBase);
    CEventFile* const file = As<CEventFile>(self);
    file->unk74 = 0;
    file->vtable = vtables::kCEventFile;
    file->magic = kEventFileMagic;
    file->header_value = 0;
    return static_cast<std::uint32_t>(self);
}

// Purpose: Destructor of the event file (closes the stream).
std::uint32_t __fastcall CEventFile_Destroy(std::uintptr_t self, void*) {
    As<CEventFile>(self)->vtable = vtables::kCEventFile;
    S3RE_CALL(kFstreamDestroy, msvc6::old_ios::Host_Fstream_Dtor)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self + kIosPart)), nullptr);
    S3RE_CALL(kIosDestroy, msvc6::old_ios::Host_Ios_Dtor)(
        reinterpret_cast<msvc6::old_ios::Ios*>(static_cast<std::uintptr_t>(self + kIosPart)), nullptr);
    return S3RE_CALL_AS(kObjectDestroy, Win32_CObject_Destroy, Member0)(self, nullptr);
}

S3RE_HOOK(0x0049ca80, CLMPlayerdata_Construct, Member8, Original_CLMPlayerdata_Construct, CLMPlayerdata_Construct);
S3RE_HOOK(0x0049cb70, CLMPlayerdata_ConstructFromData, Member2, Original_CLMPlayerdata_ConstructFromData,
          CLMPlayerdata_ConstructFromData);
S3RE_HOOK(0x0049cba0, CLMPlayerdata_IsFlagSet, Member0, Original_CLMPlayerdata_IsFlagSet, CLMPlayerdata_IsFlagSet);
S3RE_HOOK(0x0049cbc0, CLMPlayerdata_Value4, Member0, Original_CLMPlayerdata_Value4, CLMPlayerdata_Value4);
S3RE_HOOK(0x0049cbe0, CLMPlayerdata_Value5, Member0, Original_CLMPlayerdata_Value5, CLMPlayerdata_Value5);
S3RE_HOOK(0x0049cc00, CLMPlayerdata_ClanPack, Member0, Original_CLMPlayerdata_ClanPack, CLMPlayerdata_ClanPack);
S3RE_HOOK(0x0049cc20, CLMPlayerdata_Text, Member1, Original_CLMPlayerdata_Text, CLMPlayerdata_Text);
S3RE_HOOK(0x0049d760, CRequestType_Construct, Member2, Original_CRequestType_Construct, CRequestType_Construct);
S3RE_HOOK(0x0049d7b0, CRequestType_ConstructKey, Member2, Original_CRequestType_ConstructKey,
          CRequestType_ConstructKey);
S3RE_HOOK(0x0049d7d0, CRequestType_Destroy, Member0, Original_CRequestType_Destroy, CRequestType_Destroy);
S3RE_HOOK(0x0049d790, CRequestType_ScalarDeletingDestructor, Member1, Original_CRequestType_ScalarDeletingDestructor,
          CRequestType_ScalarDeletingDestructor);
S3RE_HOOK(0x0049d7f0, CRequestType_Equal, Member1, Original_CRequestType_Equal, CRequestType_Equal);
S3RE_HOOK(0x0049d900, CAnnounceType_Less, Member1, Original_CAnnounceType_Less, CAnnounceType_Less);
S3RE_HOOK(0x0049d940, CAnnounceType_Equal, Member1, Original_CAnnounceType_Equal, CAnnounceType_Equal);
S3RE_HOOK(0x0049d990, CExecuteType_Equal, Member1, Original_CExecuteType_Equal, CExecuteType_Equal);
S3RE_HOOK(0x0049d9c0, CExecuteType_Less, Member1, Original_CExecuteType_Less, CExecuteType_Less);
S3RE_HOOK(0x0049d9f0, CAcknowledgeType_Equal, Member1, Original_CAcknowledgeType_Equal, CAcknowledgeType_Equal);
S3RE_HOOK(0x0049d820, NetPendingPacket_Construct, Member3, Original_NetPendingPacket_Construct,
          NetPendingPacket_Construct);
S3RE_HOOK(0x0049d870, NetPendingPacket_FreeData, Member0, Original_NetPendingPacket_FreeData,
          NetPendingPacket_FreeData);
S3RE_HOOK(0x0049d890, NetPendingPacket_Acknowledge, Member1, Original_NetPendingPacket_Acknowledge,
          NetPendingPacket_Acknowledge);
S3RE_HOOK(0x0049d8c0, NetPendingPacket_IsAcknowledged, Member1, Original_NetPendingPacket_IsAcknowledged,
          NetPendingPacket_IsAcknowledged);
S3RE_HOOK(0x0049d8d0, NetPendingPacket_CountResend, Member1, Original_NetPendingPacket_CountResend,
          NetPendingPacket_CountResend);
S3RE_HOOK(0x0049d8e0, NetPendingPacket_Resends, Member1, Original_NetPendingPacket_Resends,
          NetPendingPacket_Resends);
S3RE_HOOK(0x0049d8f0, GetMemberDword2C, Member0, Original_GetMemberDword2C, GetMemberDword2C);
S3RE_HOOK(0x0049da20, CEventFile_Construct, Member0, Original_CEventFile_Construct, CEventFile_Construct);
S3RE_HOOK(0x0049dab0, CEventFile_Destroy, Member0, Original_CEventFile_Destroy, CEventFile_Destroy);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the object at kThis in a random buffer,
// callees recording stubs. Compared: EAX, the calls, the whole buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::uintptr_t kDebugLog = 0x00428720;
constexpr std::size_t kOther = 0x2800;     // a second object / argument area
constexpr std::size_t kRecordA = 0x3000;   // records reached through pointers
constexpr std::size_t kRecordB = 0x3100;

void NoSetup(test::Rng&, std::uint8_t*) {}

template <typename Fn, typename Call>
void Pair(test::Context& ctx, const char* name, int cases, void (*setup)(test::Rng&, std::uint8_t*), Fn original,
          Fn ours, Call call, std::uint32_t mask = 0xffffffffu, kit::Effect effect = nullptr) {
    kit::Compare(
        ctx, name, cases, setup, [&](std::uintptr_t base, test::Rng& r) { return call(original, base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return call(ours, base, r); }, mask, effect);
}

std::uint32_t Ptr(std::uintptr_t base, std::size_t offset) {
    return static_cast<std::uint32_t>(base + offset);
}

// Two records that often share fields, reached through pointers at kThis /
// kOther (CAnnounceType, CAcknowledgeType), and two CExecuteType /
// CRequestType keys at kThis / kOther with equal fields half of the time.
void KeySetup(test::Rng& r, std::uint8_t* b) {
    kit::Link(b, kThis, kRecordA);
    kit::Link(b, kOther, kRecordB);
    for (const std::size_t at : {std::size_t{4}, std::size_t{5}, std::size_t{6}, std::size_t{7}, std::size_t{8},
                                 std::size_t{9}}) {
        if (r.Chance(2, 3)) {
            b[kRecordB + at] = b[kRecordA + at];
        }
    }
    for (const std::size_t at : {std::size_t{4}, std::size_t{8}, std::size_t{0xc}}) {
        if (r.Chance(2, 3)) {
            std::memcpy(b + kOther + at, b + kThis + at, 4);
        }
    }
}

// The pending packet: flags mostly set, players 0..19.
void PendingSetup(test::Rng& r, std::uint8_t* b) {
    for (int i = 0; i < kPlayers; ++i) {
        b[kThis + 4 + i] = r.Chance(4, 5) ? 1 : static_cast<std::uint8_t>(r.Below(3));  // raw-ok: test setup
        b[kOther + i] = r.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(r.Next32());
    }
}

// The string the ReadString stub returns: a real game-heap string (its
// contents fixed by the call), so the rest of CLMPlayerdata_Text runs the
// game's string code on it.
std::uint32_t ReadStringEffect(const kit::Call& call, const std::uint32_t* raw) {
    if (call.callee != kReadString) {
        return call.callee ^ call.args[0];
    }
    String* const s = reinterpret_cast<String*>(static_cast<std::uintptr_t>(raw[0]));
    // The text depends on the read offset and on a random byte of the buffer.
    const std::uint32_t key = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(raw[1])) * 41 +
                              *reinterpret_cast<const std::uint8_t*>(kit::Current().base + kRecordB);
    const std::uint32_t length = key % 7 == 0 ? 0 : 1 + (key >> 3) % 20;
    auto* block = static_cast<char*>(msvc6::GameOperatorNew(length + 2));
    block[0] = 0;  // the reference count
    for (std::uint32_t i = 0; i < length; ++i) {
        block[1 + i] = static_cast<char>('a' + (key + i) % 26);
    }
    block[1 + length] = 0;
    s->ptr = block + 1;
    s->len = length;
    s->res = length;
    return raw[0];
}

// After CLMPlayerdata_Text: the result's text goes into the buffer (its
// pointer differs between the runs) and the block is freed.
std::uint32_t SettleResult(std::uintptr_t base, std::uint32_t eax) {
    String* const s = reinterpret_cast<String*>(base + kOther);
    char* text = reinterpret_cast<char*>(base + kRecordA);
    std::memset(text, 0, 64);
    if (s->ptr != nullptr) {
        std::memcpy(text, s->ptr, s->len < 63 ? s->len : 63);
        text[63] = s->ptr[-1];
        msvc6::GameOperatorDelete(s->ptr - 1);
        s->ptr = reinterpret_cast<char*>(1);
    }
    return eax;
}

struct Functions {
    Member8 playerdata = &CLMPlayerdata_Construct;
    Member1 text = &CLMPlayerdata_Text;
    Member2 request = &CRequestType_Construct;
    Member1 announceLess = &CAnnounceType_Less;
    Member1 executeLess = &CExecuteType_Less;
    Member3 pending = &NetPendingPacket_Construct;
    Member1 acknowledge = &NetPendingPacket_Acknowledge;
};

void CompareAll(test::Context& ctx, const Functions& f, int cases) {
    const auto m0 = [](Member0 fn, std::uintptr_t base, test::Rng&) { return fn(base + kThis, nullptr); };
    const auto withOther = [](Member1 fn, std::uintptr_t base, test::Rng&) {
        return fn(base + kThis, nullptr, Ptr(base, kOther));
    };
    const auto player = [](Member1 fn, std::uintptr_t base, test::Rng& r) {
        return fn(base + kThis, nullptr, r.Below(kPlayers));  // the index is not checked
    };
    {
        kit::Stubs stubs;
        stubs.This<kGenericConstructId, 1>()
            .This<kGenericConstructData, 3>()
            .This<kWriteDword, 1>()
            .This<kWriteString, 1>()
            .ThisOut<kReadDword, 1>()
            .Cdecl<kDebugLog, 3>();
        Pair(ctx, "CLMPlayerdata()", cases,
             [](test::Rng& r, std::uint8_t* b) {
                 if (r.Chance(1, 3)) {
                     kit::Put(b, kOther + 4, 0);  // a string without text
                 } else {
                     kit::Link(b, kOther + 4, kRecordA);
                 }
             },
             Original_CLMPlayerdata_Construct, f.playerdata, [](Member8 fn, std::uintptr_t base, test::Rng& r) {
                 const std::uint32_t a = r.Next32(), v1 = r.Next32(), v2 = r.Next32(), v3 = r.Next32();
                 const std::uint32_t v4 = r.Next32(), v5 = r.Next32(), clan = r.Next32();
                 return fn(base + kThis, nullptr, a, v1, v2, v3, v4, v5, clan, Ptr(base, kOther));
             });
        Pair(ctx, "CLMPlayerdata(data)", cases, NoSetup, Original_CLMPlayerdata_ConstructFromData,
             Member2{&CLMPlayerdata_ConstructFromData}, [](Member2 fn, std::uintptr_t base, test::Rng& r) {
                 return fn(base + kThis, nullptr, Ptr(base, kOther), r.Next32());
             });
        // The value depends on the read offset (the local the reader passes).
        const kit::Effect someZero = [](const kit::Call& call, const std::uint32_t* raw) -> std::uint32_t {
            if (call.callee != kReadDword) {
                return call.callee ^ call.args[0];
            }
            const std::uint32_t offset = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(raw[0]));
            return (offset & 4) == 0 ? 0 : 0x1234567u * (offset + 1);
        };
        Pair(ctx, "CLMPlayerdata_IsFlagSet", cases, NoSetup, Original_CLMPlayerdata_IsFlagSet,
             Member0{&CLMPlayerdata_IsFlagSet}, m0, 0xffffffffu, someZero);
        Pair(ctx, "CLMPlayerdata_Value4", cases, NoSetup, Original_CLMPlayerdata_Value4,
             Member0{&CLMPlayerdata_Value4}, m0, 0xffffffffu, someZero);
        Pair(ctx, "CLMPlayerdata_Value5", cases, NoSetup, Original_CLMPlayerdata_Value5,
             Member0{&CLMPlayerdata_Value5}, m0, 0xffffffffu, someZero);
        Pair(ctx, "CLMPlayerdata_ClanPack", cases, NoSetup, Original_CLMPlayerdata_ClanPack,
             Member0{&CLMPlayerdata_ClanPack}, m0, 0xffffffffu, someZero);
    }
    {
        kit::Stubs stubs;
        stubs.ThisOut<kReadString, 2>();
        Pair(ctx, "CLMPlayerdata_Text", cases, NoSetup, Original_CLMPlayerdata_Text, f.text,
             [](Member1 fn, std::uintptr_t base, test::Rng&) {
                 return SettleResult(base, fn(base + kThis, nullptr, Ptr(base, kOther)));
             },
             0xffffffffu, &ReadStringEffect);
    }
    {
        kit::Stubs stubs;
        stubs.Cdecl<msvc6::kOperatorDelete, 1>().This<0x0049d7d0, 0>();
        Pair(ctx, "CRequestType(packet)", cases, NoSetup, Original_CRequestType_Construct, f.request,
             [](Member2 fn, std::uintptr_t base, test::Rng& r) {
                 return fn(base + kThis, nullptr, Ptr(base, kOther), r.Next32());
             });
        Pair(ctx, "CRequestType(a, b)", cases, NoSetup, Original_CRequestType_ConstructKey,
             Member2{&CRequestType_ConstructKey}, [](Member2 fn, std::uintptr_t base, test::Rng& r) {
                 return fn(base + kThis, nullptr, r.Next32(), r.Next32());
             });
        Pair(ctx, "CRequestType deleting", cases, NoSetup, Original_CRequestType_ScalarDeletingDestructor,
             Member1{&CRequestType_ScalarDeletingDestructor}, [](Member1 fn, std::uintptr_t base, test::Rng& r) {
                 return fn(base + kThis, nullptr, r.Below(4));
             });
    }
    {
        kit::Stubs stubs;
        stubs.Cdecl<msvc6::kOperatorDelete, 1>();
        Pair(ctx, "~CRequestType", cases, NoSetup, Original_CRequestType_Destroy, Member0{&CRequestType_Destroy}, m0);
        Pair(ctx, "NetPendingPacket_FreeData", cases, NoSetup, Original_NetPendingPacket_FreeData,
             Member0{&NetPendingPacket_FreeData}, m0);
    }
    Pair(ctx, "CRequestType==", cases, KeySetup, Original_CRequestType_Equal, Member1{&CRequestType_Equal},
         withOther);
    Pair(ctx, "CAnnounceType<", cases, KeySetup, Original_CAnnounceType_Less, f.announceLess, withOther);
    Pair(ctx, "CAnnounceType==", cases, KeySetup, Original_CAnnounceType_Equal, Member1{&CAnnounceType_Equal},
         withOther);
    Pair(ctx, "CExecuteType==", cases, KeySetup, Original_CExecuteType_Equal, Member1{&CExecuteType_Equal},
         withOther);
    Pair(ctx, "CExecuteType<", cases, KeySetup, Original_CExecuteType_Less, f.executeLess, withOther);
    Pair(ctx, "CAcknowledgeType==", cases, KeySetup, Original_CAcknowledgeType_Equal,
         Member1{&CAcknowledgeType_Equal}, withOther);
    Pair(ctx, "NetPendingPacket()", cases, PendingSetup, Original_NetPendingPacket_Construct, f.pending,
         [](Member3 fn, std::uintptr_t base, test::Rng& r) {
             return fn(base + kThis, nullptr, r.Next32(), r.Next32(), Ptr(base, kOther));
         });
    Pair(ctx, "NetPendingPacket_Acknowledge", cases, PendingSetup, Original_NetPendingPacket_Acknowledge,
         f.acknowledge, player, 0xff);
    Pair(ctx, "NetPendingPacket_IsAcknowledged", cases, PendingSetup, Original_NetPendingPacket_IsAcknowledged,
         Member1{&NetPendingPacket_IsAcknowledged}, player);
    Pair(ctx, "NetPendingPacket_CountResend", cases, PendingSetup, Original_NetPendingPacket_CountResend,
         Member1{&NetPendingPacket_CountResend}, player);
    Pair(ctx, "NetPendingPacket_Resends", cases, PendingSetup, Original_NetPendingPacket_Resends,
         Member1{&NetPendingPacket_Resends}, player);
    Pair(ctx, "GetMemberDword2C", cases, NoSetup, Original_GetMemberDword2C, Member0{&GetMemberDword2C}, m0);
    {
        kit::Stubs stubs;
        stubs.This<kObjectConstruct, 0>().This<kFstreamConstruct, 1>().This<kFstreamDestroy, 0>()
            .This<kIosDestroy, 0>().This<kObjectDestroy, 0>();
        Pair(ctx, "CEventFile()", cases, NoSetup, Original_CEventFile_Construct, Member0{&CEventFile_Construct}, m0);
        Pair(ctx, "~CEventFile", cases, NoSetup, Original_CEventFile_Destroy, Member0{&CEventFile_Destroy}, m0);
    }
}

// Deliberately wrong versions for the self-check.
std::uint32_t __fastcall WrongPlayerdata(std::uintptr_t self, void* edx, std::uint32_t flag, std::uint32_t v1,
                                         std::uint32_t v2, std::uint32_t v3, std::uint32_t v4, std::uint32_t v5,
                                         std::uint32_t clanPack, std::uint32_t text) {
    return CLMPlayerdata_Construct(self, edx, flag, v1, v2, v3, v4, v5, v4, text);  // logs the wrong value
}
std::uint32_t __fastcall WrongText(std::uintptr_t self, void* edx, std::uint32_t result) {
    CLMPlayerdata_Text(self, edx, result);
    As<String>(result)->allocator = 0;
    return result;
}
std::uint32_t __fastcall WrongRequest(std::uintptr_t self, void* edx, std::uint32_t packet, std::uint32_t value) {
    CRequestType_Construct(self, edx, packet, value);
    As<CRequestType>(self)->byte5 = As<std::int8_t>(packet)[5];  // sign-extended
    return static_cast<std::uint32_t>(self);
}
std::uint32_t __fastcall WrongAnnounceLess(std::uintptr_t self, void*, std::uint32_t other) {
    const AnnounceRecord& a = Record(self);
    const AnnounceRecord& b = Record(other);
    if (a.dword6 != b.dword6) {
        return static_cast<std::int32_t>(a.dword6) < static_cast<std::int32_t>(b.dword6) ? 1 : 0;
    }
    return a.byte4 != b.byte4 ? (a.byte4 < b.byte4 ? 1 : 0) : (a.byte5 < b.byte5 ? 1 : 0);
}
std::uint32_t __fastcall WrongExecuteLess(std::uintptr_t self, void*, std::uint32_t other) {
    const CExecuteType* const a = As<CExecuteType>(self);
    const CExecuteType* const b = As<CExecuteType>(other);
    return a->first < b->first || (a->first == b->first && a->second <= b->second) ? 1 : 0;
}
std::uint32_t __fastcall WrongPending(std::uintptr_t self, void* edx, std::uint32_t data, std::uint32_t time,
                                      std::uint32_t present) {
    NetPendingPacket_Construct(self, edx, data, time, present);
    As<NetPendingPacket>(self)->acknowledged[kPlayers - 1] = 0;
    return static_cast<std::uint32_t>(self);
}
std::uint32_t __fastcall WrongAcknowledge(std::uintptr_t self, void*, std::uint32_t player) {
    NetPendingPacket* const packet = As<NetPendingPacket>(self);
    packet->acknowledged[player] = 1;
    for (int i = 0; i < kPlayers; ++i) {
        if (packet->acknowledged[i] != 1) {  // other non-zero values count as clear
            return 0;
        }
    }
    return 1;
}

}  // namespace

S3RE_TEST(NetHelpTypes_MatchOriginal) {
    CompareAll(ctx, Functions{}, 200);
}

S3RE_TEST(NetHelpTypes_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 7; ++k) {
        Functions wrong;
        switch (k) {
        case 0: wrong.playerdata = &WrongPlayerdata; break;
        case 1: wrong.text = &WrongText; break;
        case 2: wrong.request = &WrongRequest; break;
        case 3: wrong.announceLess = &WrongAnnounceLess; break;
        case 4: wrong.executeLess = &WrongExecuteLess; break;
        case 5: wrong.pending = &WrongPending; break;
        default: wrong.acknowledge = &WrongAcknowledge; break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 100);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
