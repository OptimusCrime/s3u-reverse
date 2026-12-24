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
#include "watcom/value_vectors.h"
#include "watcom/vector_lifetime.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
// The destructors pushed on the unwind stack here.
namespace s3re::watcom {
struct VectorBase;
std::uint32_t __fastcall StringVectorDestructor_409d50(s3re::watcom::VectorBase* self, void*);  // 0x409d50
std::uint32_t __fastcall VectorDestructor_44caa0(s3re::watcom::VectorBase* self, void*);  // 0x44caa0
}  // namespace s3re::watcom

namespace s3re::watcom {
struct VectorBase;
std::uint32_t __fastcall StringVectorDestructor_44c980(s3re::watcom::VectorBase* self, void*);  // 0x44c980
std::uint32_t __fastcall StringVectorDestructor_5df310(s3re::watcom::VectorBase* self, void*);  // 0x5df310
}  // namespace s3re::watcom

namespace s3re::watcom {
::s3re::watcom::VectorBase* __fastcall VectorConstructor_414510(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/vectors_values.cpp
std::uint32_t __fastcall StringVector_InsertAt(::s3re::watcom::PtrVector* self, void*, std::int32_t index,
                                               const ::s3re::msvc6::String* value);  // watcom/string_vector.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_4993f0(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/vectors_values.cpp
void* __fastcall LobbyStringVector_Assign_44cf10(::s3re::watcom::VectorBase* self, void*,
                                                         const s3re::watcom::VectorBase* from);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall StringVectorDestructor_5df310(::s3re::watcom::VectorBase* self,
                                                       void*);  // watcom/string_vector.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_457ea0(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/vectors_values.cpp
::s3re::watcom::VectorBase* __fastcall StringVector_CopyConstruct(
    ::s3re::watcom::VectorBase* self, void*, const ::s3re::watcom::VectorBase* from);  // watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_40a280(::s3re::watcom::VectorBase* self,
                                                       void*);  // watcom/string_vector.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_466110(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/vectors_values.cpp
std::uint32_t __fastcall WordVectorInsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                            const void* value);  // watcom/vector_insert.cpp
::s3re::watcom::VectorBase* __fastcall VectorCopy_5f3e40(
    ::s3re::watcom::VectorBase* self, void*, const ::s3re::watcom::VectorBase* from);  // watcom/vectors_values.cpp
std::uint32_t __fastcall VectorDestructor_44caa0(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/vectors_values.cpp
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

constexpr std::uintptr_t kSortedStringsAssign = 0x0044cf10;     // operator=
S3RE_CODE_CONSTANT std::uintptr_t kSortedStringsDestroy = S3RE_CODE(0x005df310, StringVectorDestructor_5df310);    // ~WCValSortedVector<String>
S3RE_CODE_CONSTANT std::uintptr_t kSortedStringsUnwind = S3RE_CODE(0x0044c980, StringVectorDestructor_44c980);     // the EH map's destructor
constexpr std::uintptr_t kStringsInsertAt = 0x004148a0;         // WC...Vector<String>::insertAt(index, &value)
constexpr std::uintptr_t kStringsCopy = 0x00409c40;             // its copy constructor
S3RE_CODE_CONSTANT std::uintptr_t kStringsUnwind = S3RE_CODE(0x00409d50, StringVectorDestructor_409d50);           // the EH map's destructor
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
                  S3RE_CALL(kThrowDataError, Lobby_ThrowDataError), line});
}

void AssertPosition(StringRecipe fileRecipe, StringRecipe conditionRecipe, std::int32_t line) {
    AssertFailed({texts::kLobbyFile.c_str(), fileRecipe, texts::kPosBelowSize.c_str(), conditionRecipe,
                  S3RE_CALL(kThrowDataError, Lobby_ThrowDataError), line});
}

// The text `text` into `s` through a default-constructed string T
// (assigned from the text through two temporaries unless it is null), T
// destroyed inline (erase + _Tidy(true)).
void ReadTextThroughTemporary(Cleanups& c, String* s, const char* text) {
    String t{};
    std::uint8_t allocator = 0;
    t.Default(&allocator);
    c.Push(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), &t);
    if (text != nullptr) {
        AssignThroughTemporaries(c, &t, text, FirstTemp::FromText);
    }
    c.Retarget(S3RE_CALL(kStringDestroy, msvc6::String_Destroy));
    s->AssignSubstr(&t, 0, Npos());
    c.Retarget(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree));
    t.Erase(0, Npos());
    c.Pop();
    t.Tidy(1);
}

// The text `text` into `s` through string(text, -1), destroyed.
void ReadTextFromChars(Cleanups& c, String* s, const char* text) {
    String u{};
    u.FromChars(text, 0xFFFFFFFFu);
    c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &u);
    s->AssignSubstr(&u, 0, Npos());
    c.Pop();
    u.Destroy();
}

// The local string S: _Tidy(false) with the allocator byte the original
// reads from an uninitialized byte of its frame.
void StartLocalString(Cleanups& c, String* s, const std::uint8_t* allocator) {
    s->allocator = *allocator;
    s->Tidy(0);
    c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), s);
}

// The first list skipped (GetEntryTexts / GetEntryIds): each text read into
// S after ASSERT(pos < GetSize ()). Returns the offset after it.
std::uint32_t SkipFirstList(Cleanups& c, s3re::game::framework::CLMGeneric* message, String* s, std::int32_t line) {
    std::uint32_t offset = kFirstText;
    for (std::uint32_t count = MessageDword(message, kCountOffset);
         count != 0; --count) {
        if (!(static_cast<std::int32_t>(offset) < static_cast<std::int32_t>(MessageSize(message)))) {
            AssertPosition(kDefaultTemps, kDefaultTemps, line);
        }
        ReadTextThroughTemporary(c, s, MessageText(message, offset));
        offset += s->len + 1;
    }
    return offset;
}

bool BeyondEnd(s3re::game::framework::CLMGeneric* message, std::uint32_t offset) {
    return !(static_cast<std::int32_t>(offset) < static_cast<std::int32_t>(MessageSize(message)));
}

}  // namespace

// The bodies behind the frame thunks (lobby_frames.h): the original's frame
// F = return address slot - 0xbc / 0xec / 0xf0; the local vector and S at
// their places there (the vector and string copies take allocator bytes
// from their addresses), S's allocator byte read where the original reads
// it.
#pragma pack(push, 1)
struct SortedTextsFrame {
    std::uint8_t unk00[0x13];
    std::uint8_t textAllocator;  // +0x13
    std::uint8_t unk14[0x20];
    String text;                 // +0x34 S
    std::uint8_t unk44[0x10];
    VectorBase list;             // +0x54
};
struct EntryTextsFrame {
    std::uint8_t unk00[0x15];
    std::uint8_t textAllocator;  // +0x15
    std::uint8_t unk16[0x3e];
    String text;                 // +0x54 S
    std::uint8_t unk64[0x60];
    VectorBase list;             // +0xc4
};
struct EntryIdsFrame {
    std::uint8_t unk00[0x17];
    std::uint8_t textAllocator;  // +0x17
    std::uint8_t unk18[0x40];
    String text;                 // +0x58 S
    std::uint8_t unk68[0x60];
    VectorBase list;             // +0xc8
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || (offsetof(SortedTextsFrame, text) == 0x34 && offsetof(SortedTextsFrame, list) == 0x54));
static_assert(sizeof(void*) != 4 || (offsetof(EntryTextsFrame, text) == 0x54 && offsetof(EntryTextsFrame, list) == 0xc4));
static_assert(sizeof(void*) != 4 || (offsetof(EntryIdsFrame, text) == 0x58 && offsetof(EntryIdsFrame, list) == 0xc8));

// The stack argument of each: the hidden result.
struct ReaderArgs {
    VectorBase* result;
};

VectorBase* __fastcall GetSortedTextsBody(s3re::game::framework::CLMGeneric* message, SortedTextsFrame* frame,
                                          const ReaderArgs* args);
VectorBase* __fastcall GetEntryTextsBody(s3re::game::framework::CLMGeneric* message, EntryTextsFrame* frame,
                                         const ReaderArgs* args);
VectorBase* __fastcall GetEntryIdsBody(s3re::game::framework::CLMGeneric* message, EntryIdsFrame* frame,
                                       const ReaderArgs* args);

#ifdef _WIN64
VectorBase* __fastcall Lobby_CLMMessage18_GetSortedTexts(s3re::game::framework::CLMGeneric* message, void*,
                                                         VectorBase* result) {
    return RunInFrame(&GetSortedTextsBody, message, ReaderArgs{result});
}
VectorBase* __fastcall Lobby_CLMMessage18_GetEntryTexts(s3re::game::framework::CLMGeneric* message, void*,
                                                        VectorBase* result) {
    return RunInFrame(&GetEntryTextsBody, message, ReaderArgs{result});
}
VectorBase* __fastcall Lobby_CLMMessage18_GetEntryIds(s3re::game::framework::CLMGeneric* message, void*,
                                                      VectorBase* result) {
    return RunInFrame(&GetEntryIdsBody, message, ReaderArgs{result});
}
#else
__declspec(naked) VectorBase* __fastcall Lobby_CLMMessage18_GetSortedTexts(s3re::game::framework::CLMGeneric* /*message*/,
                                                                         void* /*edx*/, VectorBase* /*result*/)
    S3RE_FRAME_THUNK(GetSortedTextsBody, 0xbc, 4)
__declspec(naked) VectorBase* __fastcall Lobby_CLMMessage18_GetEntryTexts(s3re::game::framework::CLMGeneric* /*message*/,
                                                                        void* /*edx*/, VectorBase* /*result*/)
    S3RE_FRAME_THUNK(GetEntryTextsBody, 0xec, 4)
__declspec(naked) VectorBase* __fastcall Lobby_CLMMessage18_GetEntryIds(s3re::game::framework::CLMGeneric* /*message*/,
                                                                      void* /*edx*/, VectorBase* /*result*/)
    S3RE_FRAME_THUNK(GetEntryIdsBody, 0xf0, 4)
#endif  // _WIN64

using ReaderFn = decltype(&Lobby_CLMMessage18_GetSortedTexts);

S3RE_HOOK_NAKED(0x005e8640, Lobby_CLMMessage18_GetSortedTexts, ReaderFn, Original_Lobby_CLMMessage18_GetSortedTexts,
                Lobby_CLMMessage18_GetSortedTexts);
S3RE_HOOK_NAKED(0x005e8a40, Lobby_CLMMessage18_GetEntryTexts, ReaderFn, Original_Lobby_CLMMessage18_GetEntryTexts,
                Lobby_CLMMessage18_GetEntryTexts);
S3RE_HOOK_NAKED(0x005e9220, Lobby_CLMMessage18_GetEntryIds, ReaderFn, Original_Lobby_CLMMessage18_GetEntryIds,
                Lobby_CLMMessage18_GetEntryIds);

// Purpose: reads the first text list of the index server's logon answer,
// sorted (the session keeps it at +0x84).
VectorBase* __fastcall GetSortedTextsBody(s3re::game::framework::CLMGeneric* message, SortedTextsFrame* frame,
                                       const ReaderArgs* args) {
    VectorBase* const result = args->result;
    VectorBase& list = frame->list;
    String& s = frame->text;
    Cleanups c;
    volatile std::uint32_t resultConstructed = 0;
    Guarded(c, [&] {
        watcom::ConstructVectorOf<watcom::WCValSortedVector<msvc6::String>>(&list, kListCapacity, kListGrow);
        c.PushIf(S3RE_CALL(kSortedStringsUnwind, watcom::StringVectorDestructor_44c980), result, &resultConstructed);
        c.Push(S3RE_CALL(kSortedStringsUnwind, watcom::StringVectorDestructor_44c980), &list);
        StartLocalString(c, &s, &frame->textAllocator);
        if (MessageSize(message) <= kHeaderBytes) {
            AssertSizeAboveHeader(kTidyTemps, kSortedSizeLine);
        }
        std::uint32_t offset = kFirstText;
        for (std::uint32_t count = MessageDword(message, kCountOffset);
             count != 0; --count) {
            ReadTextThroughTemporary(c, &s, MessageText(message, offset));
            std::uint32_t index = 0;
            offset += s.len + 1;
            if (list.length > 0) {
                list.Find(&s, kFindPosition, &index);
            }
            S3RE_CALL(kStringsInsertAt, watcom::StringVector_InsertAt)(&list, nullptr, static_cast<std::int32_t>(index), &s);
        }
        watcom::ConstructVectorOf<watcom::WCValSortedVector<msvc6::String>>(result, 0, 0);
        c.Push(S3RE_CALL(kSortedStringsDestroy, watcom::StringVectorDestructor_5df310), result);
        S3RE_CALL(kSortedStringsAssign, watcom::LobbyStringVector_Assign_44cf10)(result, nullptr, &list);
        c.Pop();
        resultConstructed = 1;
        c.Pop();
        s.Destroy();
        c.Pop();
        watcom::DestroyVectorOf<watcom::WCValSortedVector<msvc6::String>>(&list);
    });
    return result;
}

// Purpose: reads the texts of the entries (text and dword) of the index
// server's logon answer (the session keeps them at +0xa0).
VectorBase* __fastcall GetEntryTextsBody(s3re::game::framework::CLMGeneric* message, EntryTextsFrame* frame,
                                      const ReaderArgs* args) {
    VectorBase* const result = args->result;
    VectorBase& list = frame->list;
    String& s = frame->text;
    Cleanups c;
    volatile std::uint32_t resultConstructed = 0;
    Guarded(c, [&] {
        watcom::ConstructVectorOf<watcom::WCValOrderedVector<msvc6::String>>(&list, kListCapacity, kListGrow);
        c.PushIf(S3RE_CALL(kStringsUnwind, watcom::StringVectorDestructor_409d50), result, &resultConstructed);
        c.Push(S3RE_CALL(kStringsUnwind, watcom::StringVectorDestructor_409d50), &list);
        StartLocalString(c, &s, &frame->textAllocator);
        if (MessageSize(message) <= kHeaderBytes) {
            AssertSizeAboveHeader(kDefaultTemps, kTextsSizeLine);
        }
        std::uint32_t offset = SkipFirstList(c, message, &s, kTextsSkipLine);
        if (BeyondEnd(message, offset)) {
            AssertPosition(kDefaultTemps, kDefaultTemps, kTextsCountLine);
        }
        std::uint32_t count = MessageDword(message, offset);
        offset += 4;
        for (; count != 0; --count) {
            if (BeyondEnd(message, offset)) {
                AssertPosition(kFromChars, kFromChars, kTextsEntryLine);
            }
            ReadTextFromChars(c, &s, MessageText(message, offset));
            offset += s.len + 5;  // the text, its zero and the entry's dword
            S3RE_CALL(kStringsInsertAt, watcom::StringVector_InsertAt)(&list, nullptr, static_cast<std::int32_t>(list.length), &s);
        }
        S3RE_CALL(kStringsCopy, watcom::StringVector_CopyConstruct)(result, nullptr, &list);
        resultConstructed = 1;
        c.Pop();
        s.Destroy();
        c.Pop();
        watcom::DestroyVectorOf<watcom::WCValOrderedVector<msvc6::String>>(&list);
    });
    return result;
}

// Purpose: reads the dwords of the entries (text and dword) of the index
// server's logon answer (the session keeps them at +0xbc).
VectorBase* __fastcall GetEntryIdsBody(s3re::game::framework::CLMGeneric* message, EntryIdsFrame* frame,
                                    const ReaderArgs* args) {
    VectorBase* const result = args->result;
    VectorBase& list = frame->list;
    String& s = frame->text;
    Cleanups c;
    volatile std::uint32_t resultConstructed = 0;
    Guarded(c, [&] {
        watcom::ConstructVectorOf<watcom::WCValOrderedVector<unsigned>>(&list, kListCapacity, kListGrow);
        c.PushIf(S3RE_CALL(kIdsDestroy, watcom::VectorDestructor_44caa0), result, &resultConstructed);
        c.Push(S3RE_CALL(kIdsDestroy, watcom::VectorDestructor_44caa0), &list);
        StartLocalString(c, &s, &frame->textAllocator);
        if (MessageSize(message) <= kHeaderBytes) {
            AssertSizeAboveHeader(kDefaultTemps, kIdsSizeLine);
        }
        std::uint32_t offset = SkipFirstList(c, message, &s, kIdsSkipLine);
        if (BeyondEnd(message, offset)) {
            AssertPosition(kDefaultTemps, kDefaultTemps, kIdsCountLine);
        }
        std::uint32_t count = MessageDword(message, offset);
        offset += 4;
        for (; count != 0; --count) {
            if (BeyondEnd(message, offset)) {
                AssertPosition(kDefaultTemps, kFromChars, kIdsEntryLine);
            }
            ReadTextFromChars(c, &s, MessageText(message, offset));
            offset += s.len + 1;
            if (BeyondEnd(message, offset)) {
                AssertPosition(kFromChars, kFromChars, kIdsValueLine);
            }
            std::uint32_t value = MessageDword(message, offset);
            watcom::IntVectorOf(&list)->InsertAt(list.length, &value);
            offset += 4;
        }
        S3RE_CALL(kIdsCopy, watcom::VectorCopy_5f3e40)(result, nullptr, &list);
        resultConstructed = 1;
        c.Pop();
        s.Destroy();
        c.Pop();
        S3RE_CALL(kIdsDestroy, watcom::VectorDestructor_44caa0)(&list, nullptr);
    });
    return result;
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
                return Address(f(reinterpret_cast<framework::CLMGeneric*>(test::scene::ScenePtr(kMessage)), nullptr,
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
VectorBase* __fastcall WrongEntryTexts(s3re::game::framework::CLMGeneric* message, void* edx, VectorBase* result) {
    Lobby_CLMMessage18_GetEntryTexts(message, edx, result);
    ++result->grow;
    return result;
}

}  // namespace

S3RE_TEST(LobbyMessage18Lists_MatchOriginal) {
    Compare(ctx, Original_Lobby_CLMMessage18_GetSortedTexts, &Lobby_CLMMessage18_GetSortedTexts, "GetSortedTexts",
            2000);
    Compare(ctx, Original_Lobby_CLMMessage18_GetEntryTexts, &Lobby_CLMMessage18_GetEntryTexts, "GetEntryTexts", 2000);
    Compare(ctx, Original_Lobby_CLMMessage18_GetEntryIds, &Lobby_CLMMessage18_GetEntryIds, "GetEntryIds", 2000);
}

S3RE_TEST(LobbyMessage18Lists_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_Lobby_CLMMessage18_GetEntryTexts, &WrongEntryTexts, "wrong", 300);
    S3RE_EXPECT(probe.failures() > 0);
    // The texts of the entries instead of the first list.
    test::Context probe2(ctx.name(), 1, /*quiet=*/true);
    Compare(probe2, Original_Lobby_CLMMessage18_GetSortedTexts, &Lobby_CLMMessage18_GetEntryTexts, "wrong", 300);
    S3RE_EXPECT(probe2.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
