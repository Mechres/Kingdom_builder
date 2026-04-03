# Kingdom Builder - Project Status & Roadmap

## Recent Completions ✅

### 1. Research & Technology System
- **Research Activation:** Press `P` (Farming), `M` (Metalworking), or `D` (Defense) to begin research (Bronze Age+).
- **Progression:** Research completes in ~10 seconds (10 points per simulation tick).
- **Production Bonuses:**
    - **Advanced Farming:** Increases farmer bonus from +20% to +30% food production.
    - **Metalworking:** Increases miner bonus from +30% to +40% metal production.
    - **Defense:** Foundation laid for future barracks/militia bonuses.
- **UI:** New bottom-right Research Panel showing status (Locked/Researching/Done) and progress percentages.

### 2. Visual Polish & "Juice"
- **Floating Text System:** Real-time feedback for resource costs (e.g., "-4 Wood", "-2 Stone") when buildings are placed.
- **Placement Animations:** "Pop" scaling effect (0.5x to 1.0x) over 0.3s for all new buildings.
- **Sprite Integration:** Texture cache system loading 11 PNG assets; buildings now use actual graphics instead of simple rectangles.

### 3. Simulation & Atmosphere
- **Seasons & Events:** 4-season cycle (Spring, Summer, Fall, Winter) every 60 seconds.
- **Winter Impact:** 50% food production penalty and 5% stability reduction.
- **Stability Penalties:** Significant production penalties (up to 20%) when stability drops below 40% or 20%.

---

## Roadmap: What's Next? 🎯

### Near-term (High Impact)
1. **Combat/Defense System:**
    - Militia unit spawning from Barracks (consuming Metal).
    - Raid events (Bandits/Wild Animals) that attack the settlement.
    - Combat mechanics for militia to defend the perimeter.
2. **Trade Routes & Economics:**
    - Trading with caravans or neighboring AI settlements.
    - Price fluctuations for resources based on supply and demand.
3. **Monument Building:**
    - Late-game "Wonder" projects (e.g., Stone Henge, Grand Palace).
    - Permanent massive bonuses and new victory condition variations.

### Medium-term (Polish & Balance)
1. **Advanced Difficulty Modes:** Easy/Normal/Hard settings affecting event severity and resource scarcity.
2. **Expanded Random Events:** Natural disasters (Earthquakes, Floods) and positive festivals.
3. **Specialist UI Improvements:** Workforce composition breakdowns (e.g., number of Farmers vs. Miners) and unit labels.

### Quality of Life (QoL)
- **Drag-to-Build:** Click and drag to place multiple roads or walls.
- **Settings Menu:** Grid toggle and difficulty selector.
- **Undo/Redo:** Action history for building placement mistakes.
