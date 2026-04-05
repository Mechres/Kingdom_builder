# Kingdom Builder Development Roadmap

This file tracks what has already been completed and what we plan to do next.

## Completed So Far

- [x] Decide to use C + raylib instead of a full game engine
- [x] Create a beginner-friendly project plan
- [x] Set up raylib build scripts for vcpkg + GCC
- [x] Add runtime DLL staging for Windows
- [x] Add one-command dev run script
- [x] Build the first playable prototype
- [x] Add an isometric grid renderer
- [x] Add pan and zoom camera controls
- [x] Add place/remove hut interaction
- [x] Add resource counters for food, wood, and stone
- [x] Add a 1-second simulation tick
- [x] Make hut placement consume resources
- [x] Add feedback messages for build actions
- [x] Add a basic villager system
- [x] Add villager home assignment
- [x] Add villager movement and wandering
- [x] Fix villager movement so they leave the hut area more clearly
- [x] Add a second building type: gatherer hut
- [x] Make gatherer huts produce food
- [x] Give villagers real jobs instead of only wandering
- [x] Assign villagers to gatherer huts
- [x] Make villager movement use task targets
- [x] Add simple job states: idle, gather, deliver, rest
- [x] Update the README with current build and run instructions
- [x] Update the game idea notes with a next-phase plan

## Current Prototype State

- The game runs from `scripts/dev-run.ps1`.
- The map is grid-based and rendered in an isometric style.
- The player can place huts, gatherer huts, and campfires.
- Huts and special buildings cost wood and stone.
- Gatherer huts generate food over time.
- Campfires provide a central settlement structure and storage capacity.
- Villagers exist as a simple population layer.
- Some villagers can now be assigned to gatherer huts and perform work cycles.
- The UI shows resources, population, storage, and build mode.
- **NEW:** Starvation warning appears when food cannot sustain the population.
- **NEW:** Stability meter tracks settlement morale (green/yellow/red) based on food, housing, and employment.
- **NEW:** Visual build menu buttons now switch between hut, gatherer hut, and campfire.
- **NEW:** Hovering the map shows a ghost preview for the selected building with valid/invalid placement colors.
- **NEW:** Grid collision rules now block placement on occupied tiles, villager-occupied tiles, and campfires placed too close together.
- **NEW:** Road build mode added (hotkey 4 + menu button) with place/remove and preview support.
- **NEW:** Bronze Age advance button click handling fixed so it works during normal play.
- **NEW:** Tooltips added for build menu buttons (cost/output) and hovered map tiles (building info/placement feedback).
- **NEW:** First age-up modal screen added; game pauses on Bronze Age transition until confirmed.
- **NEW:** Bronze/Iron unlock flow added with age-specific advancement requirements.
- **NEW:** Metal resource added with storage and HUD tracking.
- **NEW:** Mine building added (Bronze+), producing metal each tick.
- **NEW:** Tech requirements now gate age progression (Stone->Bronze and Bronze->Iron).

## Next Phase Plan

### Phase 1 - Make Villagers Useful

- [x] Add a basic storage system for delivered resources

### Phase 2 - Stone Age Economy

- [x] Add a campfire or town center
- [x] Add a real food consumption system
- [x] Add a starvation or low-food warning
- [x] Add a happiness or stability meter
- [x] Add a simple win/advance condition for the Stone Age

### Phase 3 - Better Building Flow

- [x] Add a build menu instead of using only 1 and 2 keys
- [x] Add building previews before placement
- [x] Add grid collision rules for building placement
- [x] Add roads or paths for better city planning
- [x] Add building tooltips with cost and output

### Phase 4 - Progression Systems

- [x] Add the first age-up screen
- [x] Add Bronze/Iron Age unlocks
- [x] Add a new resource such as metal
- [x] Add a new production building such as a mine or workshop
- [x] Add tech requirements for advancing ages

### Phase 5 - Polish

- [x] Improve UI layout and readability
- [ ] Add better art placeholders or icons
- [x] Add sound effects for build and resource actions
- [x] Add save and load
- [x] Add balancing pass for economy numbers

**Phase 5 Summary:**
- Added cleaner right-side settlement stats panel
- Implemented save/load (Ctrl+S / Ctrl+L) for persistence
- Audio hooks in place (awaiting WAV assets)
- Initial resource tuning complete (wood 18, gatherer cost 2)
- Economy now has upkeep and no longer snowballs from huts alone

### Phase 6 - Iron Age Content (Next)

- [x] Add a basic victory/end-game condition
- [x] Add new Iron Age buildings (workshop, etc.)
- [x] Add Iron Age unlocks and progression rewards
- [x] Add more depth to settlement economy at late game

**Phase 6 Status:**
- Victory condition: reach Iron Age + 36 population + 80% stability + 1 workshop
- Victory screen displays stats and celebration message
- Player can continue playing after victory or restart with R
- Workshops consume metal and contribute to stability

### Phase 7 - V4 Playtest & Release Gate

- [x] Add playtest package v2 script and artifacts flow
- [x] Define objective V4 release gates (performance, UX, save/load, balance, crash-free)
- [x] Document readiness checklist and bug capture path
- [x] Explicitly defer storefront/release promotion until asset quality target

## Long-Term Goal

- [ ] Reach a full cozy settlement loop from Stone Age to Modern Age
- [ ] Keep the game readable, relaxed, and small enough to finish
- [ ] Add enough progression that each age feels meaningfully different

## Suggested Working Rule

- Finish one small loop before adding the next system.
- Keep the prototype fun before expanding scope.
- Prefer simple systems that stack well over complex systems too early.
