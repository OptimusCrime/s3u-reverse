#pragma once

#include <string>

namespace s3re::portable {

// For the program started by its icon (platform/application.h), before anything else: goes to
// the game's folder, which the user chooses at the first start, and takes the user's formats.
// `program` becomes the name the log and the settings are written next to. False: the user
// chose no folder, and the program ends. Does nothing for a program started otherwise.
bool StartApplication(std::string* program);

// Tells the user why the game doesn't start, when nobody would see the error output.
void ShowStartError(const std::string& text);

}  // namespace s3re::portable
