#include "common/word_size.h"
#include "game/framework/exceptions.h"
#include "msvc6/catch_match.h"
#include "msvc6/exception_data.h"
#include "msvc6/exception_record.h"

#include <cstring>

#if S3RE_64BIT()
#include "game/framework/directx_input_layout.h"
#include "game/framework/directx_sound_layout.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "game/net/lobby_errors_layout.h"
#include "game/ui/credits_text.h"
#include "game/vtables.h"
#include "thirdparty/paintlib_layout.h"

#include <type_traits>
#include <typeinfo>
#else

#if !S3RE_64BIT()
#include <windows.h>
#endif

#endif

namespace s3re::msvc6 {

#if S3RE_64BIT()

namespace {

using game::framework::CException;

// Rethrown as what every catch here takes: the pointer to the base class.
[[noreturn]] void RaisePointer(void* object) {
    throw static_cast<CException*>(*static_cast<void**>(object));
}
constexpr ThrowInfo kRaisePointer{&RaisePointer};

// A catch clause's class: is the object one, and its base of that class.
struct CaughtClass {
    const std::type_info* pointerType;
    CException* (*match)(CException* object);
};
template <typename Class>
constexpr CaughtClass Caught() {
    static_assert(std::is_convertible_v<Class*, CException*>);  // what `catch (CException*)` takes
    return {&typeid(Class*), [](CException* object) -> CException* { return dynamic_cast<Class*>(object); }};
}

const CaughtClass kCaughtClasses[] = {
    Caught<CException>(),
    Caught<game::framework::CHResult>(),
    Caught<game::framework::CFileNotFound>(),
    Caught<game::framework::CTimeout>(),
    Caught<game::framework::CMCIException>(),
    Caught<game::framework::CAppNotActiveException>(),
    Caught<game::framework::CDirectDrawException>(),
    Caught<game::framework::CDirectInputException>(),
    Caught<game::framework::CDirectPlayException>(),
    Caught<game::framework::CDirectSoundException>(),
    Caught<game::lobby::CSocketError>(),
    Caught<game::lobby::CLobbyClientError>(),
    Caught<game::lobby::CDataError>(),
    Caught<game::lobby::CSyncError>(),
    Caught<game::lobby::CReparseError>(),
};

}  // namespace

ThrownException CurrentException() {
    ThrownException thrown;
    try {
        throw;
    } catch (CException* pointer) {
        thrown.pointer = pointer;
    } catch (thirdparty::CTextException& text) {
        thrown.text = &text;
    } catch (game::credits::CreditsError& credits) {
        thrown.credits = &credits;
    } catch (...) {
    }
    return thrown;
}

CatchMatch MatchPointerCatch(Thrown thrown, const rtti::TypeDescriptor* descriptor, const char* /*decoratedName*/) {
    const std::type_info& type = *reinterpret_cast<const std::type_info*>(descriptor);
    if (type == typeid(thirdparty::CTextException)) {
        CatchMatch match;
        match.matched = thrown->text != nullptr;
        return match;
    }
    for (const CaughtClass& caught : kCaughtClasses) {
        if (type == *caught.pointerType) {
            CException* const object = thrown->pointer != nullptr ? caught.match(thrown->pointer) : nullptr;
            return {object != nullptr, object, thrown->pointer, &kRaisePointer};
        }
    }
    // A clause for a class that isn't in the table: a mistake here.
    std::terminate();
}

void DeleteCaughtException(CException* object) {
    delete object;
}

bool SaveForRethrow(Thrown /*thrown*/, SavedException* out) {
    out->exception = std::current_exception();
    out->saved = true;
    return true;
}

void Rethrow(SavedException* saved) {
    std::rethrow_exception(saved->exception);
}

#else

namespace {

constexpr DWORD kCxxExceptionCode = 0xe06d7363;
constexpr ULONG_PTR kCxxMagic = 0x19930520;

static_assert(sizeof(EXCEPTION_RECORD) == kExceptionRecordBytes);
EXCEPTION_RECORD& RecordOf(SavedException* saved) {
    return *static_cast<EXCEPTION_RECORD*>(static_cast<void*>(saved->record));
}

// A game C++ exception's parameters: the thrown object and its throw info.
void* ThrownObject(const EXCEPTION_RECORD* record) {
    return ExceptionPointer<void>(record->ExceptionInformation[1]);
}
const ThrowInfo* ThrowInfoOf(const EXCEPTION_RECORD* record) {
    return ExceptionPointer<const ThrowInfo>(record->ExceptionInformation[2]);
}

bool IsType(const rtti::TypeDescriptor* type, const rtti::TypeDescriptor* descriptor, const char* name) {
    if (type == descriptor) {
        return true;
    }
    return std::strcmp(type->name, name) == 0;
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

CatchMatch MatchPointerCatch(Thrown record, const rtti::TypeDescriptor* descriptor, const char* decoratedName) {
    if (record->ExceptionCode != kCxxExceptionCode || record->NumberParameters < kCxxParameterCount ||
        record->ExceptionInformation[0] != kCxxMagic || record->ExceptionInformation[2] == 0) {
        return {};
    }
    const ThrowInfo* const info = ThrowInfoOf(record);
    const std::uintptr_t imageBase = ThrowImageBase(record->ExceptionInformation);
    const CatchableTypeArray* types = info->catchable.At(imageBase);
    for (std::int32_t i = 0; i < types->count; ++i) {
        const CatchableType* const type = types->types[i].At(imageBase);
        if (IsType(type->type.At(imageBase), descriptor, decoratedName)) {
            void* const thrown = *static_cast<void**>(ThrownObject(record));
            return {true, AdjustedPointer(thrown, type), thrown, info};
        }
    }
    return {};
}

void DeleteCaughtException(game::framework::CException* object) {
    delete object;
}

bool SaveForRethrow(Thrown record, SavedException* out) {
    RecordOf(out) = *record;
    out->saved = false;
    if (record->ExceptionCode == kCxxExceptionCode && record->NumberParameters >= kCxxParameterCount &&
        record->ExceptionInformation[0] == kCxxMagic && record->ExceptionInformation[2] != 0) {
        const std::uintptr_t imageBase = ThrowImageBase(record->ExceptionInformation);
        const CatchableTypeArray* types = ThrowInfoOf(record)->catchable.At(imageBase);
        if (types == nullptr || types->count < 1) {
            return false;
        }
        const std::int32_t size = types->types[0].At(imageBase)->size;
        if (size < 0 || static_cast<std::size_t>(size) > kRethrowObjectBytes) {
            return false;
        }
        std::memcpy(out->object, ThrownObject(record),
                    static_cast<std::size_t>(size));
        RecordOf(out).ExceptionInformation[1] = ExceptionParameterOf(out->object);
    }
    out->saved = true;
    return true;
}

void Rethrow(SavedException* saved) {
    const EXCEPTION_RECORD& r = RecordOf(saved);
    RaiseException(r.ExceptionCode, r.ExceptionFlags & EXCEPTION_NONCONTINUABLE, r.NumberParameters,
                   r.NumberParameters != 0 ? r.ExceptionInformation : nullptr);
    // A continuable exception whose handler continued: nothing to go back
    // to (the original's rethrow never returns either).
    for (;;) {
        RaiseException(r.ExceptionCode, EXCEPTION_NONCONTINUABLE, r.NumberParameters,
                       r.NumberParameters != 0 ? r.ExceptionInformation : nullptr);
    }
}

#endif

}  // namespace s3re::msvc6
