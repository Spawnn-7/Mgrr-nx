<p align=center><img src="app/icon_mgr.jpg" alt="" width="20%"></p>
<h1 align=center>Mgrr-nx v1.0 — Metal Gear Rising: Revengeance (Nintendo Switch, deko3d)</h1>

A Nintendo Switch port of **Metal Gear Rising: Revengeance** (Xbox 360), built with **ReXGlue SDK**, **reNut**, and **deko3d**.

- **Maintainers:** **[Spawnn-7](https://github.com/Spawnn-7)** & **Google Gemini**
- **Contact / Bug Reports:** **[Discord (ikhattab)](https://discord.com/users/479652043603181602)** · **[Instagram (spawnn_0)](https://www.instagram.com/spawnn_0/)**
- **Support / One-Time Donations:** **[Patreon Shop (No Subscription Required)](https://www.patreon.com/c/mostafakhattab/shop)**

---

> [!IMPORTANT]
> **This repository and its releases contain NO copyrighted game files, NO `default.xex`-derived code, and NO game shader packages.** You must provide your own legally obtained Xbox 360 copy of *Metal Gear Rising: Revengeance* (USA/Europe), Title Update 4, and any DLCs you own.

---

## What's New in v1.0

- **Full Xbox 360 DLC Support (All 10 DLCs):** In-place STFS mounting from `sdmc:/switch/Mgrr-nx/dlc/` — **Sam's Side Story (Jetstream)**, **Wolf's Side Story (Blade Wolf)**, **VR Mission Expansion**, **Cyborg Ninja**, **MGS4 Raiden Body**, **White Armor**, **Inferno Armor**, **Commando Armor**, **Commando Armor - TEAMOZiE**, and **Ninja Armor - TEAMOZiE**.
- **Title Update 4 (`0.0.4.4`, Media ID `6CC18291`):** Full XEX patch (`default.xexp`) and `patch_data/` (`update:` VFS mount) support, required for Jetstream, Blade Wolf, and VR Missions.
- **Audited Hooks & Clean Release:** All 29 D3D11/deko3d guest interfaces and Wwise DSP hooks verified on TU4, with clean release defaults (`log_to_file = false`, `log_level = "error"`).

---

## Requirements & Files Needed

| Item | Required | Details |
|---|---|---|
| **Nintendo Switch** | Yes | Atmosphère CFW, **39-bit forwarder** via Sphaira (or title takeover holding `R`), **9.5 GB** free SD space (**11.5 GB** with all 10 DLCs) |
| **Base Game** | Yes | *Metal Gear Rising - Revengeance (USA, Europe)* (`4B4E080A`) — `.iso` disc image or extracted folder (`default.xex` + `media/`, 50 files, 7.29 GB) |
| **Title Update 4** | Yes | Xbox 360 **TU4** (`0.0.4.4`, Media ID `6CC18291`) — raw STFS package (`LIVE`/`PIRS`/`CON`) or extracted folder (`default.xexp` + `patch_data/`, 7 files, 62.7 MB) |
| **Xbox 360 DLCs** | Optional | Up to all 10 raw STFS packages from `Content/0000000000000000/4B4E080A/00000002/` |

---

## Installing (2 Simple Steps)

### Step 1 — Build Your Ready-to-Play Zip in Your Browser
1. Open the **[Mgrr-nx Web Installer](https://spawnn-7.github.io/mgrr-nx-installer/)** (`https://spawnn-7.github.io/mgrr-nx-installer/`). *(Everything runs locally in your browser — your files are never uploaded.)*
2. **Base Game:** Choose your `.iso` disc image or extracted game folder (`default.xex` + `media/`).
3. **Title Update 4:** Choose your TU4 STFS package or extracted folder (`default.xexp` + `patch_data/`). *(Auto-detected if already inside your game folder.)*
4. **DLCs (Optional):** Choose your Xbox 360 DLC packages or `00000002` folder.
5. Click **Create `Mgrr-nx.zip`** (or **Create `Mgrr-nx-update.zip`** if you already have v0.4 installed — updates `Mgrr-nx.nro`, shaders, TU4, and DLCs while keeping your `mgr.toml` and base `media/`).

### Step 2 — Extract to Your Switch SD Card & Play
1. Extract the downloaded zip directly to the **root** of your Switch SD card (`sdmc:/`), creating `sdmc:/switch/Mgrr-nx/`.
2. Launch **Mgrr-nx** using either:
   - **Sphaira Forwarder (Recommended — Auto 4-Core Mode):** In Sphaira, select `sdmc:/switch/Mgrr-nx/Mgrr-nx.nro` → press **`X`** → **Install Forwarder** → set **Address Space** to **`39-bit`** → **Create Forwarder**. Launch once from the Home Menu (it installs the 4-core `main.npdm`), and from the **2nd launch onward**, 4-Core Mode (`0xF`) is active automatically.
   - **Title Takeover:** Hold `R` while launching any Switch game to open the Homebrew Menu with full RAM, then launch **Mgrr-nx**. *(Applet mode does not have enough memory.)*

*(Manual install: download `Mgrr-nx.nro` from [Releases](../../releases), place it at `sdmc:/switch/Mgrr-nx/Mgrr-nx.nro`, copy `default.xex`, `default.xexp`, `media/`, and `patch_data/` into `game_root/`, copy raw DLCs into `dlc/`, and generate `deko3d_glsl.bin` via the web installer.)*

---

## Controls & Performance

- **Controls:** Native Xbox 360 physical button layout (`input_xbox_layout = true`).
- **`L + R + +`:** Open the in-game Quick Menu (FPS cap, Handheld/Docked presets, Blade Mode CPU Boost, `Save to mgr.toml`).
- **Handheld Stock Clocks (`1020 / 460.8 / 1600 MHz`):** Playable at **30 FPS** for most of the game; **60 FPS** is achievable with Horizon OC / `sys-clk`.
- **Logging:** Disabled by default (`log_to_file = false`) for zero SD I/O stutter.

---

## Support the Project

If you enjoy **Mgrr-nx** and want to support future updates, you can leave a **one-time donation** (no monthly subscription needed) on the **[Patreon Shop](https://www.patreon.com/c/mostafakhattab/shop)**.

---

## Tools, Libraries & Legal

Built with **[ReXGlue SDK](https://github.com/rexglue/rexglue-sdk)** (BSD-3-Clause), **[devkitPro](https://devkitpro.org/)** (`devkitA64`, `libnx`, `deko3d`), **[reNut](https://github.com/masterspike52/reNut)** + **[plume](https://github.com/renderbag/plume)**, **[uam](https://github.com/devkitPro/uam)**, **[XenosRecomp](https://github.com/hedge-dev/XenosRecomp)**, **[Dear ImGui](https://github.com/ocornut/imgui)**, **FFmpeg**, **libmspack**, **Zstandard**, **fmt**, **spdlog**, **xxHash**, **toml++**, **o1heap**, **SIMDe**, **CLI11**, **glslang**, and **SPIRV-Tools**. Full upstream notices are preserved in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and [UPSTREAM_SA2_NOTICES.md](UPSTREAM_SA2_NOTICES.md).

No affiliation with Konami, PlatinumGames, Microsoft, or Nintendo. *Metal Gear Rising: Revengeance* is a trademark of Konami Digital Entertainment. Licensed under **GNU GPL v3** (see [LICENSE](LICENSE)).
