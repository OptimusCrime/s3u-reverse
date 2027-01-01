// The texts of the framework's exceptions, which the error report shows when one reaches the top of a thread, and the
// exception for a missing file.

#include "game/framework/exceptions.h"
#include "game/framework/thread_layout.h"
#include "game/strings.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "game/call.h"
#include "msvc6/virtual_class.h"
#include "game/net/lobby_errors_layout.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

S3RE_METHOD(0x006121f0, framework::CFileNotFound::Describe);
S3RE_METHOD(0x00611db0, framework::CFileNotFound::CFileNotFound);

std::string framework::CException::Describe() const { return texts::kUnspecifiedExceptionAt.c_str() + message; }

std::string framework::CRunTimeError::Describe() const { return texts::kRunTimeErrorAt.c_str() + message; }

std::string framework::CProgrammingError::Describe() const { return texts::kProgrammingErrorAt.c_str() + message; }

std::string framework::CTimeout::Describe() const { return texts::kTimeoutAt.c_str() + message; }

std::string framework::CAppNotActiveException::Describe() const { return texts::kAppNotActiveAt.c_str() + message; }

std::string lobby::CDataError::Describe() const { return texts::kDataErrorAt.c_str() + message; }

std::string lobby::CSyncError::Describe() const { return texts::kSyncErrorAt.c_str() + message; }

std::string lobby::CReparseError::Describe() const { return texts::kReparseErrorAt.c_str() + message; }

std::string framework::COutOfMemory::Describe() const { return texts::kNotEnoughMemory.c_str(); }

// The error report's text for a missing file: "File <name> not found!".
std::string framework::CFileNotFound::Describe() const {
    return texts::kFileTextHead.c_str() + name + texts::kNotFound.c_str();
}

// Constructor of the exception thrown when a file can't be opened (keeps the file name for the report).
framework::CFileNotFound::CFileNotFound(const char* fileName) : CRunTimeError(texts::kEmpty.c_str()) {
    if (fileName != nullptr) {
        name = fileName;
    }
}

framework::CFileNotFound::~CFileNotFound() noexcept(false) = default;

}  // namespace s3re::game
