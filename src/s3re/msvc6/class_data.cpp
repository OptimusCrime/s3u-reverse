
#include "msvc6/class_data.h"

#include "game/framework/directx_input_layout.h"
#include "game/framework/directx_sound_layout.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/framework/local_player.h"
#include "game/framework/structured_exception.h"
#include "game/framework/thread_layout.h"
#include "game/logic/event_queue_overflow.h"
#include "game/net/lobby_errors_layout.h"
#include "game/net/socket_address.h"
#include "game/ui/controls_layout.h"
#include "game/ui/credits_text.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "msvc6/exception.h"
#include "thirdparty/paintlib_layout.h"

#include "msvc6/exception_data.h"
#include "msvc6/try_finally.h"

#include <type_traits>
#include <typeinfo>

namespace s3re::game {

// Throws the object at `object` (the caller's bytes: gone once the copy is thrown).
template <typename T>
[[noreturn]] static void Raise(void* object) {
    T& thrown = *static_cast<T*>(object);
    if constexpr (std::is_class_v<T>) {
        auto destroy = [&](bool) { thrown.~T(); };
        msvc6::FinallyGuard guard(destroy);
        throw T(thrown);
    } else {
        throw thrown;
    }
}

template <typename T>
static std::uintptr_t ThrowInfoOf(T*) {
    static constexpr msvc6::ThrowInfo kInfo{&Raise<T>};
    return reinterpret_cast<std::uintptr_t>(&kInfo);
}

std::uintptr_t ClassData_0x66a698() { return ThrowInfoOf<::s3re::game::framework::CDirectDrawException*>(nullptr); }
std::uintptr_t ClassData_0x66ed88() { return ThrowInfoOf<::s3re::game::CEventQueueOverflow*>(nullptr); }
std::uintptr_t ClassData_0x674f38() { return ThrowInfoOf<::s3re::game::framework::CTimeout*>(nullptr); }
std::uintptr_t ClassData_0x67aee8() { return ThrowInfoOf<::s3re::game::framework::CAppNotActiveException*>(nullptr); }
std::uintptr_t ClassData_0x67b828() { return ThrowInfoOf<::s3re::game::framework::CFileNotFound*>(nullptr); }
std::uintptr_t ClassData_0x67ef00() { return ThrowInfoOf<::s3re::msvc6::OutOfRange>(nullptr); }
std::uintptr_t ClassData_0x67ef78() { return ThrowInfoOf<::s3re::msvc6::LogicError>(nullptr); }
std::uintptr_t ClassData_0x680a10() { return ThrowInfoOf<::s3re::game::credits::CreditsError>(nullptr); }
std::uintptr_t ClassData_0x680e88() { return ThrowInfoOf<::s3re::thirdparty::CTextException>(nullptr); }
std::uintptr_t ClassData_0x681ac0() { return ThrowInfoOf<::s3re::game::framework::CDirectInputException*>(nullptr); }
std::uintptr_t ClassData_0x681e60() { return ThrowInfoOf<::s3re::game::framework::CDirectPlayException*>(nullptr); }
std::uintptr_t ClassData_0x682dc8() { return ThrowInfoOf<::s3re::game::framework::CDirectSoundException*>(nullptr); }
std::uintptr_t ClassData_0x682f58() { return ThrowInfoOf<::s3re::game::framework::COutOfMemory*>(nullptr); }
std::uintptr_t ClassData_0x682f68() { return ThrowInfoOf<::s3re::game::framework::CMMException*>(nullptr); }
std::uintptr_t ClassData_0x683540() { return ThrowInfoOf<::s3re::game::lobby::CLobbyClientError*>(nullptr); }
std::uintptr_t ClassData_0x689b98() { return ThrowInfoOf<::s3re::game::lobby::CSocketError*>(nullptr); }
std::uintptr_t ClassData_0x68bfd0() { return ThrowInfoOf<::s3re::game::lobby::CDataError*>(nullptr); }
std::uintptr_t ClassData_0x68c170() { return ThrowInfoOf<::s3re::game::lobby::CSyncError*>(nullptr); }
std::uintptr_t ClassData_0x68d148() { return ThrowInfoOf<::s3re::game::lobby::CReparseError*>(nullptr); }
std::uintptr_t ClassData_0x68e708() { return ThrowInfoOf<char>(nullptr); }
std::uintptr_t ClassData_0x68e718() { return ThrowInfoOf<int>(nullptr); }
std::uintptr_t ClassData_0x68e728() { return ThrowInfoOf<::s3re::game::framework::CException*>(nullptr); }
std::uintptr_t ClassData_0x68e880() { return ThrowInfoOf<::s3re::game::framework::CStructuredException>(nullptr); }
std::uintptr_t ClassData_0x68ea98() { return ThrowInfoOf<::s3re::game::framework::CHResult*>(nullptr); }
std::uintptr_t ClassData_0x68ec98() { return ThrowInfoOf<::s3re::game::framework::CMCIException*>(nullptr); }
std::uintptr_t ClassData_0x68edf0() { return ThrowInfoOf<::s3re::game::framework::CAssertmentFailed*>(nullptr); }
std::uintptr_t ClassData_0x690650() { return ThrowInfoOf<::s3re::msvc6::LengthError>(nullptr); }
std::uintptr_t ClassData_0x690750() { return ThrowInfoOf<::s3re::msvc6::NonRttiObject>(nullptr); }
std::uintptr_t ClassData_0x690770() { return ThrowInfoOf<::s3re::msvc6::BadTypeid>(nullptr); }
std::uintptr_t ClassData_0x6907b0() { return ThrowInfoOf<::s3re::msvc6::BadCast>(nullptr); }
std::uintptr_t ClassData_0x695b18() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::framework::CMessagedThread)); }
std::uintptr_t ClassData_0x695bd0() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::framework::CThread)); }
std::uintptr_t ClassData_0x695ce8() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::framework::CDirectInputException*)); }
std::uintptr_t ClassData_0x695e30() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::framework::CException*)); }
std::uintptr_t ClassData_0x695e78() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::framework::CDirectDrawException*)); }
std::uintptr_t ClassData_0x6968d8() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::framework::CHResult*)); }
std::uintptr_t ClassData_0x697510() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::framework::CDirectSoundException*)); }
std::uintptr_t ClassData_0x697540() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::framework::CDirectPlayException*)); }
std::uintptr_t ClassData_0x697570() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::lobby::CSocketError*)); }
std::uintptr_t ClassData_0x6976a0() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::ui::CScreenElement)); }
std::uintptr_t ClassData_0x697960() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::ui::CScreenGroup)); }
std::uintptr_t ClassData_0x697cb8() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::ui::CControl)); }
std::uintptr_t ClassData_0x697ce0() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::ui::CEditControl)); }
std::uintptr_t ClassData_0x697e48() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::CButton)); }
std::uintptr_t ClassData_0x697e60() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::ui::CImageButton)); }
std::uintptr_t ClassData_0x697eb0() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::ui::CTextButton)); }
std::uintptr_t ClassData_0x697fa8() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::ui::CStaticText)); }
std::uintptr_t ClassData_0x698210() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::ui::CStaticImage)); }
std::uintptr_t ClassData_0x698230() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::ui::CStaticFrame)); }
std::uintptr_t ClassData_0x698250() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::ui::CStaticColorIndexedFrame)); }
std::uintptr_t ClassData_0x698298() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::framework::CDirectDraw)); }
std::uintptr_t ClassData_0x6982c0() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::framework::CGameDrawer)); }
std::uintptr_t ClassData_0x6985a8() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::CDropdown)); }
std::uintptr_t ClassData_0x698750() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::CUpDown)); }
std::uintptr_t ClassData_0x6987f0() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::ui::CProgressBar)); }
std::uintptr_t ClassData_0x698dd0() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::framework::CAppNotActiveException*)); }
std::uintptr_t ClassData_0x698e98() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::framework::CTimeout*)); }
std::uintptr_t ClassData_0x699168() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::framework::CSimpleSurface)); }
std::uintptr_t ClassData_0x699190() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::framework::COffscreenSurface)); }
std::uintptr_t ClassData_0x6998d8() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::lobby::CLobbyClientError*)); }
std::uintptr_t ClassData_0x69a4b0() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::thirdparty::CTextException)); }
std::uintptr_t ClassData_0x69c3a0() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::framework::CAppNotActiveException**)); }
std::uintptr_t ClassData_0x69d010() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::framework::CPlayer)); }
std::uintptr_t ClassData_0x69d030() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::framework::CRemotePlayer)); }
std::uintptr_t ClassData_0x69d608() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::framework::CGameRemotePlayer)); }
std::uintptr_t ClassData_0x69f640() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::menus::CDrawer)); }
std::uintptr_t ClassData_0x69f908() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::framework::CFileNotFound*)); }
std::uintptr_t ClassData_0x7313f0() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::msvc6::Exception)); }
std::uintptr_t ClassData_0x7a1ce0() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::lobby::CAddress)); }
std::uintptr_t ClassData_0x7a1d00() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::lobby::SocketAddress)); }
std::uintptr_t ClassData_0x7a3380() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::lobby::CDataError*)); }
std::uintptr_t ClassData_0x7a33a8() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::lobby::CSyncError*)); }
std::uintptr_t ClassData_0x7a3cc8() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::lobby::CReparseError*)); }
std::uintptr_t ClassData_0x7a4320() { return reinterpret_cast<std::uintptr_t>(&typeid(unsigned int)); }
std::uintptr_t ClassData_0x7a4330() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::framework::CStructuredException)); }
std::uintptr_t ClassData_0x7a45a0() { return reinterpret_cast<std::uintptr_t>(&typeid(::s3re::game::framework::CMCIException*)); }

}  // namespace s3re::game
