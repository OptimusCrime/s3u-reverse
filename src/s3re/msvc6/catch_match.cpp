#include "game/framework/virtuals.h"
#include "msvc6/catch_match.h"
#include "msvc6/exception_data.h"

#include <cstring>

namespace s3re::msvc6 {

namespace {

constexpr DWORD kCxxExceptionCode = 0xe06d7363;
constexpr ULONG_PTR kCxxMagic = 0x19930520;

// A game C++ exception's parameters: the thrown object and its throw info.
void* ThrownObject(const EXCEPTION_RECORD* record) {
    return reinterpret_cast<void*>(record->ExceptionInformation[1]);
}
const ThrowInfo* ThrowInfoOf(const EXCEPTION_RECORD* record) {
    return reinterpret_cast<const ThrowInfo*>(record->ExceptionInformation[2]);
}

bool IsType(const CatchableType* type, std::uintptr_t descriptor, const char* name) {
    if (reinterpret_cast<std::uintptr_t>(type->type) == descriptor) {
        return true;
    }
    return std::strcmp(type->type->name, name) == 0;
}

void* AdjustedPointer(const EXCEPTION_RECORD* record, const CatchableType* type) {
    auto* thrown = *static_cast<std::uint8_t**>(ThrownObject(record));
    if (thrown == nullptr) {
        return nullptr;
    }
    std::uint8_t* adjusted = thrown + type->where.mdisp;
    if (type->where.pdisp >= 0) {
        const auto* vbtable = *reinterpret_cast<std::uint8_t* const*>(thrown + type->where.pdisp);
        adjusted += *reinterpret_cast<const std::int32_t*>(vbtable + type->where.vdisp) + type->where.pdisp;
    }
    return adjusted;
}

}  // namespace

CatchMatch MatchPointerCatch(const EXCEPTION_RECORD* record, std::uintptr_t descriptor, const char* decoratedName) {
    if (record->ExceptionCode != kCxxExceptionCode || record->NumberParameters < 3 ||
        record->ExceptionInformation[0] != kCxxMagic || record->ExceptionInformation[2] == 0) {
        return {};
    }
    const CatchableTypeArray* types = ThrowInfoOf(record)->catchable;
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
    game::framework::DestructorOf(object).DeletingDestructor(1);
}

bool SaveForRethrow(const EXCEPTION_POINTERS* info, SavedException* out) {
    const EXCEPTION_RECORD* const record = info->ExceptionRecord;
    out->record = *record;
    out->saved = false;
    if (record->ExceptionCode == kCxxExceptionCode && record->NumberParameters >= 3 &&
        record->ExceptionInformation[0] == kCxxMagic && record->ExceptionInformation[2] != 0) {
        const CatchableTypeArray* types = ThrowInfoOf(record)->catchable;
        if (types == nullptr || types->count < 1) {
            return false;
        }
        const std::int32_t size = types->types[0]->size;
        if (size < 0 || static_cast<std::size_t>(size) > kRethrowObjectBytes) {
            return false;
        }
        std::memcpy(out->object, ThrownObject(record),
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
