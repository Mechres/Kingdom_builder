# C + raylib Beginner Plan

## Goal
Build a cozy city-builder prototype without a full game engine, using plain C and raylib.

## Suggested Project Structure

- src/main.c
- docs/raylib_beginner_plan.md
- README.md

## First 10 Tasks (In Order)

1. Open a window and run a stable game loop at 60 FPS.
2. Render an isometric grid and show tile hover feedback.
3. Add camera controls (pan and zoom).
4. Place and remove one building type (hut).
5. Add 3 resources: food, wood, stone.
6. Add production ticks (for example every 1 second).
7. Add 5 villagers with very simple states (idle, gather, deliver).
8. Add a minimal top bar UI showing resources and population.
9. Add a win condition: Stone Age settlement reached.
10. Save and load basic game state (resource counts and placed huts).

## Keep Scope Safe

- Build Stone Age only first.
- Keep villager AI simple state machines.
- Use colored shapes before art assets.
- Add one feature only after current loop feels fun.

## Definition of Done for Prototype

- Player can place huts on an isometric grid.
- Resources increase over time.
- Population count changes based on huts.
- Camera and controls feel smooth.
- The game runs without crashes for at least 10 minutes.
