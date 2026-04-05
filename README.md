# Kingdom Builder (C + raylib)

Cozy isometric city-builder prototype with multi-age progression, economy chains, combat commands, world events, and mouse-centric UI.

## Current Status

- V2 and V3 roadmap work is implemented.
- Playable systems include:
  - Economy chain (`ore -> metal -> goods`)
  - Research + advanced branches
  - Building upgrades and meta progression perks
  - Combat waves with archetypes and command controls
  - Objective chains, onboarding flow, and balance scenario overlay

## Core Gameplay Features

- **Ages:** Stone -> Bronze -> Iron -> Medieval
- **Buildings:** housing, gatherers, roads, campfires, mines, smelters, workshops, taverns, barracks, monuments
- **Simulation:** villager jobs/policies, seasonal pressure, random world events
- **Combat:** militia vs barbarian variants, wave archetypes, rally/defense/target priority
- **Progression:** research, advanced upgrades, objective chains, coronation goal
- **Persistence:** gameplay save/load + schema safety, plus separate meta progression save

## Controls

### Camera and Placement

- Pan: `W A S D` or Arrow keys
- Zoom: `Q` (out), `E` (in)
- Place building: Left click
- Remove building: Right click
- Reset run: `R`

### UI and Menus

- Mouse-first quick buttons: **Build / Research / Save / Load / Settings**
- Pause/menu: `Esc`
- Difficulty selection: mouse click (keyboard still works)

### Research and Progression

- Standard research hotkeys: `P`, `M`, `D`
- Advanced research hotkeys: `L`, `K`, `U`, `T`
- Objective control: `O` (advance/switch when available)

### Combat Commands

- Toggle rally mode: `C` then `Ctrl + Left Click` to set rally point
- Toggle defense zone: `X` then `Alt + Left Click` to set center
- Target priority cycle: `Tab`

### Debug/Guidance

- Toggle balance scenario panel: `F3`
- Skip guided onboarding: `J`
- Hide onboarding hints: `H`
- Quit game: `Ctrl+Q`

## Build Script (vcpkg + gcc)

Use the provided PowerShell script from project root:

./scripts/build.ps1

If raylib is not installed yet in vcpkg, run:

./scripts/build.ps1 -InstallMissing

If you need a specific triplet, run for example:

./scripts/build.ps1 -Triplet x64-mingw-dynamic

## Runtime DLL Script (Fix Missing DLL Errors)

After build, copy required DLLs next to the exe:

./scripts/stage-runtime.ps1

With a specific triplet:

./scripts/stage-runtime.ps1 -Triplet x64-mingw-dynamic

Typical full flow:

./scripts/build.ps1 -Triplet x64-mingw-dynamic
./scripts/stage-runtime.ps1 -Triplet x64-mingw-dynamic

## One Command Dev Run

Build + stage DLLs + launch:

./scripts/dev-run.ps1

Use a specific triplet:

./scripts/dev-run.ps1 -Triplet x64-mingw-dynamic

Build and stage only (no launch):

./scripts/dev-run.ps1 -NoRun

## Release Prep (Build + Runtime Staging)

To prepare a distributable local build artifact:

`./scripts/release-prep.ps1`

With specific triplet/config:

`./scripts/release-prep.ps1 -Triplet x64-mingw-dynamic -Config Release`

## Playtest Package v2 (V4)

Prepare a tester-facing package + zip artifact:

`./scripts/playtest-package-v2.ps1 -Triplet x64-mingw-dynamic -Config Release`

This creates `build\playtest_v2\...` and `build\kingdom_builder_playtest_v2.zip`.
Objective V4 gates/checklist are tracked in `docs\v4_playtest_release_gates.md`.

## V3 Changelog Summary (Latest)

- Added biome/resource-cluster map variety (`forests`, `fertile lands`, `ore patches`).
- Added advanced research branches and tiered building upgrades.
- Added wave archetypes and barbarian variant diversity.
- Added objective chains with branching reward paths.
- Added onboarding v2, UI cohesion pass, palette pass, and stronger feedback/juice.
- Added meta progression with persistent legacy points and starter perks.
- Added in-game balance scenario scaffolding + debug panel (`F3`).

## V3 Playtest Checklist

### 1) Setup

1. Build and stage a tester-ready artifact:
   - `./scripts/release-prep.ps1 -Triplet x64-mingw-dynamic -Config Release`
2. Quick local iteration (optional for dev repro):
   - `./scripts/dev-run.ps1 -Triplet x64-mingw-dynamic`
3. Launch `build\kingdom_builder.exe` for the packaged playtest run.

### 2) Key Test Scenarios

- **Boot + Core Controls:** Launch, pan/zoom, place/remove buildings, reset (`R`), quit (`Esc`).
- **Economy Loop:** Validate resource spend/gain ticks while placing huts, gatherers, mines, workshops, roads.
- **Research Flow:** Reach Bronze/Medieval, trigger `P/M/D/L/K/U/T`, confirm completion effects.
- **Seasonal Pressure:** Run long enough to observe season changes and verify winter food/stability impact behavior.
- **Save/Load Reliability:** Use menu save/load and quick save/load paths; confirm state restoration.
- **Combat Variety:** Validate wave archetypes, command controls, and unit variant behavior.
- **UI Feedback:** Confirm placement, research, command, and objective notifications are clear and non-overlapping.

### 3) Bug Capture Format

Use this format for each issue:

- **Title:** Short action-oriented summary
- **Build:** commit/date + `x64-mingw-dynamic Release`
- **Environment:** OS + GPU (if relevant)
- **Steps to Reproduce:** numbered, deterministic steps
- **Expected Result:** what should happen
- **Actual Result:** what happened
- **Severity:** blocker / major / minor
- **Evidence:** screenshot/video/log snippet (if available)

## Next Step

Recommended next stage: external playtesting, balance iteration from collected reports, and then planning V4 content scope.

Storefront/release promotion work remains deferred until the project's visual asset quality target is met.
