#pragma once

namespace s3re::portable {

// "s3re --settings [Name=value ...]": shows the settings the game itself has no menu for (Windows' players change
// them with SETUPS3.EXE), or changes some of them. True: that was asked for, and the program ends with `code`.
bool SettingsCommand(int count, char** arguments, int* code);

}  // namespace s3re::portable
