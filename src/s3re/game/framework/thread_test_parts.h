// For the tests of constructors and destructors of classes derived from
// DirectX::CGameThread: the base classes are real C++ classes, so their
// constructors and destructors run (they have their own tests), and the
// functions below them are the ones to stub.
#pragma once

#if S3RE_WITH_TESTS

#include "game/framework/thread_layout.h"

#include <cstdint>

namespace s3re::game::framework::thread_parts {

constexpr std::uintptr_t kEventConstruct = 0x0060c510;    // CEvent::CEvent
constexpr std::uintptr_t kEventCreate = 0x0060c530;       // CEvent::Create (4 arguments)
constexpr std::uintptr_t kSectionConstruct = 0x0060d650;  // CCriticalSection::CCriticalSection
constexpr std::uintptr_t kSectionDestroy = 0x0060d660;    // CCriticalSection::~CCriticalSection
constexpr std::uintptr_t kHandleClose = 0x0060bf20;       // CWin32Handle::Close

// A thread that never ran and has nothing to delete: ~CGameThread and its
// bases then only call CWin32Handle::Close.
inline void MakeEmpty(CGameThread* thread) {
    thread->state = 0;
    thread->bag = nullptr;
    thread->event = nullptr;
    thread->section = nullptr;
    thread->com_count = 0;
}

}  // namespace s3re::game::framework::thread_parts

#endif  // S3RE_WITH_TESTS
