#pragma once

// What the original's code does while an exception leaves a block (its EH
// states: destroying the locals built so far), written as
//
//     S3RE_TRY {
//         ...
//     } S3RE_FINALLY {
//         if (S3RE_UNWINDING) {   // an exception is leaving the block
//             ...
//         }
//     } S3RE_END;
//
// In the 32-bit build it is __try / __finally, whose frames and order the
// tests compare with the original's. In the 64-bit build it is standard C++
// (macOS has no __try): the second block is run by a guard object's
// destructor. Differences to keep in mind there: `return` leaves only the
// first block (use S3RE_LEAVE, never return / break / continue, to leave it),
// and an access violation passes without running the second block.

#include "common/word_size.h"

#if S3RE_64BIT()

namespace s3re::msvc6 {

template <typename Finally>
class FinallyGuard {
public:
    explicit FinallyGuard(Finally& finally) : finally_(finally) {}
    ~FinallyGuard() noexcept(false) { finally_(unwinding_); }
    FinallyGuard(const FinallyGuard&) = delete;
    FinallyGuard& operator=(const FinallyGuard&) = delete;
    void Completed() { unwinding_ = false; }

private:
    Finally& finally_;
    bool unwinding_ = true;
};

template <typename Body, typename Finally>
void TryFinally(Body body, Finally finally) {
    FinallyGuard<Finally> guard(finally);
    body();
    guard.Completed();
}

}  // namespace s3re::msvc6

#define S3RE_TRY ::s3re::msvc6::TryFinally([&]() -> void
#define S3RE_FINALLY , [&]([[maybe_unused]] const bool s3re_unwinding) -> void
#define S3RE_END )
#define S3RE_UNWINDING s3re_unwinding
#define S3RE_LEAVE return

#else

#include <excpt.h>  // AbnormalTermination

#define S3RE_TRY __try
#define S3RE_FINALLY __finally
#define S3RE_END
#define S3RE_UNWINDING AbnormalTermination()
#define S3RE_LEAVE __leave

#endif
