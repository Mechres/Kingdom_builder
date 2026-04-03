# Menu System Test Guide

## Quick Start
1. Launch the game: `build\kingdom_builder.exe`
2. You should see: "Press ESC to open menu system. (Ctrl+Q to quit)"

## Test Cases

### Test 1: Opening the Main Menu
- **Action**: Press `ESC` while in gameplay
- **Expected**: Dark overlay appears with "MAIN MENU" at top
- **Menu options should show**:
  - "B - Build Menu"
  - "] - Research Menu"  
  - "S - Settings"
  - "ESC - Close Menu"

### Test 2: Building Menu Selection
- **Action**: From Main Menu, press `B`
- **Expected**: Menu changes to show "BUILD MENU"
- **Should list 9 buildings**:
  1. Hut (4W, 2S)
  2. Gatherer (3W, 1S)
  3. Campfire (5W)
  4. Road (1W)
  5. Mine (6W, 4S)
  6. Workshop (5W, 3S, 4M)
  7. Tavern (6W, 2S, 2M)
  8. Smelter (8W, 5S)
  9. Barracks (8W, 4S, 2M)

### Test 3: Building Selection
- **Action**: From Build Menu, press `1` (for Hut)
- **Expected**: 
  - Menu closes automatically
  - Dark overlay disappears
  - Status message shows "Build mode activated (ESC to cancel)"
  - You return to gameplay in Hut build mode

### Test 4: Research Menu
- **Action**: Press `ESC` then `]` for Research Menu
- **Expected**: "RESEARCH MENU" appears showing:
  1. Advanced Farming (status depends on age/progress)
  2. Metalworking (status depends on age/progress)
  3. Defense (status depends on age/progress)

### Test 5: Research Activation
- **Action**: From Research Menu (in Bronze Age+), press `1`
- **Expected**: Menu closes, status shows "Started: Advanced Farming research"

### Test 6: ESC Key Behavior
- **Action 1**: Press `ESC` in gameplay → Opens Main Menu
- **Action 2**: Press `ESC` in Main Menu → Closes menu, back to gameplay
- **Action 3**: Press `ESC` in Build Menu → Closes menu, back to Main Menu (then ESC again to gameplay)
- **Expected**: Game never closes, ESC always navigates menus

### Test 7: Quit
- **Action**: Press `Ctrl+Q` at any time
- **Expected**: Game closes gracefully (only way to quit besides window X button)

### Test 8: Old Shortcuts Disabled
- **Action**: In gameplay, press `1` (old hut shortcut)
- **Expected**: Should activate Hut build mode (old behavior still works outside menu)
- **Action 2**: Press `ESC` to open menu, then try number keys
- **Expected**: Numbers should NOT work outside menus when menu system is active

### Test 9: Building Placement with Menu Closed
- **Action**: Close menu, press `1` for Hut mode, click on map
- **Expected**: Hut should place normally, no issues

### Test 10: Building Placement Disabled During Menu
- **Action**: Press `ESC`, then try to click on map to place building
- **Expected**: Nothing should happen, building placement is blocked while menu is open

---

## Known Behaviors
- ESC now NEVER closes the game (this was the bug that was fixed)
- Only Ctrl+Q quits the game (or window X button)
- Old number key shortcuts (1-6) still work in gameplay for quick access
- Numbers work differently in the Build Menu (select building instead of activating mode)
- Window close button (X) still works normally

## Build Status
- ✅ Builds with zero errors/warnings
- ✅ Game launches successfully
- ✅ Memory usage: ~95MB
- ✅ Ready for full testing

