#pragma once

namespace s3re::portable {

// A function of our "wininet.dll" (download_library.cpp); null: none of its.
void* DownloadFunction(const char* name);

}  // namespace s3re::portable
