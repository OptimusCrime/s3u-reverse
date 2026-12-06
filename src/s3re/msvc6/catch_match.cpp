#include "msvc6/catch_match.h"

#include <cstring>

namespace s3re::msvc6 {

namespace {

constexpr DWORD kCxxExceptionCode = 0xe06d7363;
constexpr ULONG_PTR kCxxMagic = 0x19930520;

#pragma pack(push, 4)
struct CatchableType {
    std::uint32_t properties;
    const std::uint8_t* type;  // TypeDescriptor: vtable, spare, then the decorated name
    std::int32_t mdisp, pdisp, vdisp;
    std::int32_t size;
    void* copy;
};
struct CatchableTypeArray {
    std::int32_t count;
    const CatchableType* types[1];
};
struct ThrowInfo {
    std::uint32_t attributes;
    void* unwind;
    void* forward_compat;
    const CatchableTypeArray* catchable;
};
#pragma pack(pop)

bool IsType(const CatchableType* type, std::uintptr_t descriptor, const char* name) {
    if (reinterpret_cast<std::uintptr_t>(type->type) == descriptor) {
        return true;
    }
    return std::strcmp(reinterpret_cast<const char*>(type->type + 8), name) == 0;
}

void* AdjustedPointer(const EXCEPTION_RECORD* record, const CatchableType* type) {
    auto* thrown = *reinterpret_cast<std::uint8_t**>(record->ExceptionInformation[1]);
    if (thrown == nullptr) {
        return nullptr;
    }
    std::uint8_t* adjusted = thrown + type->mdisp;
    if (type->pdisp >= 0) {
        const auto* vbtable = *reinterpret_cast<std::uint8_t* const*>(thrown + type->pdisp);
        adjusted += *reinterpret_cast<const std::int32_t*>(vbtable + type->vdisp) + type->pdisp;
    }
    return adjusted;
}

}  // namespace

CatchMatch MatchPointerCatch(const EXCEPTION_RECORD* record, std::uintptr_t descriptor, const char* decoratedName) {
    if (record->ExceptionCode != kCxxExceptionCode || record->NumberParameters < 3 ||
        record->ExceptionInformation[0] != kCxxMagic || record->ExceptionInformation[2] == 0) {
        return {};
    }
    const auto* info = reinterpret_cast<const ThrowInfo*>(record->ExceptionInformation[2]);
    const CatchableTypeArray* types = info->catchable;
    for (std::int32_t i = 0; i < types->count; ++i) {
        if (IsType(types->types[i], descriptor, decoratedName)) {
            return {true, AdjustedPointer(record, types->types[i])};
        }
    }
    return {};
}

void DeleteCaughtException(void* object) {
    if (object == nullptr) {
        return;
    }
    using DeleteFn = void*(__fastcall*)(void* self, void* edx, std::uint32_t flags);
    const auto* vtable = *static_cast<void* const* const*>(object);
    reinterpret_cast<DeleteFn>(vtable[0])(object, nullptr, 1);
}

bool SaveForRethrow(const EXCEPTION_POINTERS* info, SavedException* out) {
    const EXCEPTION_RECORD* const record = info->ExceptionRecord;
    out->record = *record;
    out->saved = false;
    if (record->ExceptionCode == kCxxExceptionCode && record->NumberParameters >= 3 &&
        record->ExceptionInformation[0] == kCxxMagic && record->ExceptionInformation[2] != 0) {
        const auto* info2 = reinterpret_cast<const ThrowInfo*>(record->ExceptionInformation[2]);
        const CatchableTypeArray* types = info2->catchable;
        if (types == nullptr || types->count < 1) {
            return false;
        }
        const std::int32_t size = types->types[0]->size;
        if (size < 0 || static_cast<std::size_t>(size) > kRethrowObjectBytes) {
            return false;
        }
        std::memcpy(out->object, reinterpret_cast<const void*>(record->ExceptionInformation[1]),
                    static_cast<std::size_t>(size));
        out->record.ExceptionInformation[1] = reinterpret_cast<ULONG_PTR>(out->object);
    }
    out->saved = true;
    return true;
}

void Rethrow(SavedException* saved) {
    const EXCEPTION_RECORD& r = saved->record;
    RaiseException(r.ExceptionCode, r.ExceptionFlags & EXCEPTION_NONCONTINUABLE, r.NumberParameters,
                   r.NumberParameters != 0 ? r.ExceptionInformation : nullptr);
    // A continuable exception whose handler continued: nothing to go back
    // to (the original's rethrow never returns either).
    for (;;) {
        RaiseException(r.ExceptionCode, EXCEPTION_NONCONTINUABLE, r.NumberParameters,
                       r.NumberParameters != 0 ? r.ExceptionInformation : nullptr);
    }
}

}  // namespace s3re::msvc6
