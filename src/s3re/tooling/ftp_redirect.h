#pragma once

// --ftp-dir DIR (S3RE_FTP_DIR): the lobby's FTP downloads (banner, patches)
// go to DIR instead of the game folder, and downloaded patches are never
// registered (ftp_redirect.cpp).

namespace s3re::tooling {

// Installs the import-table wrappers when S3RE_FTP_DIR is set (called once
// when the DLL loads, after the hooks).
void InstallFtpRedirect();

}  // namespace s3re::tooling
