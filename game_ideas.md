grid
# Kingdom Builder - Game Plan

## Status
- Beginner prototype is complete.
- Current playable focus: grid placement, isometric camera, resource counters, hut costs, and 1-second simulation ticks.

## 1) Vision
- A cozy isometric city-builder where the player guides a settlement from the Stone Age to the Modern Age.
- Focus on relaxed strategy, satisfying progression, and a living population.
- Grid-based building with clear readability and simple controls.

## 2) Core Pillars
- Cozy progression: low stress, steady growth, pleasant visuals/audio.
- Meaningful upgrades: each age unlocks new resources, buildings, and systems.
- Population simulation: villagers have basic needs, jobs, and homes.
- Clean city planning: grid placement, adjacency bonuses, and road flow.

## 3) Core Gameplay Loop
1. Gather resources (wood, stone, food).
2. Build/expand housing and production buildings.
3. Assign population to jobs.
4. Balance needs (food, shelter, happiness).
5. Reach age-up requirements.
6. Unlock new technologies and repeat loop at bigger scale.

## 4) Setting and Style
- Camera: isometric.
- World: grid-based map with buildable tiles and a few natural obstacles.
- Tone: cozy, warm colors, soft UI, peaceful music.

## 5) Progression Across Ages

### Stone Age
- Resources: berries, wood, stone.
- Buildings: huts, campfire, storage pit, gatherer hut.
- Goal: sustain first population and survive basic needs.

### Bronze/Iron Age
- Add farming, mines, tool workshop.
- Introduce roads and efficiency boosts.
- Goal: increase output and unlock larger population.

### Medieval/Industrial
- Add advanced production chains.
- New buildings: blacksmith, mill, factory.
- Goal: manage pollution/complexity while keeping citizens happy.

### Modern Age
- Add electricity and high-density housing.
- New buildings: power plants, apartments, services.
- Goal: optimize a thriving modern city while maintaining cozy identity.

## 6) Systems Breakdown

### Resources
- Base: food, wood, stone.
- Mid-game: metal, tools.
- Late-game: power, manufactured goods.

### Population
- Each villager has:
	- Home
	- Job
	- Basic need state (food/shelter)
- Growth tied to housing, food surplus, and happiness.

### Buildings
- Categories:
	- Housing
	- Production
	- Storage
	- Services
- Upgrades per age rather than replacing every building manually.

### Technology/Age Unlocks
- Unlock tree per age.
- Advance when requirements are met:
	- Population threshold
	- Resource stockpile
	- Key building(s) completed

## 7) MVP Scope (First Playable)
- One map.
- Stone Age only.
- 3 resources (food, wood, stone).
- 5-7 buildings.
- Basic villagers with jobs.
- Simple age-up trigger to next age placeholder.
- Save/load optional for MVP (recommended soon after).

## 8) Milestone Plan

### Milestone 1 - Prototype (1-2 weeks)
- Grid placement system.
- Isometric camera controls.
- Resource counters and tick-based production.

### Milestone 2 - Core Sim (2-4 weeks)
- Villager simulation (home/work cycle).
- Housing and needs.
- Basic UI panels and build menu.

### Milestone 3 - Stone Age Content (2-3 weeks)
- Building set and balancing pass.
- Goals/tutorial hints.
- First complete gameplay loop.

### Milestone 4 - Expansion Layer (3-5 weeks)
- Add next age with 3-5 new buildings.
- Tech unlock structure.
- Improved feedback, VFX, and audio polish.

## 9) Technical Plan (Engine-Agnostic)
- Data-driven definitions for:
	- Resources
	- Buildings
	- Jobs
	- Unlock requirements
- Keep simulation step separate from rendering.
- Start with simple pathfinding (grid BFS/A*).

## 10) Risks and Solutions
- Scope creep:
	- Solution: lock MVP to Stone Age only.
- Simulation complexity:
	- Solution: start with simplified villager states.
- Performance at larger population:
	- Solution: update NPC logic in intervals, not every frame.

## 11) Next Actions (This Week)
1. Choose engine and confirm target platform (PC first recommended).
2. Build a tiny test scene: grid + isometric camera + one placeable hut.
3. Implement 3-resource economy and UI counters.
4. Add 5 villagers with basic gather and deliver behavior.
5. Playtest and tune pacing before adding new ages.

## 12) Next Part Plan - Core Settlement Simulation

### Goal
- Turn the prototype into a real settlement simulator where buildings, population, and resources affect each other.

### Core Systems To Build Next
- Villagers that spawn from huts.
- Basic villager states: idle, gather, deliver, rest.
- Home assignment so huts support population.
- Food consumption so population creates pressure on the economy.
- Simple production buildings such as a berry gatherer and wood camp.
- Storage limits so resources matter more.

### Suggested Build Order
1. Add villager entities with position and state.
2. Spawn villagers from huts on a timer.
3. Give villagers simple movement and task logic.
4. Add one gather building and one delivery loop.
5. Make food drain based on population.
6. Add a basic happiness or stability meter.
7. Add an age-up condition for leaving the Stone Age.

### Milestone 5 - Population Prototype
- Villagers appear, move, and return home.
- Huts increase population capacity.
- Food is required to keep villagers alive.

### Milestone 6 - Stone Age Economy
- Add gatherer hut, storage, and campfire.
- Create a simple production chain.
- Balance income versus consumption.

### Milestone 7 - Age Transition Prototype
- Add a minimal tech/age-up screen.
- Unlock the next age when population and resources are high enough.
- Keep the content limited, but make the progression feel real.
