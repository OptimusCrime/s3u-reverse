#include "game/framework/exceptions.h"
#include "msvc6/catch_match.h"
#include "msvc6/exception_data.h"
#include "msvc6/exception_record.h"

#include <cstring>

namespace s3re::msvc6 {

namespace {

constexpr DWORD kCxxExceptionCode = 0xe06d7363;
constexpr ULONG_PTR kCxxMagic = 0x19930520;

// A game C++ exception's parameters: the thrown object and its throw info.
void* ThrownObject(const EXCEPTION_RECORD* record) {
    return ExceptionPointer<void>(record->ExceptionInformation[1]);
}
const ThrowInfo* ThrowInfoOf(const EXCEPTION_RECORD* record) {
    return ExceptionPointer<const ThrowInfo>(record->ExceptionInformation[2]);
}

bool IsType(const CatchableType* type, const rtti::TypeDescriptor* descriptor, const char* name) {
    if (type->type == descriptor) {
        return true;
    }
    return std::strcmp(type->type->name, name) == 0;
}

// The thrown pointer as the clause's type.
game::framework::CException* AdjustedPointer(void* thrown, const CatchableType* type) {
    if (thrown == nullptr) {
        return nullptr;
    }
    auto* const object = static_cast<std::uint8_t*>(thrown);
    std::uint8_t* adjusted = object + type->where.mdisp;
    if (type->where.pdisp >= 0) {
        adjusted += rtti::VirtualBaseOffset(object, type->where);
    }
    return static_cast<game::framework::CException*>(static_cast<void*>(adjusted));
}

}  // namespace

CatchMatch MatchPointerCatch(const EXCEPTION_RECORD* record, const rtti::TypeDescriptor* descriptor, const char* decoratedName) {
    if (record->ExceptionCode != kCxxExceptionCode || record->NumberParameters < 3 ||
        record->ExceptionInformation[0] != kCxxMagic || record->ExceptionInformation[2] == 0) {
        return {};
    }
    const ThrowInfo* const info = ThrowInfoOf(record);
    const CatchableTypeArray* types = info->catchable;
    for (std::int32_t i = 0; i < types->count; ++i) {
        if (IsType(types->types[i], descriptor, decoratedName)) {
            void* const thrown = *static_cast<void**>(ThrownObject(record));
            return {true, AdjustedPointer(thrown, types->types[i]), thrown, info};
        }
    }
    return {};
}

void DeleteCaughtException(game::framework::CException* object) {
    delete object;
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
        out->record.ExceptionInformation[1] = ExceptionParameterOf(out->object);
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
