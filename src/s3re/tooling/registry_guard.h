#pragma once

// --registry-guard (S3RE_REGISTRY_GUARD=1): the game never changes the
// registry: its writes are refused and logged (registry_guard.cpp).

namespace s3re::tooling {

// Installs the import-table wrappers when S3RE_REGISTRY_GUARD is 1 (called
// once when the DLL loads, after the hooks and the FTP redirect).
void InstallRegistryGuard();

}  // namespace s3re::tooling
