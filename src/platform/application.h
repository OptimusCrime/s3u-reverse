#pragma once

// The program as an application the user starts by its icon (macOS: "Settlers 3.app",
// tools/mac_app.py). Then nobody told it the game's folder, the user's language or where to
// write, and nobody reads its error output. Only macOS has one so far (application_mac.cpp,
// folder_dialog_sdl.cpp).

#include <string>

namespace s3re::platform {

// Whether the program runs as one, not as a plain file (as in the checks).
bool IsApplication();
// The folder for its log and settings, in UTF-8 and with a "/" at the end; empty: none to be had.
std::string ApplicationData();
// The user's formats of dates and numbers for the C++ library, which reads them from LANG.
void TakeUserFormats();
// Lets the user choose a folder; empty: none chosen.
std::string ChooseFolder(const std::string& title);

}  // namespace s3re::platform
