// The list readers of Lobby::CLMMessage18, the index server's answer to the
// logon (Dirk\Lobby.cpp; r20-part5; our names). Each is (hidden result
// vector*) ret 4 on the message and returns the result. The message:
// header (12 bytes; the count of the first list at +8), then n texts
// (zero-terminated), then a dword m and m entries (a text and a dword).
// CLobbySession::vf29_sub48 (0x5ccc50) stores the three lists at +0x84,
// +0xa0 and +0xbc of the session.
//
// GetSortedTexts (0x005e8640, was Lobby_sub_5e8640): the first list into a
// WCValSortedVector<String>. A local vector (0x414510 (10, 5), vtable
// 0x656d04), a local string S (_Tidy(false)); ASSERT(GetSize () >
// sizeof (MsgHeader) + 3*sizeof (unsigned int)) (line 1215; the file string
// by _Tidy(false) + two temporaries, the condition default-constructed +
// two temporaries); n from +8; for each text from +12: a string T
// (default-constructed; = the text through two temporaries unless the
// address is null) assigned to S, T destroyed inline (erase + _Tidy(true)),
// the offset advanced by S's length + 1, the position from the vector's
// slot 3 (&S, 3, &index) when it has elements (else 0), insertAt 0x4148a0
// (index, &S). The result: 0x4993f0 (0, 0), vtable 0x656d04, assigned from
// the local (0x44cf10); S destroyed; the local (vtable 0x656d04) by
// 0x5df310. No bounds check in the loop (CheckedAt's own).
//
// GetEntryTexts (0x005e8a40, was Lobby_sub_5e8a40): the texts of the
// entries into a WCValOrderedVector<String> (0x457ea0 (10, 5), vtable
// 0x655440): the same size check (line 1237); the first list skipped (each
// text read into S as above, with ASSERT(pos < GetSize ()) (line 1244)
// before each read, signed); ASSERT(pos < GetSize ()) (line 1249); m and
// for each entry: ASSERT(pos < GetSize ()) (line 1255; both strings by
// string(text, -1)), the text (string(text, -1) 0x401a10, a temporary)
// assigned to S and appended (insertAt (length, &S)), the offset advanced
// by S's length + 5. The result copy-constructed (0x409c40); S destroyed;
// the local (vtable 0x655440) by 0x40a280.
//
// GetEntryIds (0x005e9220, was Lobby_sub_5e9220): the dwords of the entries
// into a WCValOrderedVector<unsigned int> (0x466110 (10, 5), vtable
// 0x656d44): as GetEntryTexts (lines 1274, 1281, 1286); per entry:
// ASSERT(pos < GetSize ()) (line 1292; the file string default-constructed
// + temporaries, the condition by string(text, -1)), the text skipped
// through S (offset + S's length + 1), ASSERT(pos < GetSize ()) (line 1296;
// both by string(text, -1)), the dword appended (0x428d10 (length,
// &value)), offset + 4. The result copy-constructed (0x5f3e40); S
// destroyed; the local by 0x44caa0.
//
// Unwinding (EH maps 0x688f00, 0x688fb8, 0x689118): the strings by stage,
// S, the local vector, and the result once its copy finished (the frame's
// "constructed" flag; GetSortedTexts also while the result is assigned).
//
// Allocator bytes: S's comes from an uninitialized byte of the original's
// frame and is copied into the result's strings by insertAt and the
// result's copy, whose copies also take bytes from the addresses of S and
// the local vector. Ours keeps S and the local vector at the original's
// places in a mirrored frame (S3RE_FRAME_THUNK, lobby_frames.h) and reads
// S's byte where the original does, so the results are the same. Known
// difference (docs/reimplementation_notes.md, uninitialized stack data):
// the assertion strings and the temporaries take 0 as allocator byte
// (uninitialized frame bytes in the original; only ThrowDataError's copies
// of the two assertion strings see them).

#include "game/call.h"
#include "game/net/lobby_frames.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "test/stack_fill.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
::s3re::watcom::VectorBase* __fastcall VectorConstructor_414510(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall StringVector_InsertAt(::s3re::watcom::PtrVector* self, void*, std::int32_t index,
                                               const ::s3re::msvc6::String* value);  // watcom/string_vector.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_4993f0(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall LobbyStringVector_Assign_44cf10(::s3re::watcom::VectorBase* self, void*,
                                                         std::uint32_t from);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall StringVectorDestructor_5df310(::s3re::watcom::VectorBase* self,
                                                       void*);  // watcom/string_vector.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_457ea0(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
::s3re::watcom::VectorBase* __fastcall StringVector_CopyConstruct(
    ::s3re::watcom::VectorBase* self, void*, const ::s3re::watcom::VectorBase* from);  // watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_40a280(::s3re::watcom::VectorBase* self,
                                                       void*);  // watcom/string_vector.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_466110(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall WordVectorInsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                            std::uint32_t value);  // watcom/vector_insert.cpp
::s3re::watcom::VectorBase* __fastcall VectorCopy_5f3e40(
    ::s3re::watcom::VectorBase* self, void*, const ::s3re::watcom::VectorBase* from);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_44caa0(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/bare_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using namespace lobby_frames;
using watcom::VectorBase;

constexpr std::uint32_t kListCapacity = 10;
constexpr std::uint32_t kListGrow = 5;
constexpr std::uint32_t kHeaderBytes = 16;  // the size check: GetSize () > 16
constexpr std::uint32_t kCountOffset = 8;   // the first list's count
constexpr std::uint32_t kFirstText = 12;
constexpr std::uint32_t kFindPosition = 3;  // the sorted vector's slot 3 mode: the insertion position
constexpr std::uint32_t kFindSlot = 3;

constexpr std::uintptr_t kSortedStringsConstruct = 0x00414510;  // WCValSortedVector<String>(capacity, grow)
constexpr std::uintptr_t kSortedStringsEmpty = 0x004993f0;      // its base (capacity, grow) for the result
constexpr std::uintptr_t kSortedStringsAssign = 0x0044cf10;     // operator=
S3RE_CODE_CONSTANT std::uintptr_t kSortedStringsDestroy = S3RE_CODE(0x005df310, StringVectorDestructor_5df310);    // ~WCValSortedVector<String>
S3RE_CODE_CONSTANT std::uintptr_t kSortedStringsUnwind = S3RE_CODE(0x0044c980, StringVectorDestructor_44c980);     // the EH map's destructor
constexpr std::uintptr_t kStringsInsertAt = 0x004148a0;         // WC...Vector<String>::insertAt(index, &value)
constexpr std::uintptr_t kStringsConstruct = 0x00457ea0;        // WCValOrderedVector<String>(capacity, grow)
constexpr std::uintptr_t kStringsCopy = 0x00409c40;             // its copy constructor
constexpr std::uintptr_t kStringsDestroy = 0x0040a280;          // ~WCValOrderedVector<String> (the base part)
S3RE_CODE_CONSTANT std::uintptr_t kStringsUnwind = S3RE_CODE(0x00409d50, StringVectorDestructor_409d50);           // the EH map's destructor
constexpr std::uintptr_t kIdsConstruct = 0x00466110;            // WCValOrderedVector<unsigned>(capacity, grow)
constexpr std::uintptr_t kIdsInsertAt = 0x00428d10;             // insertAt(index, &value)
constexpr std::uintptr_t kIdsCopy = 0x005f3e40;                 // its copy constructor
S3RE_CODE_CONSTANT std::uintptr_t kIdsDestroy = S3RE_CODE(0x0044caa0, VectorDestructor_44caa0);              // its destructor (also the EH map's)

constexpr std::int32_t kSortedSizeLine = 1215;
constexpr std::int32_t kTextsSizeLine = 1237;
constexpr std::int32_t kTextsSkipLine = 1244;
constexpr std::int32_t kTextsCountLine = 1249;
constexpr std::int32_t kTextsEntryLine = 1255;
constexpr std::int32_t kIdsSizeLine = 1274;
constexpr std::int32_t kIdsSkipLine = 1281;
constexpr std::int32_t kIdsCountLine = 1286;
constexpr std::int32_t kIdsEntryLine = 1292;
constexpr std::int32_t kIdsValueLine = 1296;

constexpr StringRecipe kTidyTemps{Make::TidyThenTemps, FirstTemp::FromText};
constexpr StringRecipe kDefaultTemps{Make::DefaultThenTemps, FirstTemp::FromText};
constexpr StringRecipe kFromChars{Make::FromChars};

void AssertSizeAboveHeader(StringRecipe fileRecipe, std::int32_t line) {
    AssertFailed({texts::kLobbyFile.c_str(), fileRecipe, texts::kSizeAboveHeaderThreeUints.c_str(), kDefaultTemps,
                  kThrowDataError, line});
}

void AssertPosition(StringRecipe fileRecipe, StringRecipe conditionRecipe, std::int32_t line) {
    AssertFailed({texts::kLobbyFile.c_str(), fileRecipe, texts::kPosBelowSize.c_str(), conditionRecipe,
                  kThrowDataError, line});
}

// The text at `address` into `s` through a default-constructed string T
// (assigned from the text through two temporaries unless it is null), T
// destroyed inline (erase + _Tidy(true)).
void ReadTextThroughTemporary(Cleanups& c, String* s, std::uint32_t address) {
    String t{};
    std::uint8_t allocator = 0;
    Call(S3RE_CALL(kStringDefault, msvc6::String_Default), &t, Address(&allocator));
    c.Push(kStringTidyFree, &t);
    if (address != 0) {
        AssignThroughTemporaries(c, &t, static_cast<const char*>(Pointer(address)), FirstTemp::FromText);
    }
    c.Retarget(kStringDestroy);
    Call(S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr), s, Address(&t), 0, Npos());
    c.Retarget(kStringTidyFree);
    Call(S3RE_CALL(kStringErase, msvc6::String_Erase), &t, 0, Npos());
    c.Pop();
    Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &t, 1);
}

// The text at `address` into `s` through string(text, -1), destroyed.
void ReadTextFromChars(Cleanups& c, String* s, std::uint32_t address) {
    String u{};
    Call(S3RE_CALL(kStringFromChars, msvc6::String_FromChars), &u, address, 0xFFFFFFFFu);
    c.Push(kStringDestroy, &u);
    Call(S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr), s, Address(&u), 0, Npos());
    c.Pop();
    Call(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &u);
}

// The local string S: _Tidy(false) with the allocator byte the original
// reads from an uninitialized byte of its frame.
void StartLocalString(Cleanups& c, String* s, const std::uint8_t* allocator) {
    s->allocator = *allocator;
    Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), s, 0);
    c.Push(kStringDestroy, s);
}

// The first list skipped (GetEntryTexts / GetEntryIds): each text read into
// S after ASSERT(pos < GetSize ()). Returns the offset after it.
std::uint32_t SkipFirstList(Cleanups& c, std::uint32_t message, String* s, std::int32_t line) {
    std::uint32_t offset = kFirstText;
    for (std::uint32_t count = *static_cast<const std::uint32_t*>(Pointer(MessageAt(message, kCountOffset)));
         count != 0; --count) {
        if (!(static_cast<std::int32_t>(offset) < static_cast<std::int32_t>(MessageSize(message)))) {
            AssertPosition(kDefaultTemps, kDefaultTemps, line);
        }
        ReadTextThroughTemporary(c, s, MessageAt(message, offset));
        offset += s->len + 1;
    }
    return offset;
}

bool BeyondEnd(std::uint32_t message, std::uint32_t offset) {
    return !(static_cast<std::int32_t>(offset) < static_cast<std::int32_t>(MessageSize(message)));
}

using FindFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, const String* value, std::uint32_t mode,
                                          std::uint32_t* index);

}  // namespace

using ReaderFn = VectorBase*(__fastcall*)(std::uint32_t message, void* edx, VectorBase* result);

// The bodies behind the frame thunks (lobby_frames.h): the original's frame
// F = return address slot - 0xbc / 0xec / 0xf0; the local vector and S at
// their places there (the vector and string copies take allocator bytes
// from their addresses), S's allocator byte read where the original reads
// it.
std::uint32_t __fastcall GetSortedTextsBody(std::uint32_t message, std::uint8_t* frame, const std::uint32_t* args);
std::uint32_t __fastcall GetEntryTextsBody(std::uint32_t message, std::uint8_t* frame, const std::uint32_t* args);
std::uint32_t __fastcall GetEntryIdsBody(std::uint32_t message, std::uint8_t* frame, const std::uint32_t* args);

S3RE_FRAME_THUNK(Lobby_CLMMessage18_GetSortedTexts, GetSortedTextsBody, 0xbc, 4)
S3RE_FRAME_THUNK(Lobby_CLMMessage18_GetEntryTexts, GetEntryTextsBody, 0xec, 4)
S3RE_FRAME_THUNK(Lobby_CLMMessage18_GetEntryIds, GetEntryIdsBody, 0xf0, 4)

S3RE_HOOK_NAKED(0x005e8640, Lobby_CLMMessage18_GetSortedTexts, ReaderFn, Original_Lobby_CLMMessage18_GetSortedTexts,
                Lobby_CLMMessage18_GetSortedTexts);
S3RE_HOOK_NAKED(0x005e8a40, Lobby_CLMMessage18_GetEntryTexts, ReaderFn, Original_Lobby_CLMMessage18_GetEntryTexts,
                Lobby_CLMMessage18_GetEntryTexts);
S3RE_HOOK_NAKED(0x005e9220, Lobby_CLMMessage18_GetEntryIds, ReaderFn, Original_Lobby_CLMMessage18_GetEntryIds,
                Lobby_CLMMessage18_GetEntryIds);

// Purpose: reads the first text list of the index server's logon answer,
// sorted (the session keeps it at +0x84).
std::uint32_t __fastcall GetSortedTextsBody(std::uint32_t message, std::uint8_t* frame, const std::uint32_t* args) {
    auto* const result = static_cast<VectorBase*>(Pointer(args[0]));
    VectorBase& list = *FrameAt<VectorBase>(frame, 0x54);  // F+0x54
    String& s = *FrameAt<String>(frame, 0x34);           // F+0x34
    Cleanups c;
    volatile std::uint32_t resultConstructed = 0;
    Guarded(c, [&] {
        Call(S3RE_CALL(kSortedStringsConstruct, watcom::VectorConstructor_414510), &list, kListCapacity,
             kListGrow);
        c.PushIf(kSortedStringsUnwind, Address(result), &resultConstructed);
        c.Push(kSortedStringsUnwind, &list);
        list.vtable = vtables::kWCValSortedVector_String;
        StartLocalString(c, &s, frame + 0x13);
        if (MessageSize(message) <= kHeaderBytes) {
            AssertSizeAboveHeader(kTidyTemps, kSortedSizeLine);
        }
        std::uint32_t offset = kFirstText;
        for (std::uint32_t count = *static_cast<const std::uint32_t*>(Pointer(MessageAt(message, kCountOffset)));
             count != 0; --count) {
            ReadTextThroughTemporary(c, &s, MessageAt(message, offset));
            std::uint32_t index = 0;
            offset += s.len + 1;
            if (list.length > 0) {
                const auto* const vtable = static_cast<const std::uintptr_t*>(Pointer(list.vtable));
                reinterpret_cast<FindFn>(vtable[kFindSlot])(&list, nullptr, &s, kFindPosition, &index);
            }
            Call(S3RE_CALL(kStringsInsertAt, watcom::StringVector_InsertAt), &list, index, Address(&s));
        }
        Call(S3RE_CALL(kSortedStringsEmpty, watcom::VectorConstructor_4993f0), result, 0, 0);
        c.Push(kSortedStringsDestroy, result);
        result->vtable = vtables::kWCValSortedVector_String;
        Call(S3RE_CALL(kSortedStringsAssign, watcom::LobbyStringVector_Assign_44cf10), result, Address(&list));
        c.Pop();
        resultConstructed = 1;
        c.Pop();
        Call(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &s);
        c.Pop();
        list.vtable = vtables::kWCValSortedVector_String;
        Call(S3RE_CALL(kSortedStringsDestroy, watcom::StringVectorDestructor_5df310), &list);
    });
    return Address(result);
}

// Purpose: reads the texts of the entries (text and dword) of the index
// server's logon answer (the session keeps them at +0xa0).
std::uint32_t __fastcall GetEntryTextsBody(std::uint32_t message, std::uint8_t* frame, const std::uint32_t* args) {
    auto* const result = static_cast<VectorBase*>(Pointer(args[0]));
    VectorBase& list = *FrameAt<VectorBase>(frame, 0xc4);  // F+0xc4
    String& s = *FrameAt<String>(frame, 0x54);           // F+0x54
    Cleanups c;
    volatile std::uint32_t resultConstructed = 0;
    Guarded(c, [&] {
        Call(S3RE_CALL(kStringsConstruct, watcom::VectorConstructor_457ea0), &list, kListCapacity, kListGrow);
        c.PushIf(kStringsUnwind, Address(result), &resultConstructed);
        c.Push(kStringsUnwind, &list);
        list.vtable = vtables::kWCValOrderedVector_String;
        StartLocalString(c, &s, frame + 0x15);
        if (MessageSize(message) <= kHeaderBytes) {
            AssertSizeAboveHeader(kDefaultTemps, kTextsSizeLine);
        }
        std::uint32_t offset = SkipFirstList(c, message, &s, kTextsSkipLine);
        if (BeyondEnd(message, offset)) {
            AssertPosition(kDefaultTemps, kDefaultTemps, kTextsCountLine);
        }
        std::uint32_t count = *static_cast<const std::uint32_t*>(Pointer(MessageAt(message, offset)));
        offset += 4;
        for (; count != 0; --count) {
            if (BeyondEnd(message, offset)) {
                AssertPosition(kFromChars, kFromChars, kTextsEntryLine);
            }
            ReadTextFromChars(c, &s, MessageAt(message, offset));
            offset += s.len + 5;  // the text, its zero and the entry's dword
            Call(S3RE_CALL(kStringsInsertAt, watcom::StringVector_InsertAt), &list, list.length, Address(&s));
        }
        Call(S3RE_CALL(kStringsCopy, watcom::StringVector_CopyConstruct), result, Address(&list));
        resultConstructed = 1;
        c.Pop();
        Call(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &s);
        c.Pop();
        list.vtable = vtables::kWCValOrderedVector_String;
        Call(S3RE_CALL(kStringsDestroy, watcom::StringVectorDestructor_40a280), &list);
    });
    return Address(result);
}

// Purpose: reads the dwords of the entries (text and dword) of the index
// server's logon answer (the session keeps them at +0xbc).
std::uint32_t __fastcall GetEntryIdsBody(std::uint32_t message, std::uint8_t* frame, const std::uint32_t* args) {
    auto* const result = static_cast<VectorBase*>(Pointer(args[0]));
    VectorBase& list = *FrameAt<VectorBase>(frame, 0xc8);  // F+0xc8
    String& s = *FrameAt<String>(frame, 0x58);           // F+0x58
    Cleanups c;
    volatile std::uint32_t resultConstructed = 0;
    Guarded(c, [&] {
        Call(S3RE_CALL(kIdsConstruct, watcom::VectorConstructor_466110), &list, kListCapacity, kListGrow);
        c.PushIf(kIdsDestroy, Address(result), &resultConstructed);
        c.Push(kIdsDestroy, &list);
        list.vtable = vtables::kUIntVector;
        StartLocalString(c, &s, frame + 0x17);
        if (MessageSize(message) <= kHeaderBytes) {
            AssertSizeAboveHeader(kDefaultTemps, kIdsSizeLine);
        }
        std::uint32_t offset = SkipFirstList(c, message, &s, kIdsSkipLine);
        if (BeyondEnd(message, offset)) {
            AssertPosition(kDefaultTemps, kDefaultTemps, kIdsCountLine);
        }
        std::uint32_t count = *static_cast<const std::uint32_t*>(Pointer(MessageAt(message, offset)));
        offset += 4;
        for (; count != 0; --count) {
            if (BeyondEnd(message, offset)) {
                AssertPosition(kDefaultTemps, kFromChars, kIdsEntryLine);
            }
            ReadTextFromChars(c, &s, MessageAt(message, offset));
            offset += s.len + 1;
            if (BeyondEnd(message, offset)) {
                AssertPosition(kFromChars, kFromChars, kIdsValueLine);
            }
            std::uint32_t value = *static_cast<const std::uint32_t*>(Pointer(MessageAt(message, offset)));
            Call(S3RE_CALL(kIdsInsertAt, watcom::WordVectorInsertAt), &list, list.length, Address(&value));
            offset += 4;
        }
        Call(S3RE_CALL(kIdsCopy, watcom::VectorCopy_5f3e40), result, Address(&list));
        resultConstructed = 1;
        c.Pop();
        Call(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &s);
        c.Pop();
        Call(S3RE_CALL(kIdsDestroy, watcom::VectorDestructor_44caa0), &list);
    });
    return Address(result);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h heap; everything real: the message members, the
// strings, the vectors, ThrowDataError): a message at scene 0x100 whose
// block (+4: CMemoryBlock {vtable, data, reserved, used}) holds a buffer at
// 0x400: the header (id, 0, the size word, a dword), the count n, n texts,
// a count m and m entries (text, dword). Malformed variants: the size word
// at most 16, a count larger than the texts, the size word below the data
// (the position checks fail), the block shorter (CheckedAt throws). The
// stack below the test is zeroed before each run, so the original's
// uninitialized allocator bytes are 0 like ours. Compared: EAX (relative),
// the exception, the scene, the heap and the logs.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kMessage = 0x100;
constexpr std::size_t kResult = 0x200;
constexpr std::size_t kBuffer = 0x400;

void PutDword(std::vector<std::uint8_t>& bytes, std::uint32_t v) {
    for (int k = 0; k < 4; ++k) {
        bytes.push_back(static_cast<std::uint8_t>(v >> (8 * k)));
    }
}

void PutText(test::Rng& rng, std::vector<std::uint8_t>& bytes) {
    const std::uint32_t length = rng.Chance(1, 6) ? 0 : rng.Below(12);
    for (std::uint32_t k = 0; k < length; ++k) {
        // Few letters, so the sorted vector sees equal texts too.
        bytes.push_back(static_cast<std::uint8_t>(rng.Chance(1, 2) ? 'a' + rng.Below(3) : 1 + rng.Below(255)));
    }
    bytes.push_back(0);
}

void Compare(test::Context& ctx, ReaderFn original, ReaderFn ours, const char* name, int cases) {
    test::Rng& rng = ctx.rng();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int n = 0; n < cases; ++n) {
        std::memset(initial.data(), 0, initial.size());
        rng.Fill(initial.data() + kResult, 0x1c);
        std::vector<std::uint8_t> bytes = {static_cast<std::uint8_t>(rng.Next32()), 0, 0, 0};
        PutDword(bytes, rng.Next32());
        const std::uint32_t texts = rng.Below(6);
        PutDword(bytes, rng.Chance(1, 12) ? texts + 1 + rng.Below(3) : texts);
        for (std::uint32_t i = 0; i < texts; ++i) {
            PutText(rng, bytes);
        }
        const std::uint32_t entries = rng.Below(6);
        PutDword(bytes, rng.Chance(1, 12) ? entries + 1 + rng.Below(3) : entries);
        for (std::uint32_t i = 0; i < entries; ++i) {
            PutText(rng, bytes);
            PutDword(bytes, rng.Chance(1, 2) ? rng.Below(4) : rng.Next32());
        }
        std::uint32_t size = static_cast<std::uint32_t>(bytes.size());
        if (rng.Chance(1, 12)) {
            size = 4 + rng.Below(14);  // the size check fails
        } else if (rng.Chance(1, 8)) {
            size -= 1 + rng.Below(size - 12 < 12 ? size - 12 : 12);  // a position check fails
        }
        bytes[2] = static_cast<std::uint8_t>(size);
        bytes[3] = static_cast<std::uint8_t>(size >> 8);
        std::uint32_t used = static_cast<std::uint32_t>(bytes.size());
        if (rng.Chance(1, 10)) {
            used -= 1 + rng.Below(8);  // CheckedAt throws
        }
        std::memcpy(initial.data() + kBuffer, bytes.data(), bytes.size());
        auto run = [&](ReaderFn f) {
            return test::scene::Run(initial.data(), test::scene::RunOptions{}, [&] {
                test::scene::Put32(kMessage + 8, test::scene::SceneAt(kBuffer));
                test::scene::Put32(kMessage + 0xc, used);
                test::scene::Put32(kMessage + 0x10, used);
                test::ZeroStackBelow();
                return Address(f(test::scene::SceneAt(kMessage), nullptr,
                                 reinterpret_cast<VectorBase*>(test::scene::ScenePtr(kResult)))) -
                       test::scene::SceneAt(0);
            });
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, a.caught.threw ? 0 : 0xffffffffu, name, n)) {
            return;
        }
    }
}

// Wrong: the result's grow step changed.
VectorBase* __fastcall WrongEntryTexts(std::uint32_t message, void* edx, VectorBase* result) {
    reinterpret_cast<ReaderFn>(&Lobby_CLMMessage18_GetEntryTexts)(message, edx, result);
    ++result->grow;
    return result;
}

}  // namespace

S3RE_TEST(LobbyMessage18Lists_MatchOriginal) {
    Compare(ctx, Original_Lobby_CLMMessage18_GetSortedTexts, reinterpret_cast<ReaderFn>(&Lobby_CLMMessage18_GetSortedTexts), "GetSortedTexts",
            2000);
    Compare(ctx, Original_Lobby_CLMMessage18_GetEntryTexts, reinterpret_cast<ReaderFn>(&Lobby_CLMMessage18_GetEntryTexts), "GetEntryTexts", 2000);
    Compare(ctx, Original_Lobby_CLMMessage18_GetEntryIds, reinterpret_cast<ReaderFn>(&Lobby_CLMMessage18_GetEntryIds), "GetEntryIds", 2000);
}

S3RE_TEST(LobbyMessage18Lists_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_Lobby_CLMMessage18_GetEntryTexts, &WrongEntryTexts, "wrong", 300);
    S3RE_EXPECT(probe.failures() > 0);
    // The texts of the entries instead of the first list.
    test::Context probe2(ctx.name(), 1, /*quiet=*/true);
    Compare(probe2, Original_Lobby_CLMMessage18_GetSortedTexts, reinterpret_cast<ReaderFn>(&Lobby_CLMMessage18_GetEntryTexts), "wrong", 300);
    S3RE_EXPECT(probe2.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
