#include "common/word_size.h"
#include "game/framework/exceptions.h"
#include "msvc6/catch_match.h"
#include "msvc6/exception_data.h"
#include "msvc6/exception_record.h"
#include "msvc6/rtti.h"

#include <algorithm>
#include <cstring>
#include <iterator>
#include <type_traits>

#include "game/framework/directx_input_layout.h"
#include "game/framework/directx_sound_layout.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "game/net/lobby_errors_layout.h"
#include "game/ui/credits_text.h"
#include "game/vtables.h"
#include "thirdparty/paintlib_layout.h"

namespace s3re::msvc6 {

namespace {

using game::framework::CException;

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
    const std::type_info& type = rtti::TypeInfoOf(descriptor);
    if (type == typeid(thirdparty::CTextException)) {
        CatchMatch match;
        match.matched = thrown->text != nullptr;
        return match;
    }
    for (const CaughtClass& caught : kCaughtClasses) {
        if (type == *caught.pointerType) {
            CException* const object = thrown->pointer != nullptr ? caught.match(thrown->pointer) : nullptr;
            return {object != nullptr, object, thrown->pointer, game::throw_info::kCExceptionPointer};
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

}  // namespace s3re::msvc6
