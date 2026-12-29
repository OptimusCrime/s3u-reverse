// Small network helper types of the code between Dirk\netdialogs.cpp and
// Dirk\nethelp.cpp (wip/netdialogs-r15): the lobby's player-data message
// Dirk::priv::CLMPlayerdata, the queue keys CRequestType / CAnnounceType /
// CExecuteType / CAcknowledgeType (CAnnounceType is CNetThread's record of a
// sent announce; was NetPendingPacket, our name) and CEventFile's
// constructor and destructor.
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
// CAnnounceType::operator< (0x0049d900) / operator== (0x0049d940): (other*)
//   ret 4: the announce packets (+0) of both: the ExecuteStep dword +6, then
//   the sender +4 and sequence +5 bytes, compared unsigned (lexicographic) /
//   for equality.
// CExecuteType::operator== (0x0049d990) / operator< (0x0049d9c0): +4 and +8,
//   equality / signed lexicographic.
// CAcknowledgeType::operator== (0x0049d9f0): (other*) ret 4: the
//   acknowledge packets (+0) of both: bytes +4 and +5 equal.
// CExecuteType_Destroy (0x0049d980; was Net_DeletePointee_49d980):
//   ~CExecuteType and ~CAcknowledgeType, folded (net_help_layout.h):
//   operator delete of the owned block (+0). EAX = whatever delete leaves
//   (callers don't use it; ours 0).
//
// CAnnounceType (an announce CNetThread sent and keeps until every player
// acknowledged it; 0x30 bytes, built by CNetThread::PlayEventsFromFile and
// CNetThread::OnNetRequest 0x46c8d0, freed by ~CNetThread):
// CAnnounceType_Construct (0x0049d820; was Net_sub_49d820): (data, time,
//   const byte* present) ret 0xc: +0 = data, +0x2c = time, +4[i] = 1 for
//   the 20 players not present (present[i] == 0), else 0; the 20 resend
//   counters +0x18 = 0. EAX = this.
// CAnnounceType_FreeData (0x0049d870; was Net_sub_49d870): operator
//   delete of +0, +0 = 0. EAX: operator delete's.
// CAnnounceType_Acknowledge (0x0049d890; was Net_sub_49d890): (player)
//   ret 4: +4[player] = 1; AL = 1 when all 20 flags are set (the loop stops
//   at the first clear one). The rest of EAX is the caller's.
// CAnnounceType_IsAcknowledged (0x0049d8c0; was Net_sub_49d8c0): (player)
//   ret 4: AL = +4[player]; the rest of EAX is from the argument.
// CAnnounceType_CountResend (0x0049d8d0; was Net_sub_49d8d0): (player)
//   ret 4: ++(byte) +0x18[player]. EAX = player.
// CAnnounceType_Resends (0x0049d8e0; was Net_sub_49d8e0): (player) ret 4:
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

#include "game/framework/thread_layout.h"
#include "game/net/net_help_layout.h"
#include "game/net/event_file_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/host_crt_iostream.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
s3re::game::framework::CObject* __fastcall Win32_CObject_Construct(s3re::game::framework::CObject* self, void*);                  // game/framework/win32_classes.cpp
}  // namespace s3re::game
namespace s3re::msvc6::old_ios {
Fstream* __fastcall Host_Fstream_Ctor(Fstream* self, void*, std::int32_t mostDerived);  // msvc6/host_crt_iostream.cpp
void __fastcall Host_Fstream_Dtor(IosPlaceOf<Fstream>* self, void*);                   // msvc6/host_crt_iostream.cpp
void __fastcall Host_Ios_Dtor(::s3re::msvc6::old_ios::Ios* self, void*);          // msvc6/host_crt_iostream.cpp
}  // namespace s3re::msvc6::old_ios

namespace s3re::game {

namespace {

using net::CRequestType;
using net::CExecuteType;
using net::CAnnounceType;
using net::CEventFile;
using msvc6::String;

constexpr std::uintptr_t kWriteDword = 0x006038e0;            // Lobby::CLMGeneric::WriteDword (ours)
constexpr std::uintptr_t kWriteString = 0x00602830;           // Lobby::CLMGeneric::WriteString (ours)
constexpr std::uintptr_t kReadDword = 0x00602e20;             // Lobby::CLMGeneric::ReadDword (ours)
constexpr std::uintptr_t kReadString = 0x00602af0;            // Lobby::CLMGeneric::ReadString (ours)
constexpr std::uintptr_t kFstreamConstruct = 0x0061d1cb;      // MSVCIRT fstream::fstream() (platform)
constexpr std::uintptr_t kFstreamDestroy = 0x0061d28c;        // MSVCIRT fstream::~fstream (platform)
constexpr std::uintptr_t kIosDestroy = 0x0061cb9e;            // MSVCIRT ios::~ios (platform)

constexpr std::uint32_t kPlayerdataMessageId = 0;
constexpr std::int32_t kOffsetFlag = 0;
constexpr std::int32_t kOffsetValue4 = 0x10;
constexpr std::int32_t kOffsetValue5 = 0x14;
constexpr std::int32_t kOffsetClanPack = 0x18;
constexpr std::int32_t kOffsetText = 0x1c;

constexpr int kPlayers = 20;                    // CAnnounceType's flag and counter arrays
constexpr std::uint32_t kEventFileMagic = 0x47832443u;
constexpr std::uint32_t kConstructVirtualBase = 1;  // fstream()'s "most derived" flag

// The fields of the announce and acknowledge packets that their keys
// compare (net_thread_announce.cpp).
constexpr std::size_t kPacketSender = 4;
constexpr std::size_t kPacketSequence = 5;
constexpr std::size_t kPacketStep = 6;  // the ExecuteStep (unaligned dword)

std::uint32_t PacketStep(const std::uint8_t* packet) {
    std::uint32_t step;
    std::memcpy(&step, packet + kPacketStep, sizeof(step));
    return step;
}

using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);
using Member8 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c, std::uint32_t d, std::uint32_t e, std::uint32_t f,
                                           std::uint32_t g, std::uint32_t h);

std::uint32_t ReadDwordAt(framework::CLMGeneric* message, std::int32_t offset) {
    return (message)->ReadDword(&offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// Dirk::priv::CLMPlayerdata
// ---------------------------------------------------------------------------

// Purpose: Builds the lobby message with a player's data (seven values and a
// text; logged as the clan pack).
framework::CLMGeneric* __fastcall CLMPlayerdata_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t flag, std::uint32_t v1,
                                                 std::uint32_t v2, std::uint32_t v3, std::uint32_t v4,
                                                 std::uint32_t v5, std::uint32_t clanPack, const String* text) {
    return ::new (self) lobby::CLMPlayerdata(flag, v1, v2, v3, v4, v5, clanPack, text);
}

lobby::CLMPlayerdata::CLMPlayerdata(std::uint32_t flag, std::uint32_t v1, std::uint32_t v2, std::uint32_t v3,
                                    std::uint32_t v4, std::uint32_t v5, std::uint32_t clanPack, const String* text)
    : CLMGeneric(kPlayerdataMessageId) {
    S3RE_ORIGINAL_VTABLE(this, kCLMPlayerdata);
    for (const std::uint32_t value : {flag & 0xff, v1, v2, v3, v4, v5, clanPack}) {
        WriteDword(value);
    }
    WriteString(text);
    const char* chars = text->ptr;
    GameDebugLog(texts::kClanPackLog, clanPack, chars != nullptr ? chars : g_stringNullBuffer.get());
}

// Purpose: Builds a player-data message from received bytes.
framework::CLMGeneric* __fastcall CLMPlayerdata_ConstructFromData(s3re::game::framework::CLMGeneric* self, void*, const void* data,
                                                         std::uint32_t size) {
    return ::new (self) lobby::CLMPlayerdata(data, size);
}

lobby::CLMPlayerdata::CLMPlayerdata(const void* data, std::uint32_t size) : CLMGeneric(data, size, 0) {
    S3RE_ORIGINAL_VTABLE(this, kCLMPlayerdata);
}

// Purpose: Reads the player-data message's flag (its first value).
std::uint32_t __fastcall CLMPlayerdata_IsFlagSet(s3re::game::framework::CLMGeneric* self, void*) {
    return ReadDwordAt(self, kOffsetFlag) != 0 ? 1 : 0;
}

// Purpose: Read the player-data message's fifth and sixth values.
std::uint32_t __fastcall CLMPlayerdata_Value4(s3re::game::framework::CLMGeneric* self, void*) {
    return ReadDwordAt(self, kOffsetValue4);
}
std::uint32_t __fastcall CLMPlayerdata_Value5(s3re::game::framework::CLMGeneric* self, void*) {
    return ReadDwordAt(self, kOffsetValue5);
}

// Purpose: Reads the player-data message's clan pack value.
std::uint32_t __fastcall CLMPlayerdata_ClanPack(s3re::game::framework::CLMGeneric* self, void*) {
    return ReadDwordAt(self, kOffsetClanPack);
}

// Purpose: Reads the player-data message's text.
String* __fastcall CLMPlayerdata_Text(s3re::game::framework::CLMGeneric* self, void*, String* result) {
    String text;  // its allocator byte is never read
    std::int32_t offset = kOffsetText;
    self->ReadString(&text, &offset);
    result->allocator = msvc6::AllocatorByteFrom(result);  // a leftover of the original's frame
    result->ptr = nullptr;
    result->len = 0;
    result->res = 0;
    result->AssignSubstr(&text, 0, 0xffffffffu);
    // The local's destructor, inlined: erase(0, npos), then drop its buffer.
    msvc6::detail::Erase(&text, 0, msvc6::detail::Npos());
    if (text.ptr != nullptr) {
        msvc6::detail::Release(text.ptr);
    }
    return result;
}

// ---------------------------------------------------------------------------
// The queue keys
// ---------------------------------------------------------------------------

namespace net {

// The constructors (0x49d760, 0x49d7b0) and the destructor (0x49d7d0).
CRequestType::CRequestType(std::uint8_t* packet, std::uint32_t value) {
    S3RE_ORIGINAL_VTABLE(this, kCRequestType);
    this->packet = packet;
    byte4 = packet[4];
    byte5 = packet[5];
    this->value = value;
}

CRequestType::CRequestType(std::uint32_t a, std::uint32_t b) {
    S3RE_ORIGINAL_VTABLE(this, kCRequestType);
    packet = nullptr;
    byte4 = a;
    byte5 = b;
}

CRequestType::~CRequestType() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCRequestType);
    byte4 = 0xffffffffu;
    byte5 = 0xffffffffu;
    msvc6::GameOperatorDelete(packet);
}

}  // namespace net

// Purpose: Key of a received request packet (its bytes 4 and 5) with a value.
net::CRequestType* __fastcall CRequestType_Construct(s3re::game::net::CRequestType* self, void*, std::uint8_t* packet,
                                                     std::uint32_t value) {
    return ::new (self) CRequestType(packet, value);
}

// Purpose: Key without a packet, for looking a request up.
net::CRequestType* __fastcall CRequestType_ConstructKey(s3re::game::net::CRequestType* self, void*, std::uint32_t a, std::uint32_t b) {
    return ::new (self) CRequestType(a, b);
}

// Purpose: Destructor: frees the packet.
void __fastcall CRequestType_Destroy(s3re::game::net::CRequestType* self, void*) {
    self->CRequestType::~CRequestType();
}

net::CRequestType* __fastcall CRequestType_ScalarDeletingDestructor(s3re::game::net::CRequestType* self, void*, std::uint32_t flags) {
    // ~CRequestType through its S3.EXE address (hooked to CRequestType_Destroy),
    // a call as in the original; its emulator spec probes that call.
    self->Destroy();
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

// Purpose: Request keys are equal when both packet bytes are.
std::uint32_t __fastcall CRequestType_Equal(s3re::game::net::CRequestType* self, void*, s3re::game::net::CRequestType* other) {
    const CRequestType* const a = self;
    const CRequestType* const b = other;
    return a->byte4 == b->byte4 && a->byte5 == b->byte5 ? 1 : 0;
}

// Purpose: Ordering of the announcement list (by the dword, then the two
// bytes; unsigned).
std::uint32_t __fastcall CAnnounceType_Less(s3re::game::net::CAnnounceType* self, void*, s3re::game::net::CAnnounceType* other) {
    const std::uint8_t* const a = self->data;
    const std::uint8_t* const b = other->data;
    if (PacketStep(a) != PacketStep(b)) {
        return PacketStep(a) < PacketStep(b) ? 1 : 0;
    }
    if (a[kPacketSender] != b[kPacketSender]) {
        return a[kPacketSender] < b[kPacketSender] ? 1 : 0;
    }
    return a[kPacketSequence] < b[kPacketSequence] ? 1 : 0;
}

// Purpose: Equality of the announcement list's entries.
std::uint32_t __fastcall CAnnounceType_Equal(s3re::game::net::CAnnounceType* self, void*, s3re::game::net::CAnnounceType* other) {
    const std::uint8_t* const a = self->data;
    const std::uint8_t* const b = other->data;
    return PacketStep(a) == PacketStep(b) && a[kPacketSender] == b[kPacketSender] &&
                   a[kPacketSequence] == b[kPacketSequence]
               ? 1
               : 0;
}

// Purpose: Equality and ordering (signed) of the execution list's keys.
std::uint32_t __fastcall CExecuteType_Equal(s3re::game::net::CExecuteType* self, void*, s3re::game::net::CExecuteType* other) {
    const CExecuteType* const a = self;
    const CExecuteType* const b = other;
    return a->sender == b->sender && a->sequence == b->sequence ? 1 : 0;
}
std::uint32_t __fastcall CExecuteType_Less(s3re::game::net::CExecuteType* self, void*, s3re::game::net::CExecuteType* other) {
    const CExecuteType* const a = self;
    const CExecuteType* const b = other;
    if (a->sender != b->sender) {
        return a->sender < b->sender ? 1 : 0;
    }
    return a->sequence < b->sequence ? 1 : 0;
}

// Purpose: Equality of the acknowledgement list's entries (two bytes).
std::uint32_t __fastcall CAcknowledgeType_Equal(s3re::game::net::CAcknowledgeType* self, void*, s3re::game::net::CAcknowledgeType* other) {
    const std::uint8_t* const a = self->block;
    const std::uint8_t* const b = other->block;
    return a[kPacketSender] == b[kPacketSender] && a[kPacketSequence] == b[kPacketSequence] ? 1 : 0;
}

// Purpose: The destructor of CExecuteType and CAcknowledgeType (folded):
// frees the command or acknowledge block the object owns.
std::uint32_t __fastcall CExecuteType_Destroy(net::OwnedBlock* self, void* /*edx*/) {
    msvc6::GameOperatorDelete(self->block);
    return 0;
}

// ---------------------------------------------------------------------------
// CAnnounceType
// ---------------------------------------------------------------------------

// Purpose: Starts tracking a sent packet: players not in the game count as
// having acknowledged it.
s3re::game::net::CAnnounceType* __fastcall CAnnounceType_Construct(s3re::game::net::CAnnounceType* self, void*, std::uint8_t* data,
                                                    std::uint32_t time, const std::uint8_t* present) {
    CAnnounceType* const packet = self;
    packet->data = data;
    packet->sent_time = time;
    for (int i = 0; i < kPlayers; ++i) {
        packet->acknowledged[i] = present[i] != 0 ? 0 : 1;
    }
    std::memset(packet->resends, 0, sizeof(packet->resends));
    return self;
}

// Purpose: Frees the tracked packet's data.
void __fastcall CAnnounceType_FreeData(s3re::game::net::CAnnounceType* self, void*) {
    CAnnounceType* const packet = self;
    msvc6::GameOperatorDelete(packet->data);
    packet->data = nullptr;
}

// Purpose: Notes a player's acknowledgement; true when every player has.
std::uint32_t __fastcall CAnnounceType_Acknowledge(s3re::game::net::CAnnounceType* self, void*, std::uint32_t player) {
    CAnnounceType* const packet = self;
    packet->acknowledged[player] = 1;  // the index is not checked
    for (int i = 0; i < kPlayers; ++i) {
        if (packet->acknowledged[i] == 0) {
            return 0;
        }
    }
    return 1;
}

// Purpose: Whether a player acknowledged the packet (AL).
std::uint32_t __fastcall CAnnounceType_IsAcknowledged(s3re::game::net::CAnnounceType* self, void*, std::uint32_t player) {
    return (player & 0xffffff00u) | self->acknowledged[player];
}

// Purpose: Counts one more resend of the packet to a player.
void __fastcall CAnnounceType_CountResend(s3re::game::net::CAnnounceType* self, void*, std::uint32_t player) {
    ++self->resends[player];
}

// Purpose: How often the packet was resent to a player (AL).
std::uint32_t __fastcall CAnnounceType_Resends(s3re::game::net::CAnnounceType* self, void*, std::uint32_t player) {
    return (player & 0xffffff00u) | self->resends[player];
}

// Purpose: The folded getter of the dword at +0x2c: a pending packet's sent
// time.
std::uint32_t __fastcall GetMemberDword2C(const CAnnounceType* self, void*) {
    return self->sent_time;
}

// The same function under its other callers' types (S3RE_FOLDED, game/call.h):
// Purpose: The configuration's detach flags.
std::uint32_t __fastcall GameConfig_DetachFlags(const GameConfig* self, void*) {
    return self->dword2c;
}
S3RE_FOLDED(0x0049d8f0, GetMemberDword2C, GameConfig_DetachFlags);

// Purpose: A lobby group's flags.
std::uint32_t __fastcall LobbyGroup_GetFlags(const lobby::Group* self, void*) {
    return self->flags;
}
S3RE_FOLDED(0x0049d8f0, GetMemberDword2C, LobbyGroup_GetFlags);

// ---------------------------------------------------------------------------
// CEventFile
// ---------------------------------------------------------------------------

net::CEventFile::CEventFile() {
    S3RE_ORIGINAL_VTABLE(this, kCEventFile);
    S3RE_CALL(kFstreamConstruct, msvc6::old_ios::Host_Fstream_Ctor)(stream.get(), nullptr, kConstructVirtualBase);
    buffer = nullptr;
    header[0] = kEventFileMagic;
    header[1] = 0;
}

net::CEventFile::~CEventFile() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCEventFile);
    msvc6::old_ios::DestroyWholeStream(stream.get(), S3RE_CALL(kFstreamDestroy, msvc6::old_ios::Host_Fstream_Dtor),
                                       S3RE_CALL(kIosDestroy, msvc6::old_ios::Host_Ios_Dtor));
}

// Purpose: Constructor of the `-record` / `-play` event file.
s3re::game::net::CEventFile* __fastcall CEventFile_Construct(s3re::game::net::CEventFile* self, void*) {
    return ::new (self) CEventFile();
}

// Purpose: Destructor of the event file (closes the stream).
void __fastcall CEventFile_Destroy(s3re::game::net::CEventFile* self, void*) {
    self->CEventFile::~CEventFile();
}

S3RE_HOOK(0x0049ca80, CLMPlayerdata_Construct, decltype(&CLMPlayerdata_Construct), Original_CLMPlayerdata_Construct, CLMPlayerdata_Construct);
S3RE_HOOK(0x0049cb70, CLMPlayerdata_ConstructFromData, decltype(&CLMPlayerdata_ConstructFromData), Original_CLMPlayerdata_ConstructFromData,
          CLMPlayerdata_ConstructFromData);
S3RE_HOOK(0x0049cba0, CLMPlayerdata_IsFlagSet, decltype(&CLMPlayerdata_IsFlagSet), Original_CLMPlayerdata_IsFlagSet, CLMPlayerdata_IsFlagSet);
S3RE_HOOK(0x0049cbc0, CLMPlayerdata_Value4, decltype(&CLMPlayerdata_Value4), Original_CLMPlayerdata_Value4, CLMPlayerdata_Value4);
S3RE_HOOK(0x0049cbe0, CLMPlayerdata_Value5, decltype(&CLMPlayerdata_Value5), Original_CLMPlayerdata_Value5, CLMPlayerdata_Value5);
S3RE_HOOK(0x0049cc00, CLMPlayerdata_ClanPack, decltype(&CLMPlayerdata_ClanPack), Original_CLMPlayerdata_ClanPack, CLMPlayerdata_ClanPack);
S3RE_HOOK(0x0049cc20, CLMPlayerdata_Text, decltype(&CLMPlayerdata_Text), Original_CLMPlayerdata_Text, CLMPlayerdata_Text);
S3RE_HOOK(0x0049d760, CRequestType_Construct, decltype(&CRequestType_Construct), Original_CRequestType_Construct, CRequestType_Construct);
S3RE_HOOK(0x0049d7b0, CRequestType_ConstructKey, decltype(&CRequestType_ConstructKey), Original_CRequestType_ConstructKey,
          CRequestType_ConstructKey);
S3RE_HOOK(0x0049d7d0, CRequestType_Destroy,decltype(&CRequestType_Destroy), Original_CRequestType_Destroy, CRequestType_Destroy);
S3RE_HOOK(0x0049d790, CRequestType_ScalarDeletingDestructor, decltype(&CRequestType_ScalarDeletingDestructor), Original_CRequestType_ScalarDeletingDestructor,
          CRequestType_ScalarDeletingDestructor);
S3RE_HOOK(0x0049d7f0, CRequestType_Equal, decltype(&CRequestType_Equal), Original_CRequestType_Equal, CRequestType_Equal);
S3RE_HOOK(0x0049d900, CAnnounceType_Less, decltype(&CAnnounceType_Less), Original_CAnnounceType_Less, CAnnounceType_Less);
S3RE_HOOK(0x0049d940, CAnnounceType_Equal, decltype(&CAnnounceType_Equal), Original_CAnnounceType_Equal, CAnnounceType_Equal);
S3RE_HOOK(0x0049d990, CExecuteType_Equal, decltype(&CExecuteType_Equal), Original_CExecuteType_Equal, CExecuteType_Equal);
S3RE_HOOK(0x0049d9c0, CExecuteType_Less, decltype(&CExecuteType_Less), Original_CExecuteType_Less, CExecuteType_Less);
S3RE_HOOK(0x0049d9f0, CAcknowledgeType_Equal, decltype(&CAcknowledgeType_Equal), Original_CAcknowledgeType_Equal, CAcknowledgeType_Equal);
S3RE_HOOK(0x0049d980, CExecuteType_Destroy, decltype(&CExecuteType_Destroy), Original_CExecuteType_Destroy, CExecuteType_Destroy);
S3RE_HOOK(0x0049d820, CAnnounceType_Construct, decltype(&CAnnounceType_Construct), Original_CAnnounceType_Construct,
          CAnnounceType_Construct);
S3RE_HOOK(0x0049d870, CAnnounceType_FreeData,decltype(&CAnnounceType_FreeData), Original_CAnnounceType_FreeData,
          CAnnounceType_FreeData);
S3RE_HOOK(0x0049d890, CAnnounceType_Acknowledge, decltype(&CAnnounceType_Acknowledge), Original_CAnnounceType_Acknowledge,
          CAnnounceType_Acknowledge);
S3RE_HOOK(0x0049d8c0, CAnnounceType_IsAcknowledged, decltype(&CAnnounceType_IsAcknowledged), Original_CAnnounceType_IsAcknowledged,
          CAnnounceType_IsAcknowledged);
S3RE_HOOK(0x0049d8d0, CAnnounceType_CountResend,decltype(&CAnnounceType_CountResend), Original_CAnnounceType_CountResend,
          CAnnounceType_CountResend);
S3RE_HOOK(0x0049d8e0, CAnnounceType_Resends, decltype(&CAnnounceType_Resends), Original_CAnnounceType_Resends,
          CAnnounceType_Resends);
S3RE_HOOK(0x0049d8f0, GetMemberDword2C, decltype(&GetMemberDword2C), Original_GetMemberDword2C, GetMemberDword2C);
using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
S3RE_HOOK(0x0049da20, CEventFile_Construct, decltype(&CEventFile_Construct), Original_CEventFile_Construct, CEventFile_Construct);
S3RE_HOOK(0x0049dab0, CEventFile_Destroy, decltype(&CEventFile_Destroy), Original_CEventFile_Destroy, CEventFile_Destroy);

}  // namespace s3re::game
