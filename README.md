# TWEWY: Final Remix Controller Mod

Native **Pro Controller**, **Dual Joy-Con**, and **Handheld Joy-Con** support for *The World Ends with You: Final Remix* (Nintendo Switch), built with [ExLaunch](https://github.com/shadowninja108/exlaunch).

Both the precompiled mod files (`exefs/`) and the full buildable C++/ExLaunch source (`twewy-mod/`) are included so anyone can inspect or compile it themselves.

---

## Supported Game Version

| Field | Value |
|---|---|
| **Title** | *The World Ends with You: Final Remix* |
| **Title ID** | `0100c1500b82e000` |
| **Build ID** | `2A5408063198B646AFB74F47A3520622` |

> **Warning:** Hooks target exact RVAs for Build ID `2A5408063198B646AFB74F47A3520622`. Other game versions or regions may crash or fail to hook.

---

## Features

- **Full controller unlock:** Enables **Pro Controller**, **Dual Joy-Con**, and **Handheld Joy-Cons**.
- **Skips startup calibration screens:** Automatically bypasses the gyro & pointer calibration screens (`UI_GyroSensorCheck` / `UI_PointerReset`) on boot and goes straight to the Title screen.
- **Analog-stick virtual cursor:** Moves the virtual pointer with the **Right Stick** everywhere (and **Left Stick** on Home/Menus/Events/BadgeGame when Right Stick is idle), with **`R3`** to recenter outside battle.
- **Left-Stick movement & dodge:** Move Neku directly with the **Left Stick** (or **WASD** in Ryujinx) in both Overworld and Battle. Hold **`B` / `ZL` / `L`** while moving in battle to dodge/dash (`Slide`).
- **NEO Battle v2 — Direct pin slots:**
  - **`A` / `X` / `Y`** fire Pin Slots **1–3**.
  - **`R + A` / `R + X` / `R + Y`** fire Pin Slots **4–6** (hold the face button to sustain Hold/Drag/Scratch/Repeat pins even if `R` is released early).
  - **`D-pad ↑`** fires the **Partner Badge**.
  - **`L + R`** triggers **Fusion** when charged.
  - **`R3`** toggles **Enemy Lock-On**; flick **Right Stick Left/Right** or press **D-pad `←`/`→`** to cycle alive targets.
  - Auto-aim & per-pin gesture replay (Tap, Repeat, Slash, NekuSlash, Drag, Scratch/Rub, Hold, Circle, BadgeTouch), obstacle targeting for Psychokinesis pins, and a 15-frame input buffer.
  - Automatically pauses slot macros during Fusion minigames, Pause, and Result screens so normal cursor controls work seamlessly.
- **Nintendo Switch-style battle HUD:** Button icons (`A`/`X`/`Y`, `R+A`/`X`/`Y`, Partner `↑`) under each pin with dynamic `R`-bank dimming/brightening, plus a compact bottom-right legend (`B Dodge · R3 Lock · ←→ Target`). Auto-hides outside active combat.

---

## Controls

![Controls Schematic](pro_controller_schematic.png)

| Button / Stick | Action |
|---|---|
| **Left Stick** *(or **WASD**)* | Move Neku in **Overworld & Battle**; moves virtual cursor in **Home / Menus / Events / BadgeGame** (when Right Stick is idle) |
| **Right Stick** | Move virtual cursor everywhere; flick **Left/Right** to cycle target when locked on in Battle |
| **R3** *(Battle)* | Toggle **Enemy Lock-On** |
| **D-pad `←` / `→`** *(Battle)* | Cycle locked-on enemy target |
| **A / X / Y** *(Battle)* | Direct **Pin Slots 1–3** (hold to sustain) |
| **R + A / X / Y** *(Battle)* | Direct **Pin Slots 4–6** (hold to sustain) |
| **D-pad `↑`** *(Battle)* | Fire **Partner Badge** |
| **L + R** *(Battle)* | Trigger **Fusion** when charged |
| **B / ZL / L** *(Battle, hold while moving)* | Dodge / dash (`Slide`; `L` ignored when `R` is held) |
| **A / R / ZR** *(Menus / Overworld / Fusion)* | Confirm / virtual touch click & drag |
| **R3** *(outside Battle)* | Recenter virtual pointer |
  
if for some some reason the controls seem to not be working, like maybe not moving in the overworld, presso the left arrow
---

## Installation

Copy the `exefs/` folder (`subsdk9` and `main.npdm`) into the location for your platform:

### Modded Nintendo Switch (Atmosphère)

```text
sdmc:/atmosphere/contents/0100c1500b82e000/exefs/
├── subsdk9
└── main.npdm
```

### Ryujinx

1. Copy `exefs/subsdk9` and `exefs/main.npdm` into your Ryujinx mods folder:
   - **macOS:** `~/Library/Application Support/Ryujinx/mods/contents/0100c1500b82e000/TwewyControllerMod/exefs/`
   - **Windows:** `%APPDATA%\Ryujinx\mods\contents\0100c1500b82e000\TwewyControllerMod\exefs\`
   - **Linux:** `~/.config/Ryujinx/mods/contents/0100c1500b82e000/TwewyControllerMod/exefs/`
2. Right-click *The World Ends with You: Final Remix* in Ryujinx → **Manage Mods** and make sure **TwewyControllerMod** is checked.
3. Go to **Options → Settings → Input → Player 1** and set Controller Type to **Pro Controller** or **Joycon Pair**.
4. Launch the game.

---

## Building from Source

Requires **devkitPro** (`switch-dev`) installed at `/opt/devkitpro`.

```sh
export DEVKITPRO=/opt/devkitpro
export DEVKITARM=$DEVKITPRO/devkitARM
export DEVKITA64=$DEVKITPRO/devkitA64
export PATH="$DEVKITPRO/tools/bin:$DEVKITA64/bin:$PATH"

cd twewy-mod
make -j$(nproc 2>/dev/null || sysctl -n hw.ncpu)
```

Outputs are written to `twewy-mod/deploy/`:
- `subsdk9`
- `main.npdm` (Title ID: `0100c1500b82e000`)

---

## Disclaimer

This repository contains **no copyrighted game files, ROMs, ExeFS/RomFS dumps, or proprietary assets**. You must supply your own legally dumped copy of *The World Ends with You: Final Remix*.
