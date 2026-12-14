// Metal Gear Rising: Revengeance (Xbox 360): application entry point, stage 1 (PC, the SDK's emulated Xenos GPU).
//
// The project is still named "sa2" for the generated files (tools/codegen.ps1 and generated/rexglue.cmake use that
// prefix); the app class below is the only code of this port so far. Game-specific hooks (Direct3D, hot functions)
// come after the first boot, each with its evidence.

#include "generated/default/sa2_init.h"

#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <functional>
#include <chrono>
#include <fstream>
#include <sstream>
#include <thread>
#include <optional>
#include <stdexcept>
#include <vector>

#include <imgui.h>

#include "sa2_pgo.h"
#include "renut_engine/gpu/sa2_renut_pacing.h"

#include <rex/cvar.h>
#include <rex/filesystem.h>
#include <rex/logging.h>
#include <rex/perf/counter.h>
#include <rex/rex_app.h>
#include <rex/runtime.h>
#include <rex/ui/imgui_dialog.h>
#include <rex/ui/imgui_drawer.h>
#include <rex/ui/keybinds.h>
#include <rex/ui/switch_apm.h>
#include <rex/input/input_system.h>
#include <rex/system/xthread.h>

#if REX_PLATFORM_SWITCH
extern "C" void RexSwitchAudioSetMenuMute(bool muted);
extern "C" void RexSwitchInputSetMenuBlocked(bool blocked);
#endif

#include "mgr_missing_functions.h"
#include "mgr_dlc_install.h"

#if defined(MGR_NATIVE_RENDERER) || defined(MGR_RENUT_RENDERER)
#include "cpu/sa2_enhancements.h"
#include "me/sa2_render_mode.h"
#endif

REXCVAR_DEFINE_BOOL(mgr_shared_input, true, "MGR input",
                    "Route all controllers to player 1 for MGR's single signed-in profile")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_BOOL(mgr_official_max_clocks, true, "MGR",
                    "Request Nintendo official max heavy-game clocks via Horizon APM (user Horizon OC / sys-clk always overrides)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_BOOL(mgr_system_core, true, "MGR",
                    "Reserve Switch core 3 for audio and background compiles when 4 cores are granted by a forwarder")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

#if defined(MGR_RENUT_RENDERER)
#include "renut_engine/gpu/banjo_renut_select.h"
#include "renut_engine/gpu/overlay/app_integration.h"
#include "renut_engine/gpu/banjo_renut_capture.h"
#include "sa2_capture.h"
#endif

#if defined(MGR_NATIVE_RENDERER)
#include "cpu/sa2_enhancements.h"
#include "me/me_native_system.h"
#include "sa2_capture.h"
#include "me/me_startup_prewarm.h"
#include <imgui.h>

REXCVAR_DECLARE(bool, mgr_native_reuse_scratch);
REXCVAR_DECLARE(bool, mgr_wwise_native_dsp);
REXCVAR_DEFINE_BOOL(mgr_startup_prewarm, true, "MGR cache",
                    "Show graphics preparation progress and finish prewarming before starting the game")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

namespace {
class MgrPrewarmDialog final : public rex::ui::ImGuiDialog {
 public:
  explicit MgrPrewarmDialog(rex::ui::ImGuiDrawer* drawer) : ImGuiDialog(drawer) {}
  void OnDraw(ImGuiIO& io) override {
    const auto progress = me::native::startup::Read();
    const double now = ImGui::GetTime();
    if (started_ < 0) started_ = now;
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.025f, 0.045f, 0.065f, 1));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
    ImGui::Begin("##mgr-prewarm", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                 ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoInputs);
    const float width = io.DisplaySize.x * 0.76f;
    ImGui::SetCursorPos(ImVec2(io.DisplaySize.x * 0.12f, io.DisplaySize.y * 0.34f));
    ImGui::BeginGroup();
    ImGui::TextColored(ImVec4(0.2f, 0.85f, 0.95f, 1), "METAL GEAR RISING: REVENGEANCE");
    ImGui::Spacing();
    ImGui::TextUnformatted("PREPARING GRAPHICS");
    ImGui::Spacing();
    if (progress.total) {
      ImGui::Text("Pipelines: %u / %u", progress.visited, progress.total);
      ImGui::ProgressBar(float(progress.visited) / float(progress.total), ImVec2(width, 22));
    } else {
      ImGui::TextUnformatted(progress.finished ? "No pipelines to prepare." : "Loading graphics cache...");
    }
    ImGui::Spacing();
    ImGui::TextUnformatted("The first launch may take longer. Please wait.");
    ImGui::Text("Elapsed: %.0f s", now - started_);
    if (progress.finished) {
      if (progress.failed || progress.missing) {
        ImGui::TextUnformatted("Some entries could not be prepared. Continuing to game...");
      } else {
        ImGui::TextUnformatted("Ready. Starting game...");
      }
    }
    ImGui::EndGroup();
    ImGui::End();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
  }
 private:
  double started_ = -1;
};
}  // namespace
#endif

#if defined(MGR_RENUT_RENDERER) && !defined(MGR_NATIVE_RENDERER) && REX_PLATFORM_SWITCH
// mgr-nx-deko (2026-10-22): the startup preparation of the deko3d build. Before the guest starts, every game shader is
// loaded and those the DKSH cache next to the NRO lacks are compiled (renut::gpu::PrewarmShaders), behind this screen,
// so no draw compiles a shader while playing.
#include <atomic>
#include <imgui.h>
#include <rex/ui/imgui_dialog.h>

REXCVAR_DEFINE_BOOL(mgr_startup_prewarm, true, "MGR cache",
                    "Show the shader preparation screen and load or compile every game shader before the game starts")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

namespace {
struct ShaderPrewarmState {
  std::atomic<uint32_t> done{0}, total{0}, compiled{0}, failed{0};
  std::atomic<bool> finished{false};
};
ShaderPrewarmState g_shader_prewarm;

class MgrShaderPrewarmDialog final : public rex::ui::ImGuiDialog {
 public:
  explicit MgrShaderPrewarmDialog(rex::ui::ImGuiDrawer* drawer) : ImGuiDialog(drawer) {}
  void OnDraw(ImGuiIO& io) override {
    const uint32_t done = g_shader_prewarm.done.load(), total = g_shader_prewarm.total.load();
    const uint32_t compiled = g_shader_prewarm.compiled.load(), failed = g_shader_prewarm.failed.load();
    const bool finished = g_shader_prewarm.finished.load();
    const double now = ImGui::GetTime();
    if (started_ < 0) started_ = now;
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.025f, 0.045f, 0.065f, 1));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
    ImGui::Begin("##mgr-shader-prewarm", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                 ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoInputs);
    const float width = io.DisplaySize.x * 0.76f;
    ImGui::SetCursorPos(ImVec2(io.DisplaySize.x * 0.12f, io.DisplaySize.y * 0.34f));
    ImGui::BeginGroup();
    ImGui::TextColored(ImVec4(0.2f, 0.85f, 0.95f, 1), "METAL GEAR RISING: REVENGEANCE");
    ImGui::Spacing();
    ImGui::TextUnformatted("PREPARING SHADERS");
    ImGui::Spacing();
    if (total) {
      ImGui::Text("Shaders: %u / %u   (compiled now: %u)", done, total, compiled);
      ImGui::ProgressBar(float(done) / float(total), ImVec2(width, 22));
    } else {
      ImGui::TextUnformatted("Loading shader cache...");
    }
    ImGui::Spacing();
    ImGui::TextUnformatted("The first launch may take longer. Please wait.");
    ImGui::Text("Elapsed: %.0f s", now - started_);
    if (finished)
      ImGui::TextUnformatted(failed ? "Some shaders could not be prepared. Starting game..." : "Ready. Starting game...");
    ImGui::EndGroup();
    ImGui::End();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
  }

 private:
  double started_ = -1;
};

bool SaveQuickMenuSettingsToToml(std::string& status_out) {
  auto folder = rex::filesystem::GetExecutableFolder();
  if (folder.empty()) {
    status_out = "Save failed: executable folder unavailable.";
    return false;
  }
  const auto path = folder / "mgr.toml";
  std::vector<std::string> lines;
  if (std::filesystem::exists(path)) {
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
      if (!line.empty() && line.back() == '\r') line.pop_back();
      lines.push_back(std::move(line));
    }
  }
  const int fps_raw = rex::cvar::Query<int32_t>("mgr_fps_limit");
  const int fps = (fps_raw == 30) ? 30 : 60;
  const int hh = rex::cvar::Query<int32_t>("sa2_render_height_handheld");
  const int dk = rex::cvar::Query<int32_t>("sa2_render_height_docked");
  const bool fsr_hh = rex::cvar::Query<bool>("mgr_fsr_handheld");
  const bool fsr_dk = rex::cvar::Query<bool>("mgr_fsr_docked");
  const bool blade_boost = rex::cvar::Query<bool>("mgr_dev_blade_cpu_boost");

  struct Kv {
    const char* key;
    std::string value;
    bool written = false;
  };
  Kv updates[] = {
      {"mgr_fps_limit", std::to_string(fps)},
      {"sa2_render_height_handheld", std::to_string(hh)},
      {"sa2_render_height_docked", std::to_string(dk)},
      {"mgr_fsr_handheld", fsr_hh ? "true" : "false"},
      {"mgr_fsr_docked", fsr_dk ? "true" : "false"},
      {"mgr_dev_blade_cpu_boost", blade_boost ? "true" : "false"},
      {"input_xbox_layout", "true"},
  };
  for (auto& line : lines) {
    for (auto& kv : updates) {
      const size_t klen = std::strlen(kv.key);
      if (line.size() >= klen && line.compare(0, klen, kv.key) == 0) {
        size_t pos = klen;
        while (pos < line.size() && (line[pos] == ' ' || line[pos] == '\t')) ++pos;
        if (pos < line.size() && line[pos] == '=') {
          line = std::string(kv.key) + " = " + kv.value;
          kv.written = true;
          break;
        }
      }
    }
  }
  // Insert any missing top-level keys before the first [section] header so TOML parsing stays global.
  size_t insert_at = lines.size();
  for (size_t i = 0; i < lines.size(); ++i) {
    size_t p = 0;
    while (p < lines[i].size() && (lines[i][p] == ' ' || lines[i][p] == '\t')) ++p;
    if (p < lines[i].size() && lines[i][p] == '[') {
      insert_at = i;
      break;
    }
  }
  std::vector<std::string> extra;
  for (const auto& kv : updates) {
    if (!kv.written) extra.push_back(std::string(kv.key) + " = " + kv.value);
  }
  if (!extra.empty()) {
    lines.insert(lines.begin() + ptrdiff_t(insert_at), extra.begin(), extra.end());
  }
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  if (!out) {
    status_out = "Save failed: cannot write mgr.toml.";
    return false;
  }
  for (size_t i = 0; i < lines.size(); ++i) {
    out << lines[i] << '\n';
  }
  out.flush();
  status_out = out.good() ? "Saved to mgr.toml." : "Save failed while writing.";
  return out.good();
}

class MgrQuickMenuDialog final : public rex::ui::ImGuiDialog {
 public:
  MgrQuickMenuDialog(rex::ui::ImGuiDrawer* drawer, std::function<void()> on_close)
      : ImGuiDialog(drawer), on_close_(std::move(on_close)) {}

  void OnDraw(ImGuiIO& io) override {
    const bool docked = sa2::render::Docked();
    const int fps_raw = rex::cvar::Query<int32_t>("mgr_fps_limit");
    const int fps = (fps_raw == 30) ? 30 : 60;
    const int hh = rex::cvar::Query<int32_t>("sa2_render_height_handheld");
    const int dk = rex::cvar::Query<int32_t>("sa2_render_height_docked");
    const bool fsr_hh = rex::cvar::Query<bool>("mgr_fsr_handheld");
    const bool fsr_dk = rex::cvar::Query<bool>("mgr_fsr_docked");
    const bool blade_boost = rex::cvar::Query<bool>("mgr_dev_blade_cpu_boost");

    const ImVec2 win_size(std::min(820.0f, io.DisplaySize.x * 0.92f), 0.0f);
    ImGui::SetNextWindowSize(win_size, ImGuiCond_Always);
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always,
                            ImVec2(0.5f, 0.5f));

    // Blue v0.4 theme.
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.04f, 0.08f, 0.14f, 0.96f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.18f, 0.56f, 0.92f, 0.92f));
    ImGui::PushStyleColor(ImGuiCol_TitleBg, ImVec4(0.06f, 0.22f, 0.44f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive, ImVec4(0.08f, 0.28f, 0.56f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(0.16f, 0.42f, 0.72f, 0.65f));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.10f, 0.19f, 0.30f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.16f, 0.32f, 0.50f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.20f, 0.44f, 0.72f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.10f, 0.20f, 0.34f, 1.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 10.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 2.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(24, 20));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(12, 14));

    ImGui::Begin("Mgrr-nx v0.4   [L + R + +]", nullptr,
                 ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize);

    ImGui::TextColored(ImVec4(0.40f, 0.84f, 1.0f, 1.0f), "Mode: %s (auto-detected)",
                       docked ? "DOCKED (TV)" : "HANDHELD");
    ImGui::Separator();

    auto draw_choice = [](const char* label, bool selected, float w) -> bool {
      if (selected) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.12f, 0.52f, 0.92f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.22f, 0.64f, 1.0f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.10f, 0.44f, 0.80f, 1.0f));
      }
      const bool clicked = ImGui::Button(label, ImVec2(w, 42.0f));
      if (selected) ImGui::PopStyleColor(3);
      return clicked;
    };

    // 1. Frame Rate Cap (strictly 30 / 60 - RTSS-style pacer)
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Frame Rate Cap:");
    ImGui::SameLine(190.0f);
    if (draw_choice("30 FPS", fps == 30, 145.0f)) {
      rex::cvar::SetFlagByName("mgr_fps_limit", "30");
    }
    ImGui::SameLine();
    if (draw_choice("60 FPS", fps == 60, 145.0f)) {
      rex::cvar::SetFlagByName("mgr_fps_limit", "60");
    }

    // 2. Handheld Presets: 540p -> 720p FSR | 720p | 900p | 1080p
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Handheld:");
    ImGui::SameLine(190.0f);
    if (draw_choice("540p -> 720p FSR##hh", fsr_hh, 195.0f)) {
      rex::cvar::SetFlagByName("mgr_fsr_handheld", "true");
      rex::cvar::SetFlagByName("sa2_render_height_handheld", "540");
    }
    ImGui::SameLine();
    if (draw_choice("720p##hh", !fsr_hh && hh == 720, 95.0f)) {
      rex::cvar::SetFlagByName("mgr_fsr_handheld", "false");
      rex::cvar::SetFlagByName("sa2_render_height_handheld", "720");
    }
    ImGui::SameLine();
    if (draw_choice("900p##hh", !fsr_hh && hh == 900, 95.0f)) {
      rex::cvar::SetFlagByName("mgr_fsr_handheld", "false");
      rex::cvar::SetFlagByName("sa2_render_height_handheld", "900");
    }
    ImGui::SameLine();
    if (draw_choice("1080p##hh", !fsr_hh && hh == 1080, 105.0f)) {
      rex::cvar::SetFlagByName("mgr_fsr_handheld", "false");
      rex::cvar::SetFlagByName("sa2_render_height_handheld", "1080");
    }

    // 3. Docked Presets: 720p Native | 720p -> 1080p FSR | 1080p Native
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Docked (TV):");
    ImGui::SameLine(190.0f);
    if (draw_choice("720p Native##dk", !fsr_dk && dk == 720, 145.0f)) {
      rex::cvar::SetFlagByName("mgr_fsr_docked", "false");
      rex::cvar::SetFlagByName("sa2_render_height_docked", "720");
    }
    ImGui::SameLine();
    if (draw_choice("720p -> 1080p FSR##dk", fsr_dk, 210.0f)) {
      rex::cvar::SetFlagByName("mgr_fsr_docked", "true");
      rex::cvar::SetFlagByName("sa2_render_height_docked", "720");
    }
    ImGui::SameLine();
    if (draw_choice("1080p Native##dk", !fsr_dk && dk == 1080, 145.0f)) {
      rex::cvar::SetFlagByName("mgr_fsr_docked", "false");
      rex::cvar::SetFlagByName("sa2_render_height_docked", "1080");
    }

    ImGui::Separator();
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Blade Boost (HH):");
    ImGui::SameLine(190.0f);
    if (draw_choice("OFF##bb", !blade_boost, 130.0f)) {
      rex::cvar::SetFlagByName("mgr_dev_blade_cpu_boost", "false");
      RexSwitchSetBladeCpuBoost(false);
    }
    ImGui::SameLine();
    if (draw_choice("1785 MHz##bb", blade_boost, 165.0f)) {
      rex::cvar::SetFlagByName("mgr_dev_blade_cpu_boost", "true");
    }

    ImGui::Separator();
    if (ImGui::Button("Save to mgr.toml", ImVec2(220.0f, 44.0f))) {
      SaveQuickMenuSettingsToToml(save_status_);
    }
    ImGui::SameLine();
    bool want_close = ImGui::Button("Close", ImVec2(140.0f, 44.0f));
    if (!save_status_.empty()) {
      ImGui::SameLine();
      ImGui::TextColored(ImVec4(0.45f, 0.88f, 1.0f, 1.0f), "%s", save_status_.c_str());
    }
    ImGui::TextDisabled("D-Pad: Move   |   A: Select   |   B or L+R++: Close   |   L3+R3: Perf HUD");
    if (ImGui::IsKeyPressed(ImGuiKey_GamepadFaceDown, false) || ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
      want_close = true;
    }
    ImGui::End();
    ImGui::PopStyleVar(5);
    ImGui::PopStyleColor(9);

    if (want_close && !close_pending_ && on_close_) {
      close_pending_ = true;
      on_close_();
    }
  }

 private:
  std::function<void()> on_close_;
  std::string save_status_;
  bool close_pending_ = false;
};

class MgrStartupHintDialog final : public rex::ui::ImGuiDialog {
 public:
  MgrStartupHintDialog(rex::ui::ImGuiDrawer* drawer, std::function<void()> on_expired)
      : ImGuiDialog(drawer), on_expired_(std::move(on_expired)) {}

  void OnDraw(ImGuiIO& io) override {
    const double now = ImGui::GetTime();
    if (started_ < 0.0) started_ = now;
    const double elapsed = now - started_;
    constexpr double kHoldSec = 4.0;
    constexpr double kFadeSec = 2.0;
    if (elapsed >= kHoldSec + kFadeSec) {
      if (!expired_ && on_expired_) {
        expired_ = true;
        on_expired_();
      }
      return;
    }
    float alpha = 1.0f;
    if (elapsed > kHoldSec) {
      alpha = float(1.0 - (elapsed - kHoldSec) / kFadeSec);
    }

    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.88f), ImGuiCond_Always,
                            ImVec2(0.5f, 0.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.5f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 10));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.04f, 0.09f, 0.17f, 0.90f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.24f, 0.64f, 1.0f, 0.92f));

    ImGui::Begin("##mgr-startup-hint", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoFocusOnAppearing |
                     ImGuiWindowFlags_AlwaysAutoResize);
    ImGui::TextColored(ImVec4(0.45f, 0.85f, 1.0f, 1.0f), "Mgrr-nx v0.4");
    ImGui::SameLine();
    ImGui::TextUnformatted("  |   Press  L + R + +  for Menu   |   L3 + R3: Perf HUD");
    ImGui::End();

    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(4);
  }

 private:
  std::function<void()> on_expired_;
  double started_ = -1.0;
  bool expired_ = false;
};

class MgrPerfOverlayDialog final : public rex::ui::ImGuiDialog {
 public:
  explicit MgrPerfOverlayDialog(rex::ui::ImGuiDrawer* drawer) : ImGuiDialog(drawer) {}

  void OnDraw(ImGuiIO& /*io*/) override {
    const double now = ImGui::GetTime();
    if (last_clock_poll_ < 0.0 || (now - last_clock_poll_) >= 1.0) {
      last_clock_poll_ = now;
      clocks_ok_ = RexSwitchReadLiveClocks(&cpu_mhz_, &gpu_mhz_, &emc_mhz_);
    }
    const bool docked = sa2::render::Docked();
    const int fps_raw = rex::cvar::Query<int32_t>("mgr_fps_limit");
    const int cap = (fps_raw == 30) ? 30 : 60;
    const bool fsr = docked ? rex::cvar::Query<bool>("mgr_fsr_docked") : rex::cvar::Query<bool>("mgr_fsr_handheld");
    const int h = docked ? rex::cvar::Query<int32_t>("sa2_render_height_docked")
                         : rex::cvar::Query<int32_t>("sa2_render_height_handheld");
    const auto m = sa2::renut::GetPacingMetrics();

    char res_buf[48];
    if (fsr) {
      std::snprintf(res_buf, sizeof(res_buf), docked ? "720p->1080p FSR" : "540p->720p FSR");
    } else {
      std::snprintf(res_buf, sizeof(res_buf), "%dp", h);
    }

    ImGui::SetNextWindowPos(ImVec2(14.0f, 14.0f), ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.5f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12, 8));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.03f, 0.07f, 0.13f, 0.84f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.20f, 0.58f, 0.94f, 0.85f));

    ImGui::Begin("##mgr-perf-hud", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoFocusOnAppearing |
                     ImGuiWindowFlags_AlwaysAutoResize);
    ImGui::TextColored(ImVec4(0.40f, 0.84f, 1.0f, 1.0f), "Mgrr-nx v0.4  |  %s  |  %s  |  Cap %d",
                       docked ? "DOCKED" : "HANDHELD", res_buf, cap);
    ImGui::Text("FPS: %.1f  (avg %.1f ms, max %.1f ms)  |  Hitches >45ms: %llu",
                m.fps, m.avg_frame_ms, m.max_frame_ms, (unsigned long long)m.hitches_over_45ms);
    if (clocks_ok_) {
      ImGui::Text("CPU: %u MHz  |  GPU: %u MHz  |  RAM: %u MHz", cpu_mhz_, gpu_mhz_, emc_mhz_);
    } else {
      ImGui::TextUnformatted("CPU/GPU/RAM: unavailable");
    }
    ImGui::End();

    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(3);
  }

 private:
  double last_clock_poll_ = -1.0;
  uint32_t cpu_mhz_ = 0;
  uint32_t gpu_mhz_ = 0;
  uint32_t emc_mhz_ = 0;
  bool clocks_ok_ = false;
};
}  // namespace
#endif

class MgrApp : public rex::ReXApp {
 public:
  using rex::ReXApp::ReXApp;

  static std::unique_ptr<rex::ui::WindowedApp> Create(rex::ui::WindowedAppContext& ctx) {
    return std::unique_ptr<MgrApp>(new MgrApp(ctx, "mgr", PPCImageConfig));
  }

  std::string_view BuiltInConfig() const override {
#if defined(MGR_RENUT_RENDERER)
    return "sa2_renderer = \"renut\"\n"
#if defined(MGR_NATIVE_RENDERER)
           "sa2_renderer_native = false\n"
#endif
#if REX_PLATFORM_SWITCH
           "renut_gpu_backend = \"deko3d\"\n"
#else
           "renut_gpu_backend = \"vulkan\"\n"
#endif
           "input_xbox_layout = true\nmgr_shared_input = true\n"
           "mgr_official_max_clocks = true\nmgr_fsr_handheld = true\nmgr_fsr_docked = true\n"
           "mgr_dev_blade_cpu_boost = false\nbanjo_deko3d_alpha_spec = false\n"
           "banjo_gpu_output_trim = false\nbanjo_renut_blend_skip = false\n"
           "banjo_renut_exact_streams = true\n"
           "log_to_file = false\n"
           "sa2_renut_msaa = 0\nswitch_profile_report = false\nswitch_profile_stacks = false\n"
           "sa2_render_height_handheld = 540\nsa2_render_height_docked = 720\n";
#elif REX_PLATFORM_SWITCH
    // Performance baseline; explicit mgr.toml values still override these.
    return "sa2_renderer_native = true\ninput_xbox_layout = true\n"
           "sa2_render_height_handheld = 360\nsa2_render_height_docked = 360\n";
#else
    return {};
#endif
  }

  // The runtime defaults to no GPU plugin: select ReXGlue's Xenos implementation (emulated GPU, the reference of
  // porting-guide.md section 4), keeping an explicit command-line or config-file choice.
  void OnPostInitLogging() override {
#if defined(MGR_NATIVE_RENDERER) || defined(MGR_RENUT_RENDERER)
    sa2::enh::Resolve();
#endif
#if defined(MGR_RENUT_RENDERER)
    REXLOG_INFO("[mgr-deko] MGR reNut D3D renderer; upstream SA2 adf3a4eee524; built {} {}",
                __DATE__, __TIME__);
#endif
#if !REX_PLATFORM_SWITCH
    if (!rex::cvar::HasNonDefaultValue("gpu_plugin")) {
      rex::cvar::SetFlagByName("gpu_plugin", "xenos");
    }
#endif
#if defined(MGR_NATIVE_RENDERER)
    // Which of the renderer's switchable enhancements run (own key + group master), before any guest thread exists.
    REXLOG_INFO("[mgr-full] full-codegen-20261016 built {} {} scratch={} wwise_dsp={}",
                __DATE__, __TIME__, REXCVAR_GET(mgr_native_reuse_scratch),
                REXCVAR_GET(mgr_wwise_native_dsp));
    REXLOG_INFO("[mgr-fix] branch-renderer-20261016: verified dispatcher repair, restart16 and constant history");
    REXLOG_INFO("[mgr-direct] hotpaths-mgr-20261017: wide indices, fused vertex repack, bounded EDRAM scratch; direct-mgr-20261016 retained");
    REXLOG_INFO("[mgr-shadow] shadows-mgr-20261017: guarded MGR shadow geometry toggle; default off");
    REXLOG_INFO("[mgr-full] render heights handheld={} docked={} (explicit mgr.toml values override defaults)",
                rex::cvar::Query<int32_t>("sa2_render_height_handheld"),
                rex::cvar::Query<int32_t>("sa2_render_height_docked"));
#endif
  }

#if defined(MGR_NATIVE_RENDERER)
  void OnCreateDialogs(rex::ui::ImGuiDrawer* drawer) override {
#if defined(MGR_RENUT_RENDERER)
    if (banjo::renut_gpu::Active()) return;
#endif
    if (me::native::Enabled() && REXCVAR_GET(mgr_startup_prewarm) &&
        rex::cvar::Query<bool>("sa2_native_pipelines_prewarm")) {
      prewarm_dialog_ = std::make_unique<MgrPrewarmDialog>(drawer);
    }
  }

  void LaunchModule() override {
    if (prewarm_dialog_) {
      REXLOG_INFO("[mgr-prewarm] Preparing graphics before guest launch");
      me::native::startup::Request();
      window()->RequestPresenterUIPaintFromUIThread();
      // Completion must not depend on drawing: a minimized window does not
      // paint, but still needs to launch the game after preparation finishes.
      prewarm_monitor_ = std::thread([this] {
        while (!prewarm_stop_.load(std::memory_order_acquire)) {
          const auto progress = me::native::startup::Read();
          if (!progress.finished) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            continue;
          }
          const int ticks = (progress.failed || progress.missing) ? 60 : 10;
          for (int i = 0; i < ticks; ++i) {
            if (prewarm_stop_.load(std::memory_order_acquire)) return;
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
          }
          app_context().CallInUIThreadDeferred([this, progress] {
            if (closing_) return;
            REXLOG_INFO("[mgr-prewarm] Startup ready: {}/{} visited, {} prepared, {} missing, {} other settings, {} failed; launching game",
                        progress.visited, progress.total, progress.prepared, progress.missing,
                        progress.other, progress.failed);
            prewarm_dialog_.reset();
            ReXApp::LaunchModule();
          });
          return;
        }
      });
      return;
    }
    ReXApp::LaunchModule();
  }

  bool OnWindowCloseRequested() override {
    closing_ = true;
    prewarm_stop_.store(true, std::memory_order_release);
    return true;
  }
#endif

  // Stage 4: with sa2_renderer_native = true the graphics system is the app's native Vulkan renderer (src/me), and the
  // emulated Xenos GPU plugin is not loaded (ReXApp only loads it when config.graphics is empty).
  void OnPreSetup(rex::RuntimeConfig& config) override {
    // MGR is single-player and only guest user 0 has a signed-in profile.
    // With slot assignment an attached Joy-Con reserves user 0, and Start on
    // a Bluetooth pad selects a user that cannot finish the sign-in flow.
    config.input_factory = [](bool tool_mode) -> std::unique_ptr<rex::system::IInputSystem> {
      auto input = rex::input::CreateDefaultInputSystem(tool_mode);
      if (REXCVAR_GET(mgr_shared_input)) {
        input->SetDeviceAssignment(std::make_unique<rex::input::SharedAssignment>());
        REXLOG_INFO("[mgr-input] Shared player 1: all controllers use the signed-in profile");
      }
      return input;
    };
#if defined(MGR_RENUT_RENDERER)
    if (banjo::renut_gpu::Active()) {
      renut::gpu::ConfigureRuntime(config);
      REXLOG_INFO("graphics: MGR Direct3D through reNut/plume (no PM4 ring or EDRAM model)");
      return;
    }
#endif
#if defined(MGR_NATIVE_RENDERER)
    if (me::native::Enabled()) {
      config.graphics = me::native::CreateGraphicsSystem();
      REXLOG_INFO("graphics: native Vulkan renderer (PM4 ring)");
    }
#endif
  }

#if defined(MGR_RENUT_RENDERER)
#if defined(MGR_RENUT_RENDERER) && !defined(MGR_NATIVE_RENDERER) && REX_PLATFORM_SWITCH
  void OnCreateDialogs(rex::ui::ImGuiDrawer* drawer) override {
    if (banjo::renut_gpu::Active() && REXCVAR_GET(mgr_startup_prewarm))
      prewarm_dialog_ = std::make_unique<MgrShaderPrewarmDialog>(drawer);
  }

  // The guest starts once every shader is prepared; the preparation runs on its own thread (the UI thread keeps
  // drawing the screen), and its end does not depend on drawing.
  void LaunchModule() override {
    if (!prewarm_dialog_) {
      ShowStartupHint();
      ReXApp::LaunchModule();
      return;
    }
    REXLOG_INFO("[mgr-prewarm] Preparing shaders before guest launch");
    window()->RequestPresenterUIPaintFromUIThread();
    prewarm_worker_ = std::thread([this] {
      renut::gpu::PrewarmShaders([](uint32_t done, uint32_t total, uint32_t compiled, uint32_t failed) {
        g_shader_prewarm.total.store(total);
        g_shader_prewarm.compiled.store(compiled);
        g_shader_prewarm.failed.store(failed);
        g_shader_prewarm.done.store(done);
      });
      g_shader_prewarm.finished.store(true);
      for (int i = 0; i < 10; ++i) {
        if (prewarm_stop_.load(std::memory_order_acquire)) return;
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
      }
      app_context().CallInUIThreadDeferred([this] {
        if (closing_) return;
        REXLOG_INFO("[mgr-prewarm] Shaders ready: {} of {}, {} compiled now, {} failed; launching game",
                    g_shader_prewarm.done.load(), g_shader_prewarm.total.load(), g_shader_prewarm.compiled.load(),
                    g_shader_prewarm.failed.load());
        prewarm_dialog_.reset();
        ShowStartupHint();
        ReXApp::LaunchModule();
      });
    });
  }

  bool OnWindowCloseRequested() override {
    closing_ = true;
    prewarm_stop_.store(true, std::memory_order_release);
    return true;
  }
#endif

  void OnPostLaunchModule(rex::system::XThread* thread) override {
    if (thread && banjo::renut_gpu::Active()) {
      // MGR indexes its five-way job scheduler by the guest PCR's logical CPU.
      // The SDK's default round-robin choice also counts host service threads;
      // removing the emulated GPU changes that choice and can select an
      // unregistered slot (-1). Set the primary guest CPU before it starts.
      // This changes guest-visible identity, independently of host core pinning.
      thread->SetAffinity(1u);
      REXLOG_INFO("[mgr-deko] Main guest thread starts on logical CPU 0");
    }
  }

  std::unique_ptr<rex::ui::ImmediateDrawer> OnCreateImmediateDrawer() override {
    if (banjo::renut_gpu::Active()) return renut::gpu::CreateOverlayDrawer();
    return ReXApp::OnCreateImmediateDrawer();
  }

  void OnWindowPixelSizeChanged(uint32_t width, uint32_t height) override {
    ReXApp::OnWindowPixelSizeChanged(width, height);
    if (banjo::renut_gpu::Active()) renut::gpu::OnWindowResized();
  }

  std::optional<rex::PathConfig> OnFinalizePaths(const rex::PathConfig& defaults,
      std::function<void(rex::PathConfig)> resume) override {
    if (banjo::renut_gpu::Active() &&
        !renut::gpu::StartRenderer(app_context(), [this] { return imgui_drawer(); })) {
      throw std::runtime_error("MGR: failed to start the reNut graphics backend");
    }
    return ReXApp::OnFinalizePaths(defaults, std::move(resume));
  }
#endif

  // Go/no-go measurements (MGR-PORT-PLAN.md, stage 3): --perf_log_csv=<file> writes one CSV row per presented frame
  // (draw_calls, fps, frame_time_us, vertices_processed, ...), counted by the emulated GPU. The SDK defines the cvar
  // and the writer (core/perf/counter.cpp) but nothing opens the file, so the app does. Only in builds with
  // REXGLUE_ENABLE_PERF_COUNTERS (every configuration but Release).
  void OnPostSetup() override {
    if (auto* rt = runtime()) {
      mgr::RegisterMissingFunctions(rt->function_dispatcher());
      mgr::dlc::InstallPackages(rt);
    }
#if defined(MGR_NATIVE_RENDERER) || defined(MGR_RENUT_RENDERER)
    sa2::enh::StartReport();
    sa2::render::RegisterKeys();
#endif
#if REX_PLATFORM_SWITCH
    sa2::pgo::Start();
    if (REXCVAR_GET(mgr_official_max_clocks)) {
      RexSwitchApmApplyMaxOfficial();
    }
#endif
#if defined(MGR_RENUT_RENDERER) && !defined(MGR_NATIVE_RENDERER) && REX_PLATFORM_SWITCH
    rex::ui::SetAppQuickMenuToggle([this] {
      if (closing_) return;
      if (quick_menu_dialog_) {
        quick_menu_dialog_.reset();
        SetQuickMenuActive(false);
      } else if (imgui_drawer()) {
        SetQuickMenuActive(true);
        quick_menu_dialog_ = std::make_unique<MgrQuickMenuDialog>(imgui_drawer(), [this] {
          app_context().CallInUIThreadDeferred([this] {
            quick_menu_dialog_.reset();
            SetQuickMenuActive(false);
          });
        });
        window()->RequestPresenterUIPaintFromUIThread();
      }
    });
    rex::ui::SetAppPerfOverlayToggle([this] {
      if (closing_) return;
      if (perf_overlay_dialog_) {
        perf_overlay_dialog_.reset();
      } else if (imgui_drawer()) {
        perf_overlay_dialog_ = std::make_unique<MgrPerfOverlayDialog>(imgui_drawer());
        window()->RequestPresenterUIPaintFromUIThread();
      }
    });
#endif
#if defined(MGR_RENUT_RENDERER)
    if (banjo::renut_gpu::Active()) {
      sa2::capture::StartWithSource([](rex::ui::RawImage& image) {
        return renut::gpu::CaptureFrame(image);
      });
    }
#endif
#if defined(MGR_NATIVE_RENDERER)
    #if !REX_PLATFORM_SWITCH
    rex::ui::RegisterBind("bind_mgr_fps_test", "F10", "Toggle the MGR 30 FPS speed test", [] {
      const int next = rex::cvar::Query<int32_t>("mgr_fps_limit") == 30 ? 0 : 30;
      rex::cvar::SetFlagByName("mgr_fps_limit", std::to_string(next));
      REXLOG_INFO("[mgr-bench] FPS cap changed to {} (0 = game default; guest clock unchanged)", next);
    });
    #endif
#if defined(MGR_RENUT_RENDERER)
    if (!banjo::renut_gpu::Active())
#endif
    sa2::capture::Start([this]() -> rex::ui::Presenter* {
      const auto* rt = runtime();
      const auto* graphics = rt ? rt->graphics_system() : nullptr;
      return graphics ? graphics->presenter() : nullptr;
    });
#endif
    const auto path = rex::cvar::Query<std::string>("perf_log_csv");
    if (path.empty()) {
      return;
    }
#if defined(REXGLUE_ENABLE_PERF_COUNTERS)
    rex::perf::SetCsvLogPath(path);
    REXLOG_INFO("perf: per-frame counters written to {}", path);
#else
    REXLOG_WARN("perf: perf_log_csv ignored, this build has no perf counters (Release)");
#endif
  }

#if REX_PLATFORM_SWITCH
  void OnWindowFocusChanged(bool focused) override {
    if (!focused) sa2::pgo::DumpNow();
  }
#endif

  void OnShutdown() override {
#if defined(MGR_RENUT_RENDERER) && !defined(MGR_NATIVE_RENDERER) && REX_PLATFORM_SWITCH
    closing_ = true;
    SetQuickMenuActive(false);
    rex::ui::SetAppQuickMenuToggle(nullptr);
    rex::ui::SetAppPerfOverlayToggle(nullptr);
    quick_menu_dialog_.reset();
    startup_hint_dialog_.reset();
    perf_overlay_dialog_.reset();
    prewarm_stop_.store(true, std::memory_order_release);
    if (prewarm_worker_.joinable()) prewarm_worker_.join();
    prewarm_dialog_.reset();
#endif
#if REX_PLATFORM_SWITCH
    sa2::pgo::Stop();
#endif
#if defined(MGR_RENUT_RENDERER)
    sa2::capture::Stop();
    if (banjo::renut_gpu::Active()) renut::gpu::ShutdownRenderer();
#endif
#if defined(MGR_NATIVE_RENDERER)
    closing_ = true;
    prewarm_stop_.store(true, std::memory_order_release);
    if (prewarm_monitor_.joinable()) prewarm_monitor_.join();
    prewarm_dialog_.reset();
    sa2::capture::Stop();
#endif
  }

  // Without --game_data_root, look for game_root/ or assets/game_root/ next to the executable or in a parent folder.
  void OnConfigurePaths(rex::PathConfig& paths) override {
    if (!paths.game_data_root.empty()) {
      return;
    }
    std::error_code ec;
    const auto folder = rex::filesystem::GetExecutableFolder();
    if (folder.empty()) {
      return;
    }
    for (auto candidate = folder; !candidate.empty(); candidate = candidate.parent_path()) {
      for (const auto& sub : {std::filesystem::path("game_root"),
                              std::filesystem::path("assets") / "game_root"}) {
        if (std::filesystem::is_regular_file(candidate / sub / "default.xex", ec)) {
          paths.game_data_root = candidate / sub;
          return;
        }
      }
      if (candidate == candidate.parent_path()) {
        break;
      }
    }
  }

#if defined(MGR_RENUT_RENDERER) && !defined(MGR_NATIVE_RENDERER) && REX_PLATFORM_SWITCH
 private:
  void SetQuickMenuActive(bool active) {
    sa2::renut::SetMenuPaused(active);
    RexSwitchAudioSetMenuMute(active);
    RexSwitchInputSetMenuBlocked(active);
  }

  void ShowStartupHint() {
    if (closing_ || !imgui_drawer()) return;
    startup_hint_dialog_ = std::make_unique<MgrStartupHintDialog>(imgui_drawer(), [this] {
      app_context().CallInUIThreadDeferred([this] { startup_hint_dialog_.reset(); });
    });
    window()->RequestPresenterUIPaintFromUIThread();
  }

  std::unique_ptr<MgrShaderPrewarmDialog> prewarm_dialog_;
  std::unique_ptr<MgrQuickMenuDialog> quick_menu_dialog_;
  std::unique_ptr<MgrStartupHintDialog> startup_hint_dialog_;
  std::unique_ptr<MgrPerfOverlayDialog> perf_overlay_dialog_;
  std::thread prewarm_worker_;
  std::atomic<bool> prewarm_stop_{false};
  bool closing_ = false;
#endif
#if defined(MGR_NATIVE_RENDERER)
 private:
  std::unique_ptr<MgrPrewarmDialog> prewarm_dialog_;
  std::thread prewarm_monitor_;
  std::atomic<bool> prewarm_stop_{false};
  bool closing_ = false;
#endif
};

REX_DEFINE_APP(mgr, MgrApp::Create)
