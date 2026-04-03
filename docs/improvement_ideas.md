# Kingdom Builder - Improvement & Expansion Ideas

These suggestions are based on a review of the current prototype state (March 2026).

## 1. Technical & Architecture (High Priority)
As the project grows, the `main.c` file is becoming harder to manage.
*   **Modularization:** Split `main.c` into logical components:
    *   `src/sim.c` & `src/sim.h`: Resource logic, villager states, and tick-based updates.
    *   `src/render.c` & `src/render.h`: Isometric math, sprite/tile drawing, and camera.
    *   `src/ui.c` & `src/ui.h`: Menus, buttons, and HUD.
*   **Data-Driven Buildings:** Replace hardcoded `if/else` checks for costs and descriptions with a `BuildingDef` structure array. This makes adding new Ages much faster.
*   **Robust UI Scaling:** Move from fixed pixel coordinates to an anchored or percentage-based system to support different window sizes.

## 2. Gameplay & Simulation Depth
*   **Functional Roads:** Implement a "speed multiplier" so villagers move faster when walking on road tiles.
*   **Harvestable Entities:** Instead of automatic resource gain, place "Trees" and "Rocks" on the map. Villagers must travel to them, harvest, and return to a storage point.
*   **A* Pathfinding:** Transition from straight-line movement to grid-based pathfinding so villagers navigate around buildings and prefer roads.
*   **Refinement Chains:** Introduce multi-step production (e.g., Mine -> Ore -> Smelter -> Metal) to make later ages feel more complex and rewarding.

## 3. Visuals & "Cozy" Polish
*   **Sprite Assets:** Replace the current `DrawRectangleRounded` shapes with actual PNG sprites (stylized huts, trees, etc.).
*   **Particle Systems:** Add simple "smoke" for campfires, "dust" for building placement, and "sparkles" for level-ups/age-ups.
*   **Environmental Variety:** Add non-functional "fluff" tiles like grass tufts, flowers, or water edges during map generation to break up the flat grid.
*   **Animations:** Add a simple "squash and stretch" animation when villagers move or when a building is clicked.

## 4. Quality of Life (QoL)
*   **Undo/Redo:** A simple stack to undo the last building placement.
*   **Drag-to-Build:** Allow the player to click and drag to place multiple roads or walls at once.
*   **Settings Menu:** Volume sliders (once audio is added) and a toggle for "Grid Overlay" visibility.

---
