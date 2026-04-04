# Kingdom Builder (C + raylib)

A beginner-friendly prototype setup for a cozy isometric city-builder.

## Current Status

- Beginner prototype complete.
- Playable features now include isometric grid rendering, camera controls, hut placement, resource counters, hut costs, and 1-second simulation ticks.
- One-command build/run flow is available through scripts in the scripts folder.

## What is included

- A minimal C starter in src/main.c
- Isometric grid rendering
- Hover highlight
- Place/remove huts
- Pan and zoom controls

## Controls

- Pan: W A S D or Arrow keys
- Zoom: Q (out), E (in)
- Place hut: Left click
- Remove hut: Right click
- Reset map: R
- Quit: Esc

## Build Notes (Windows)

You need raylib installed and available to your compiler.

Example with MinGW (flags may vary by your setup):

gcc src/main.c -o kingdom_builder -lraylib -lopengl32 -lgdi32 -lwinmm

Then run:

./kingdom_builder

If the linker fails, it means raylib is not installed or not in your compiler paths yet.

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

## Next Step

Next up: population simulation, villager states, home assignment, and simple production buildings.
