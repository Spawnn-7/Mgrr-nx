#include "mgr_dlc_install.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <unordered_set>
#include <vector>

#include <rex/cvar.h>
#include <rex/filesystem.h>
#include <rex/logging.h>
#include <rex/runtime.h>
#include <rex/string/utf8.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xam/content_manager.h>

REXCVAR_DEFINE_STRING(mgr_dlc_folder, "dlc", "MGR",
                      "Folder of Xbox 360 DLC packages next to the NRO/exe")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

namespace mgr::dlc {
namespace {

namespace fs = std::filesystem;

constexpr uint32_t kMgrTitleId = 0x4B4E080Au;
constexpr uint32_t kContentTypeMarketplace = 0x00000002u;

struct StfsMeta {
  uint32_t content_type = 0;
  uint32_t title_id = 0;
  std::string name;
};

uint32_t ReadBE32(const uint8_t* p) {
  return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
}

bool ReadStfsMeta(const fs::path& path, StfsMeta& out) {
  std::ifstream f(path, std::ios::binary);
  if (!f) return false;
  std::array<uint8_t, 0x511> buf{};
  f.read(reinterpret_cast<char*>(buf.data()), std::streamsize(buf.size()));
  if (f.gcount() < 0x364) return false;

  const bool magic_ok = std::memcmp(buf.data(), "LIVE", 4) == 0 ||
                        std::memcmp(buf.data(), "PIRS", 4) == 0 ||
                        std::memcmp(buf.data(), "CON ", 4) == 0;
  if (!magic_ok) return false;

  out.content_type = ReadBE32(buf.data() + 0x344);
  out.title_id = ReadBE32(buf.data() + 0x360);

  std::u16string u16;
  const std::streamsize got = f.gcount();
  for (std::streamsize i = 0x411; i + 1 < got && i < 0x511; i += 2) {
    const char16_t ch = char16_t((uint16_t(buf[size_t(i)]) << 8) | uint16_t(buf[size_t(i + 1)]));
    if (ch == 0) break;
    u16.push_back(ch);
  }
  out.name = u16.empty() ? rex::path_to_utf8(path.filename()) : rex::string::to_utf8(u16);
  return true;
}

std::string HexTitle(uint32_t title_id) {
  char buf[16];
  std::snprintf(buf, sizeof(buf), "%08X", title_id);
  return buf;
}

}  // namespace

void InstallPackages(rex::Runtime* runtime) {
  if (!runtime || !runtime->kernel_state() || !runtime->kernel_state()->content_manager()) {
    return;
  }
  auto* content_manager = runtime->kernel_state()->content_manager();
  uint32_t title_id = runtime->kernel_state()->title_id();
  if (title_id == 0) {
    title_id = kMgrTitleId;
  }

  std::error_code ec;
  fs::path dlc_folder = rex::to_path(REXCVAR_GET(mgr_dlc_folder));
  if (dlc_folder.is_relative()) {
    dlc_folder = rex::filesystem::GetExecutableFolder() / dlc_folder;
  }
  fs::create_directories(dlc_folder, ec);

  std::vector<fs::path> candidates;
  if (fs::is_directory(dlc_folder, ec)) {
    for (const auto& entry :
         fs::recursive_directory_iterator(dlc_folder, fs::directory_options::skip_permission_denied, ec)) {
      if (entry.is_regular_file(ec)) {
        candidates.push_back(entry.path());
      }
    }
  }
  std::sort(candidates.begin(), candidates.end());

  const fs::path user_root = content_manager->root_path();
  const fs::path legacy_dlc_dir = user_root / "0000000000000000" / HexTitle(title_id) / "00000002";
  if (!user_root.empty() && fs::is_directory(legacy_dlc_dir, ec)) {
    std::vector<fs::path> extra;
    for (const auto& entry :
         fs::directory_iterator(legacy_dlc_dir, fs::directory_options::skip_permission_denied, ec)) {
      if (entry.is_regular_file(ec) && entry.path().extension() != ".header") {
        extra.push_back(entry.path());
      }
    }
    std::sort(extra.begin(), extra.end());
    candidates.insert(candidates.end(), extra.begin(), extra.end());
  }

  if (candidates.empty()) {
    REXLOG_INFO("[mgr-dlc] No DLC packages found in {}", rex::path_to_utf8(dlc_folder));
    return;
  }

  std::unordered_set<std::string> seen_names;
  int registered = 0;
  int newly_installed = 0;
  int already_present = 0;

  for (const fs::path& path : candidates) {
    const std::string file_name = rex::path_to_utf8(path.filename());
    if (!seen_names.insert(file_name).second) {
      continue;
    }

    StfsMeta meta;
    if (!ReadStfsMeta(path, meta)) {
      continue;
    }
    if (meta.title_id != title_id) {
      REXLOG_WARN("[mgr-dlc] Skipping {} ({}): title ID {:08X} != {:08X}", file_name, meta.name,
                  meta.title_id, title_id);
      continue;
    }
    if (meta.content_type != kContentTypeMarketplace) {
      REXLOG_WARN("[mgr-dlc] Skipping {} ({}): content type {:X} is not DLC", file_name, meta.name,
                  meta.content_type);
      continue;
    }

    content_manager->RegisterPackageFile(file_name, path);
    ++registered;

    const fs::path header_path = user_root / "0000000000000000" / HexTitle(title_id) /
                                 "Headers" / "00000002" / rex::to_path(file_name + ".header");
    if (!user_root.empty() && fs::exists(header_path, ec)) {
      ++already_present;
      REXLOG_INFO("[mgr-dlc] Ready (in-place): {} ({})", meta.name, file_name);
      continue;
    }

    const auto result = content_manager->InstallContent(path, /*extract_files=*/false);
    if (result != 0) {
      REXLOG_ERROR("[mgr-dlc] Failed to write header for {} ({}): {:08X}", meta.name, file_name,
                   uint32_t(result));
      continue;
    }
    ++newly_installed;
    REXLOG_INFO("[mgr-dlc] Installed header + registered (in-place): {} ({})", meta.name, file_name);
  }

  REXLOG_INFO("[mgr-dlc] Summary: {} DLC(s) registered in-place ({} new header(s), {} existing)",
              registered, newly_installed, already_present);
}

}  // namespace mgr::dlc
