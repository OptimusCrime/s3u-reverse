#pragma once

#include <filesystem>

namespace s3re::portable {

// The page of the game's help to open instead of `page`. Its links were written for Windows, where capitals don't
// matter; where they do, that is a copy of the manual and the tips, among the temporary files, with all names in small letters.
std::filesystem::path HelpPage(const std::filesystem::path& page);

}  // namespace s3re::portable
