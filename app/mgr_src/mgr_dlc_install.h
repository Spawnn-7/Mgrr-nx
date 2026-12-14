#pragma once

namespace rex {
class Runtime;
}

namespace mgr::dlc {

// Scans <exe_dir>/dlc (and any raw STFS packages in the content 00000002 folder)
// and registers every valid Metal Gear Rising: Revengeance (4B4E080A) DLC package
// for in-place read-only mounting, writing only its .header if not yet present.
void InstallPackages(rex::Runtime* runtime);

}  // namespace mgr::dlc
