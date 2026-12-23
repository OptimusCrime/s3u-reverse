#pragma once

// The virtual functions of the Win32 and DirectX framework's classes, as the
// compiler calls them: the slots of the vtables in order
// (msvc6/vtable_tables.cpp lists every class's functions). Our structs keep
// their vtable pointer as a field, so a virtual call goes through one of
// these views: thread->Virtual().Step().

#include "game/class_types.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework { struct WaveFormat; }

namespace s3re::game::framework {

// Any object whose class has a virtual destructor in slot 0.
struct DestructorVirtuals {
    virtual std::uint32_t DeletingDestructor(std::uint32_t flags) = 0;  // +0x00 bit 0: free the memory too
};

// A standard exception (std::exception).
struct StdExceptionVirtuals : DestructorVirtuals {
    virtual const char* what() const = 0;  // +0x04
};

// Lobby::CUDPSession and LobbyClient::CLobbySession (slot 0 waits, so the
// destructor is in slot 1).
struct UdpSessionVirtuals {
    virtual std::uint32_t Wait(std::uint32_t timeout, std::uint32_t throwOnTimeout) = 0;  // +0x00
    virtual std::uint32_t DeletingDestructor(std::uint32_t flags) = 0;                    // +0x04
};

// An object of a class we only delete through its vtable.
inline DestructorVirtuals& DestructorOf(void* object) { return *static_cast<DestructorVirtuals*>(object); }
inline DestructorVirtuals& DestructorOf(std::uintptr_t object) { return *reinterpret_cast<DestructorVirtuals*>(object); }

}  // namespace s3re::game::framework
