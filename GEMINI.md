# Kingdom Builder - Development Context

This document provides essential information for working on the **Kingdom Builder** project, a C-based isometric city-builder using the `raylib` library.

## Project Overview

*   **Goal:** A cozy, isometric city-builder prototype.
*   **Technologies:** C (MinGW/GCC), raylib, vcpkg (dependency management), PowerShell (automation).
*   **Architecture:**
    *   `src/main.c`: Entry point, main game loop, and high-level input/state orchestration.
    *   `src/sim.c/h`: Core simulation logic, including villager AI, building systems, resource management, and save/load functionality.
    *   `src/render.c/h`: Isometric coordinate transformations (`GridToScreen`/`ScreenToGrid`), tile rendering, particle systems, and rendering helpers.
    *   `src/ui.c/h`: UI panels, HUD, tooltips, and game state screens (Age Up, Victory).
    *   `assets/`: Game assets, primarily PNG sprites in `assets/sprites/`.
    *   `build/`: Output directory for the executable and required DLLs.

## Building and Running

The project uses PowerShell scripts for automation. Ensure `gcc` (MinGW) and `vcpkg` are installed.

*   **One-Command Dev Run:** Build, stage DLLs, and launch the game.
    ```powershell
    ./scripts/dev-run.ps1
    ```
*   **Build Only:** Compiles the source files from `src/`.
    ```powershell
    ./scripts/build.ps1
    ```
*   **Stage Runtime:** Copies necessary `raylib` and system DLLs to the `build/` folder. Required after building if the `.exe` fails to launch.
    ```powershell
    ./scripts/stage-runtime.ps1
    ```

## Game Mechanics & Controls

*   **Isometric Grid:** 30x30 map (`MAP_W`, `MAP_H`).
*   **Buildings:** Huts (housing), Gatherers (food), Campfires (food/storage), Roads (paths), Mines (metal), Workshops (stability).
*   **Ages:** Stone Age -> Bronze Age -> Iron Age.
*   **Controls:**
    *   **Pan:** WASD or Arrow keys.
    *   **Zoom:** Q (out), E (in).
    *   **Build:** Left Click (based on selected `BuildMode`).
    *   **Remove:** Right Click.
    *   **Modes:** 1-6 keys for different building types.
    *   **System:** R (Reset), Ctrl+S (Save), Ctrl+L (Load).

## Development Conventions

*   **Code Style:** Procedural C. State is often passed as pointers to structs or arrays.
*   **Resource Management:** Resources (food, wood, stone, metal) are updated during "ticks" (1-second intervals).
*   **UI Layout:** Uses an anchoring system (`GetAnchoredRect`) for responsive positioning.
*   **Coordinate System:** 
    *   `TILE_W = 64.0f`, `TILE_H = 32.0f`.
    *   Isometric math: `worldX = (gridX - gridY) * (TILE_W * 0.5f)`, `worldY = (gridX + gridY) * (TILE_H * 0.5f)`.
*   **Testing:** Manual testing via `dev-run.ps1`. No automated test suite currently exists.

## Future Roadmap

*   Population simulation improvements (villager states, home assignment).
*   Advanced production buildings.
*   Enhanced visuals and animations.
