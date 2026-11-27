<p align=center><img src="app/icon_mgr.jpg" alt="" width="20%"></p>
<h1 align=center>Mgrr-nx v0.4 — Metal Gear Rising: Revengeance (Nintendo Switch, deko3d)</h1>

## Author's Note

This is a **Metal Gear Rising: Revengeance** port from Xbox 360 to Nintendo Switch.

It was developed entirely with AI assistance (**Google Gemini** — listed as co-author) on top of **[mgr-nx-deko](https://github.com/tuancapoo/mgr-nx-deko)** — without the original port and Gemini's help, this build would not have seen the light of day. What this release adds is a focused set of stability fixes, quality-of-life features, and performance optimizations that make the game **playable at 30 FPS on stock clocks** (overclocking is still recommended for an even smoother experience and 60 FPS).

If any legal or copyright concern arises, or if the original port author requests its removal, this repository will be taken down immediately.

Have suggestions, bug reports, or ideas to improve it? Feel free to reach out on **[Discord (ikhattab)](https://discord.com/users/479652043603181602)** or **[Instagram (spawnn_0)](https://www.instagram.com/spawnn_0/)**.

### Collaborators
- **[Spawnn-7](https://github.com/Spawnn-7)** — Project lead, testing & tuning
- **Google Gemini** — AI development partner (`Co-authored-by` on commits)

---

> [!IMPORTANT]
> **This repository and its releases contain NO copyrighted game files, NO `default.xex`-derived code, and NO game shader packages.** You must provide your own legally obtained Xbox 360 copy of *Metal Gear Rising: Revengeance* (USA/Europe).

---

## Installing (2 Simple Steps)

### Step 1 — Build Your Ready-to-Play Zip in Your Browser
1. Open the **[Mgrr-nx Installer](https://spawnn-7.github.io/mgrr-nx-installer/)** (`https://spawnn-7.github.io/mgrr-nx-installer/`).
2. Click **Folder** and select your extracted Xbox 360 copy of **Metal Gear Rising: Revengeance (USA, Europe)** (the folder containing `default.xex` and `media/`).
   - *Everything runs locally in your browser — your game files are never uploaded.*
3. Click **Create `Mgrr-nx.zip`**. It automatically packs `Mgrr-nx.nro`, `mgr.toml`, your shaders (`deko3d_glsl.bin`), and your `game_root/` into one zip.
   - *(Already installed and just updating? Click **Create `Mgrr-nx-update.zip`** instead — it keeps your `mgr.toml` and game files.)*

### Step 2 — Extract to Your Switch SD Card & Play
1. Extract **`Mgrr-nx.zip`** directly to the **root** of your Switch SD card (`sdmc:/`), creating `sdmc:/switch/Mgrr-nx/`.
2. Launch **Mgrr-nx** using either:
   - **Title Takeover:** Hold `R` while launching any Switch game to open the Homebrew Menu with full RAM, then launch **Mgrr-nx**. *(Applet mode does not have enough memory.)*
   - **Sphaira Forwarder (Recommended — Auto 4-Core Mode):** In Sphaira, select `sdmc:/switch/Mgrr-nx/Mgrr-nx.nro` -> press **`X`** -> **Install Forwarder** -> set **Address Space** to **`39-bit`** (keep Homebrew `05...`) -> **Create Forwarder**. Launch once from the Home Menu (it auto-installs the 4-core `main.npdm`), and from the **2nd launch onward**, 4-Core Mode (`0xF`) is active automatically!

*(Prefer manual install? Download `Mgrr-nx-v0.4.zip` from [Releases](../../releases), extract to `sdmc:/`, copy `default.xex` + `media/` into `sdmc:/switch/Mgrr-nx/game_root/`, and place `deko3d_glsl.bin` next to `Mgrr-nx.nro`.)*

### Controls, Menu & Bug-Report Logs
| Shortcut / Setting | Action |
|---|---|
| **`L + R + +`** | Open the **Mgrr-nx v0.4** Blue Quick Menu (FPS cap, Handheld/Docked resolution, Blade Boost, `Save to mgr.toml`) |
| **`L3 + R3`** | Toggle the live Performance HUD (FPS, frame times, hitches, live CPU/GPU/RAM clocks) |
| **Controls** | Native Xbox 360 physical button layout (`input_xbox_layout = true`) |
| **Reporting Bugs / Logs** | Normal play has **0% logging/profiling overhead**. To capture `rex_profile.log` for a bug report, create an empty 0-byte file at `sdmc:/switch/Mgrr-nx/logs/rex/perfil_pilas.flag`, play briefly, then delete the flag file and upload `logs/rex/rex_profile.log`. |

---

## Performance

- **Handheld Stock Clocks (`1020 MHz CPU / 460.8 MHz GPU / 1600 MHz RAM` via official Horizon APM):**
  - Runs at **30 FPS for most of the game** at the default **`540p -> 720p FSR`** preset.
  - Occasional drops happen mainly during **Sundowner QTE cutscenes**; normal combat and gameplay run smoothly.
  - Optional **Handheld-only Blade Mode CPU Boost (`1785 MHz` while `ZL` is held)** can be toggled in the `L + R + +` menu.
- **60 FPS:**
  - **60 FPS is possible**, but requires **higher overclocking** via Horizon OC or `sys-clk` (the port never locks out user OC in `clkrst`).

---

## What Changed Over the Original Port

| Category | Improvements in **Mgrr-nx v0.4** |
|---|---|
| **In-Game Quick Menu (`L + R + +`)** | Custom blue UI with big buttons: live **30 / 60 FPS** cap, **Handheld** presets (`540p -> 720p FSR`, `720p`, `900p`, `1080p`), **Docked** presets (`720p Native`, `720p -> 1080p FSR`, `1080p Native`), auto Docked/Handheld detection, Handheld-only **Blade Mode CPU Boost**, and **Save to `mgr.toml`**. Freezes game swap, blocks game input, and mutes audio cleanly while open. |
| **Frame Pacing** | Unified **RTSS-style hybrid sleep + 500 µs spin-tail** FPS limiter (`sa2_renut_pacing.cpp`) with tear-free relaxed VSync. |
| **GPU & Upscaling** | Added **1-pass AMD FSR 1 (EASU)** upscaling (`540p -> 720p` handheld, `720p -> 1080p` docked) in `present_ps.hlsl`, native `1024x1024` shadow map preservation at `540p` (`graphics_options.cpp`), and full `540p/720p/900p/1080p` dynamic scaling support. |
| **CPU & 4-Core Mode** | Automatic **4-core (`0xF`) forwarder `main.npdm`** installer (`threading_switch.cpp`), pinning **Wwise `AK::*`**, `Audio Worker`, `XMA Decoder`, `uam`, and `ContentVerifier` threads to **Core 3** while keeping game threads on Cores 0–2. |
| **Runtime & Codegen** | Ported 2 MB TLB physical RAM grid (`guest_memory_switch.cpp`), FPCR skip-if-unchanged (`context.h`), `KeTlsGetValue` PCR fast-path, `BaseHeap::AllocRange` 64-page skip, `-fno-math-errno` + `-mearly-ra=none`, PGO (`~1.55B` recorded branch hits), and LTO (`MGR_SWITCH_LTO=ON`). |
| **Stability & Profiling** | Fixed `pcv` (`2011-0102`) crash by using a single mutex-guarded persistent `ClkrstSession[3]` (`switch_apm.cpp` / `switch_perf.cpp`), added fading startup hint, **`L3 + R3`** live Perf HUD, and zero-cost on-demand `perfil_pilas.flag` stack/hitch profiling. |

---

## Tools & Libraries Used

| Component | Purpose | License |
|---|---|---|
| **[ReXGlue SDK](https://github.com/rexglue/rexglue-sdk)** v0.10.0 | Static PowerPC-to-C++ recompiler & Xbox 360 kernel/runtime | BSD-3-Clause |
| **[devkitPro](https://devkitpro.org/)** (`devkitA64`, `libnx`, `deko3d`) | Switch AArch64 toolchain, Horizon OS wrapper, native GPU API | ISC / GCC / zlib |
| **[reNut](https://github.com/masterspike52/reNut)** + **[plume](https://github.com/renderbag/plume)** | Direct3D-level renderer & Deko3D backend | See `THIRD_PARTY_NOTICES.md` / MIT |
| **[uam](https://github.com/devkitPro/uam)** | On-device & PC Deko3D shader compiler | zlib / MIT / MPL-2.0 |
| **[XenosRecomp](https://github.com/hedge-dev/XenosRecomp)** (reblue fork) | Xbox 360 shader translator | MIT |
| **AMD FidelityFX FSR 1.0 (EASU)** | 1-pass spatial upscaler in `present_ps.hlsl` | MIT |
| **[Dear ImGui](https://github.com/ocornut/imgui)** | In-game `L + R + +` menu & `L3 + R3` Perf HUD | MIT |
| **FFmpeg** (`libavcodec`, `libavutil`) & **libmspack** | XMA/WMA audio & LZX decompression | LGPL-2.1 |
| **Zstandard**, **fmt**, **spdlog**, **xxHash**, **toml++**, **o1heap**, **SIMDe**, **CLI11**, **glslang**, **SPIRV-Tools** | Compression, formatting, logging, hashing, config, and shader pipeline | MIT / BSD / Apache-2.0 / BSL-1.0 |

Full provenance and upstream credits (including [chanseyisthebest/sa2-nx](https://github.com/chanseyisthebest/sa2-nx), [StevensND/nfsmw-nx](https://github.com/StevensND/nfsmw-nx), and [nebadasSwifty/masseffect-nx](https://github.com/nebadasSwifty/masseffect-nx)) are preserved in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and [UPSTREAM_SA2_NOTICES.md](UPSTREAM_SA2_NOTICES.md).

---

## Building From Source

Requires Windows, LLVM/clang 20, VS 2022 Build Tools, CMake + Ninja, devkitPro (`devkitA64`, `libnx`, `deko3d`, `uam`), Python 3, and your own Xbox 360 copy of the game in `assets/game_root/`:
- `tools/codegen.ps1` — generate `app/generated/` from `default.xex`
- `tools/win/build_mgr_deko_shaders.ps1` + `tools/deko3d_glsl_opt.py` — translate & optimize shaders (`deko3d_glsl.bin`)
- `tools/win/build_mgr_deko_nx_background.ps1` — cross-compile Switch `out/nx/sa2.nro`

---

## Legal & Copyright

No affiliation with Konami, PlatinumGames, Microsoft, or Nintendo. *Metal Gear Rising: Revengeance* is a trademark of Konami Digital Entertainment. **This repository contains no game assets, no `default.xex`-derived code, and no game shader packages** — users must supply their own legally obtained Xbox 360 copy. Running homebrew requires custom firmware, which carries console ban risk.

Licensed under the **GNU GPL v3** (see [LICENSE](LICENSE)), with SDK Switch additions under **BSD-3-Clause** and shader translator changes under **MIT**.
