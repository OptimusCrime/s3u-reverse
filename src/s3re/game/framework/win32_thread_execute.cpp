// Win32::CThread::Execute (0x0060e2d0, Win32\Classes.cpp): the body of every framework thread. What its start, its main
// loop or its end throw is caught here and reported through HandleUnhandledException (win32_unhandled.cpp). The
// original also caught Windows' own exceptions (a crash) as a CStructuredException; ours has none.
// This file is compiled with /EHa on Windows (CMakeLists.txt).

#include "game/debug_log.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "registration.h"

#include <cstdint>
#include <exception>

namespace s3re::game {

namespace {

// CThread::state (+0x18) values.
constexpr std::uint32_t kStateStarting = 5;
constexpr std::uint32_t kStateNotStartedBit = 1;  // set by the constructor, cleared after OnStart
constexpr std::uint32_t kStateRunningBit = 2;     // set after OnStart
constexpr std::uint32_t kStateEnded = 0x12;

constexpr std::uint32_t kExitCodeAfterException = 0xFFFFFFFFu;  // -1

}  // namespace

S3RE_METHOD(0x0060e2d0, framework::CThread::Execute);

// Purpose: Runs a framework thread: its start (OnStart), its main loop
// (Main) and its end (OnExit), and reports an exception any of them lets
// through to the thread's HandleUnhandledException. Returns the thread's
// exit code (Main's result, or -1 after an exception).
std::uint32_t framework::CThread::Execute() {
    try {
        state = kStateStarting;
        OnStart();
        state = (state & ~kStateNotStartedBit) | kStateRunningBit;
        const std::uint32_t result = Main();
        OnExit();
        state = kStateEnded;
        return result;
    } catch (framework::CException* exception) {
        HandleUnhandledException(framework::kUnhandledException, exception);
    } catch (const std::exception& exception) {
        DebugLog(texts::kStlExceptionOccurred, exception.what());
        HandleUnhandledException(framework::kUnhandledUnknown, nullptr);
    } catch (unsigned int) {
        HandleUnhandledException(framework::kUnhandledOutOfMemory, nullptr);
    } catch (...) {
        HandleUnhandledException(framework::kUnhandledUnknown, nullptr);
    }
    state = kStateEnded;
    return kExitCodeAfterException;
}

}  // namespace s3re::game
