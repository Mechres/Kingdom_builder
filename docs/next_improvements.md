# Next Improvements & Feature Ideas

This list captures the next set of priority tasks to enhance the **Kingdom Builder** prototype, focusing on visual feedback, simulation depth, and technical scalability.

## 1. Visual Feedback & "Juice"
*   **Floating Resource Text:** When resources are produced or spent, spawn floating text (e.g., "+3 Food", "-4 Wood") that drifts upward from the relevant tile.
*   **Building Tooltips (Enhanced):** Expand the current tooltip system to show detailed production rates (e.g., "+3 Food / tick") and maintenance costs.
*   **Placement Animations:** Add a subtle "squash and stretch" or "scale up" effect when a building is placed to make the interaction feel more responsive.
*   **Sprite Placeholder Integration:** Even with simple placeholder PNGs, transition from `DrawRectangle` to `DrawTexturePro` in `render.c` to prepare for final assets.

## 2. Simulation & AI Depth
*   **Physical Job Sites:** Require villagers to physically travel to and stand at a Gatherer Hut or Mine to generate resources, rather than just being "assigned" globally.
*   **Road Speed Multiplier:** Implement logic in `sim.c` that increases villager movement speed when their current position is on a `road` tile.
*   **A* Pathfinding:** Replace current linear movement with grid-based pathfinding so villagers navigate around buildings and prefer roads.
*   **Seasons & Events:** Introduce a simple "Winter" cycle where food production is halved, requiring players to build up storage via campfires.

## 3. Technical Scalability
*   **Data-Driven Building Definitions:** Move all building costs, descriptions, and requirements into a central `const BuildingDef` array to remove hardcoded `if/else` logic in `main.c`.
*   **Texture Cache:** Implement a simple system in `render.c` to load all PNGs once at startup and reference them by ID or Enum.
*   **UI Responsive Refactor:** Continue moving fixed-coordinate UI elements to the `GetAnchoredRect` system to ensure the HUD looks good at different resolutions.

## 4. Gameplay Balancing
*   **Stability Penalties:** If stability drops below a threshold (e.g., 20%), introduce negative effects like slower resource production or villagers leaving.
*   **Refinement Chains:** Add a multi-step process (e.g., Mine -> Ore -> Smelter -> Metal) to make the Iron Age feel more distinct from the Stone Age.
