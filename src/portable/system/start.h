#pragma once

// What the program's start (portable/program.cpp) and the checks' tooling tell the
// functions of system/program.h.

#include <string>

namespace s3re::portable {

// ProgramCommandLine's answer (program.cpp).
void SetCommandLine(int count, char** arguments);
// What EndProgram calls before the program ends (program.cpp).
void SetExitHandler(void (*handler)());
// Where S3.EXE is: the file the game takes for its own (libraries.cpp).
void SetGameFile(const std::string& path);
// For unattended runs: OpenForUser opens nothing from now on ("file not found") (program.cpp).
void KeepDocumentsClosed();

}  // namespace s3re::portable
