#pragma once

#include <string>
#include <utility>
#include <vector>

namespace s3re::portable {

// The program's own options for players; the rest of the command line is the game's:
//   --network-relay HOST[:PORT]   play network games through this relay ("none": without the stored one)
//   --network-relay-key TEXT      the word this relay asks for
// Also as "--network-relay=HOST". They are taken out of `arguments`, because the game finds its switches anywhere in
// the line, and added to `variables`, the environment variables that say the same. Returns what is wrong, or nothing.
std::string TakeLaunchOptions(std::vector<std::string>* arguments,
                              std::vector<std::pair<std::string, std::string>>* variables);

}  // namespace s3re::portable
