<div align="center">
  <img src="assets/banner.png" alt="SanAutosave" width="560" />
</div>

<br />

A lightweight, safety-first autosave `.asi` plugin for **Grand Theft Auto: San Andreas v1.0 US**.

Saves run silently in the background only during calm outdoor free-roam, restore the in-game clock so time does not jump ahead by 6 hours, and rotate between two save slots so your previous autosave is always preserved.

## Features

- **Rotating 2-slot backup:** Alternates between `SaveSlot` (default `8`) and `BackupSlot` (default `7`). In the Load Game menu, the newer save highlights `AUTOSAVE` in yellow while both rows stay cleanly aligned.
- **Safe free-roam gating:** Never saves during missions, cutscenes, interiors, screen fades, no-control states, vehicles, water, air, active gang wars, low health/on-fire states, or object-attached external scripts.
- **Wasted / Busted cancellation:** Drops any queued autosave immediately on Wasted or Busted so you never overwrite a clean slot outside a hospital or police station.
- **Manual save awareness:** Succeeding at a manual safehouse save cancels any queued autosave, resets the fallback timer, and starts the cooldown.
- **Clock preservation:** Restores the exact in-game weekday, hour, minute, and second after each autosave.
- **Toggleable triggers:**
  - Main story missions passed
  - 100% completion progress increases
  - Individual collectibles (spray tags, snapshots, horseshoes, oysters, unique stunt jumps)
  - Safehouse and property purchases
  - Exported vehicles
  - Gang territories captured (written after the war ends)
  - Weapon skill tier-ups and girlfriend milestones
  - Optional calm free-roam fallback timer (default `10` minutes, reset after any save)
- **Minimal HUD indicator:** Uses the game's built-in `radar_saveGame` sprite (grey while pending, blinking when saved, red on failure), isolated so a rendering issue cannot affect saving.
- **Auto-generated configuration:** Creates a documented `SanAutosave.ini` next to the plugin if missing.

## Requirements

- **Grand Theft Auto: San Andreas v1.0 US** (`gta_sa.exe`, image base `0x400000`)
- An `.asi` loader

## Installation

1. Download `SanAutosave-v1.0.7z` from the [Releases](../../releases) page (or build it from source).
2. Extract the archive into your GTA: San Andreas folder so files land at:
   - `modloader\SanAutosave\SanAutosave.asi`
   - `modloader\SanAutosave\SanAutosave.ini`
   *(Alternatively, place both files directly next to `gta_sa.exe`.)*
3. Back up any manual saves currently stored in Slots 7 or 8 (or change `SaveSlot` / `BackupSlot` in `SanAutosave.ini`).

## Controls (HUD Icon Peek)

The save icon displays automatically while a save is pending or right after saving. You can also check it on demand:

| Input | Action |
|---|---|
| Keyboard | Hold the vital stats key |
| Controller with GInput (`ControlsSet=2`, in vehicle) | Hold **D-Pad Down** (`IconHoldMs`, default `400ms`) |
| Controller with GInput (`ControlsSet=1`, in vehicle) | Hold **D-Pad Left** (`IconHoldMs`, default `400ms`) |
| Controller with GInput (on foot) | Hold the vital stats button (`IconHoldMs`, default `400ms`) |

## Configuration (`SanAutosave.ini`)

All settings live under `[Settings]`:

| Key | Default | Range | Description |
|---|---|---|---|
| `SaveSlot` | `8` | `1–8` | Primary autosave slot |
| `BackupSlot` | `7` | `0–8` | Rotating backup slot (`0` = single-slot mode) |
| `SettleDelaySeconds` | `1` | `1–15` | Continuous safe free-roam seconds before writing |
| `CooldownSeconds` | `20` | `0–300` | Minimum seconds between any two saves |
| `BlockDuringGangWar` | `1` | `0–1` | Wait until active gang wars finish |
| `BlockWhenWanted` | `0` | `0–1` | Wait until wanted level clears |
| `BlockOnLowHealth` | `1` | `0–1` | Wait while on fire or below 15% health |
| `SaveOnMission` | `1` | `0–1` | Save after main missions |
| `SaveOnSideProgress` | `1` | `0–1` | Save on 100% completion progress increases |
| `SaveOnCollectibles` | `1` | `0–1` | Save on tags, snapshots, horseshoes, oysters, and unique jumps |
| `SaveOnProperty` | `1` | `0–1` | Save on property purchases |
| `SaveOnExport` | `1` | `0–1` | Save on each exported vehicle |
| `SaveOnTerritory` | `1` | `0–1` | Save after capturing a gang territory |
| `SaveOnSkillMilestone` | `1` | `0–1` | Save on weapon skill tier-ups and girlfriend milestones |
| `TimedSaveMinutes` | `10` | `0–120` | Calm free-roam fallback timer (`0` = disabled) |
| `ShowIcon` | `1` | `0–1` | Show the HUD floppy indicator |
| `IconHoldMs` | `400` | `0–2000` | Controller hold delay to peek at the indicator |
| `IconSize` | `20` | `8–64` | Icon size (`1/448` screen-height units) |
| `IconOffsetX` | `29` | `0–400` | Distance from right edge (`1/448` screen-height units) |
| `IconOffsetY` | `114` | `0–400` | Distance from bottom edge (`1/448` screen-height units) |

## Building Locally

Requires Windows and **Visual Studio** (or MSVC Build Tools) with the **x86** toolchain.

### CMake (recommended)

```powershell
cmake -B build -A Win32
cmake --build build --config Release
```

Output: `build\dist\SanAutosave.asi`

### Direct MSVC (`cl.exe`)

From an **x86 Native Tools Command Prompt for VS**:

```bat
cl /nologo /O2 /MT /std:c++17 /EHsc /W3 /LD /I src /DWIN32_LEAN_AND_MEAN /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /Fe:SanAutosave.asi src\dllmain.cpp user32.lib
```

The plugin compiles with the static CRT (`/MT`) and has no external runtime dependencies.

## Credits

- **GInput 1.11 API** (`src/GInputAPI.h`) by Silent
- Engine structure references from **gta-reversed**

## License

Released under the [MIT License](LICENSE). Copyright (c) 2026 `tambal_ban`.
