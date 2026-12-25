#pragma once

// --ftp-dir DIR (S3RE_FTP_DIR): the lobby's FTP downloads (banner, patches)
// go to DIR instead of the game folder, and downloaded patches are never
// registered (ftp_redirect.cpp). The world's debug dumps d:\*.dmp
// (CGameData::DumpTableToFile 0x4ff6d0) go to DIR too.

#include <string>

namespace s3re::tooling {

// Installs the import-table wrappers when S3RE_FTP_DIR is set (called once
// when the DLL loads, after the hooks).
void InstallFtpRedirect();

// Whether d:\*.dmp is redirected, and the file a dump goes to.
bool RedirectsDumps();
std::string RedirectedDump(const std::string& name);

}  // namespace s3re::tooling
