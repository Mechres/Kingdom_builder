#include "ui.h"
#include "render.h"
#include "config.h"
#include <stdio.h>

BuildMenuButtons InitializeBuildMenuButtons(void) {
    BuildMenuButtons buttons;
    buttons.hut = (Rectangle){28.0f, 150.0f, 96.0f, 28.0f};
    buttons.gatherer = (Rectangle){132.0f, 150.0f, 120.0f, 28.0f};
    buttons.campfire = (Rectangle){260.0f, 150.0f, 106.0f, 28.0f};
    buttons.road = (Rectangle){374.0f, 150.0f, 88.0f, 28.0f};
    buttons.mine = (Rectangle){470.0f, 150.0f, 76.0f, 28.0f};
    buttons.workshop = (Rectangle){554.0f, 150.0f, 112.0f, 28.0f};
    return buttons;
}

void DrawBuildMenuButtons(BuildMenuButtons buttons, BuildMode currentMode) {
    Color hutFill = (currentMode == BUILD_HUT) ? (Color){181, 118, 72, 255} : (Color){220, 206, 184, 255};
    Color gathererFill = (currentMode == BUILD_GATHERER) ? (Color){181, 118, 72, 255} : (Color){220, 206, 184, 255};
    Color campfireFill = (currentMode == BUILD_CAMPFIRE) ? (Color){181, 118, 72, 255} : (Color){220, 206, 184, 255};
    Color roadFill = (currentMode == BUILD_ROAD) ? (Color){181, 118, 72, 255} : (Color){220, 206, 184, 255};
    Color mineFill = (currentMode == BUILD_MINE) ? (Color){181, 118, 72, 255} : (Color){220, 206, 184, 255};
    Color workshopFill = (currentMode == BUILD_WORKSHOP) ? (Color){181, 118, 72, 255} : (Color){220, 206, 184, 255};
    
    DrawRectangleRounded(buttons.hut, 0.2f, 6, hutFill);
    DrawRectangleRounded(buttons.gatherer, 0.2f, 6, gathererFill);
    DrawRectangleRounded(buttons.campfire, 0.2f, 6, campfireFill);
    DrawRectangleRounded(buttons.road, 0.2f, 6, roadFill);
    DrawRectangleRounded(buttons.mine, 0.2f, 6, mineFill);
    DrawRectangleRounded(buttons.workshop, 0.2f, 6, workshopFill);
    
    DrawRectangleRoundedLines(buttons.hut, 0.2f, 6, (Color){96, 61, 33, 255});
    DrawRectangleRoundedLines(buttons.gatherer, 0.2f, 6, (Color){96, 61, 33, 255});
    DrawRectangleRoundedLines(buttons.campfire, 0.2f, 6, (Color){96, 61, 33, 255});
    DrawRectangleRoundedLines(buttons.road, 0.2f, 6, (Color){96, 61, 33, 255});
    DrawRectangleRoundedLines(buttons.mine, 0.2f, 6, (Color){96, 61, 33, 255});
    DrawRectangleRoundedLines(buttons.workshop, 0.2f, 6, (Color){96, 61, 33, 255});
    
    DrawText("1 Hut", 52, 155, 18, WHITE);
    DrawText("2 Gather", 148, 155, 18, WHITE);
    DrawText("3 Fire", 280, 155, 18, WHITE);
    DrawText("4 Road", 391, 155, 18, WHITE);
    DrawText("5 Mine", 483, 155, 18, WHITE);
    DrawText("6 Work", 582, 155, 18, WHITE);
}

void DrawResourcesPanel(int food, int wood, int stone, int metal, int storageCap, float stability, Age age, Season season, int screenWidth) {
    const char *ageName = (age == AGE_STONE) ? "Stone" : (age == AGE_BRONZE) ? "Bronze" : "Iron";
    const char *seasonName = (season == SEASON_SPRING) ? "Spring" : (season == SEASON_SUMMER) ? "Summer" : (season == SEASON_FALL) ? "Fall" : "Winter";
    Color seasonColor = (season == SEASON_WINTER) ? (Color){100, 150, 200, 255} : (Color){82, 66, 51, 255};
    
    DrawRectangle(16, 16, 680, 232, (Color){255, 251, 242, 220});
    DrawRectangleLines(16, 16, 680, 232, (Color){125, 98, 72, 255});
    
    DrawText("Kingdom Builder - Starter", 28, 28, 22, (Color){67, 49, 35, 255});
    DrawText("1 Hut | 2 Gatherer Hut | 3 Campfire | 4 Road | 5 Mine | 6 Workshop | LMB place | RMB remove | R reset", 28, 58, 16, (Color){82, 66, 51, 255});
    DrawText(TextFormat("Food: %d/%d   Wood: %d/%d   Stone: %d/%d   Metal: %d/%d", food, storageCap, wood, storageCap, stone, storageCap, metal, 50), 28, 88, 16, (Color){82, 66, 51, 255});
    
    DrawText("Stability:", 258, 116, 14, (Color){82, 66, 51, 255});
    float stabilityPercent = (stability / 100.0f) * 200.0f;
    Color stabilityColor = (stability >= 66.0f) ? GREEN : (stability >= 33.0f) ? YELLOW : RED;
    DrawRectangle(368, 118, 200, 12, (Color){200, 200, 200, 255});
    DrawRectangle(368, 118, (int)stabilityPercent, 12, stabilityColor);
    DrawText(TextFormat("%.0f%%", stability), 575, 116, 14, (Color){82, 66, 51, 255});
    
    DrawText(TextFormat("Age: %s | Season: %s", ageName, seasonName), 392, 116, 14, seasonColor);
    DrawText("Press 'S' for settings | 'E'/'Q' to zoom | 'H' for help", 28, 180, 12, (Color){125, 98, 72, 255});
}

void DrawResearchPanel(int advancedFarming, float farmingResearch, int metalworking, float metalResearch, int defense, float defenseResearch, Age age, int screenWidth, int screenHeight) {
    AnchorRect panel = GetAnchoredRect(ANCHOR_BOTTOM_RIGHT, -16, -16, 280, 120, screenWidth, screenHeight);
    int panelX = (int)panel.x;
    int panelY = (int)panel.y;
    
    DrawRectangle(panelX, panelY, 280, 120, (Color){255, 251, 242, 220});
    DrawRectangleLines(panelX, panelY, 280, 120, (Color){125, 98, 72, 255});
    
    DrawText("Research (P/M/D)", panelX + 12, panelY + 8, 14, (Color){67, 49, 35, 255});
    
    // Advanced Farming (requires Bronze+)
    if (age >= AGE_BRONZE) {
        Color farmColor = (advancedFarming == 2) ? (Color){100, 200, 100, 255} : (advancedFarming == 1) ? YELLOW : (Color){150, 150, 150, 255};
        const char *farmStatus = (advancedFarming == 2) ? "DONE" : (advancedFarming == 1) ? TextFormat("%.0f%%", farmingResearch) : "Locked";
        DrawText(TextFormat("Farming: %s", farmStatus), panelX + 12, panelY + 28, 12, farmColor);
    }
    
    // Metalworking (requires Bronze+)
    if (age >= AGE_BRONZE) {
        Color metalColor = (metalworking == 2) ? (Color){100, 200, 100, 255} : (metalworking == 1) ? YELLOW : (Color){150, 150, 150, 255};
        const char *metalStatus = (metalworking == 2) ? "DONE" : (metalworking == 1) ? TextFormat("%.0f%%", metalResearch) : "Locked";
        DrawText(TextFormat("Metalworking: %s", metalStatus), panelX + 12, panelY + 45, 12, metalColor);
    }
    
    // Defense (requires Medieval+)
    if (age >= AGE_MEDIEVAL) {
        Color defenseColor = (defense == 2) ? (Color){100, 200, 100, 255} : (defense == 1) ? YELLOW : (Color){150, 150, 150, 255};
        const char *defenseStatus = (defense == 2) ? "DONE" : (defense == 1) ? TextFormat("%.0f%%", defenseResearch) : "Locked";
        DrawText(TextFormat("Defense: %s", defenseStatus), panelX + 12, panelY + 62, 12, defenseColor);
    }
    
    DrawText("Press R to reset/new game", panelX + 12, panelY + 102, 10, (Color){125, 98, 72, 200});
}

void DrawSettlementStatsPanel(SettlementStats stats, BuildMode mode, int screenWidth, int screenHeight) {
    const char* modeNames[] = {"Hut", "Gatherer", "Campfire", "Road", "Mine", "Workshop", "Tavern", "Smelter"};
    const char* modeName = (mode >= 0 && mode < 8) ? modeNames[mode] : "Unknown";
    
    AnchorRect statsPanelAnchor = GetAnchoredRect(ANCHOR_TOP_RIGHT, -16, 16, 244, 232, screenWidth, screenHeight);
    int statsPanelX = (int)statsPanelAnchor.x;
    int statsPanelY = (int)statsPanelAnchor.y;
    int statsPanelW = (int)statsPanelAnchor.width;
    int statsPanelH = (int)statsPanelAnchor.height;
    
    DrawRectangle(statsPanelX, statsPanelY, statsPanelW, statsPanelH, (Color){255, 251, 242, 220});
    DrawRectangleLines(statsPanelX, statsPanelY, statsPanelW, statsPanelH, (Color){125, 98, 72, 255});
    
    DrawText("Settlement", statsPanelX + 12, statsPanelY + 12, 18, (Color){67, 49, 35, 255});
    DrawText(TextFormat("Huts: %d", stats.huts), statsPanelX + 12, statsPanelY + 42, 14, (Color){82, 66, 51, 255});
    DrawText(TextFormat("Gatherers: %d", stats.gatherers), statsPanelX + 12, statsPanelY + 62, 14, (Color){82, 66, 51, 255});
    DrawText(TextFormat("Campfires: %d", stats.campfires), statsPanelX + 12, statsPanelY + 82, 14, (Color){82, 66, 51, 255});
    DrawText(TextFormat("Roads: %d", stats.roads), statsPanelX + 12, statsPanelY + 102, 14, (Color){82, 66, 51, 255});
    DrawText(TextFormat("Mines: %d", stats.mines), statsPanelX + 12, statsPanelY + 122, 14, (Color){82, 66, 51, 255});
    DrawText(TextFormat("Workshops: %d", stats.workshops), statsPanelX + 12, statsPanelY + 142, 14, (Color){82, 66, 51, 255});
    DrawText(TextFormat("Working: %d", stats.workingGatherers), statsPanelX + 12, statsPanelY + 162, 14, (Color){82, 66, 51, 255});
    DrawText(TextFormat("Pop: %d/%d", stats.villagerCount, stats.population), statsPanelX + 12, statsPanelY + 182, 14, (Color){82, 66, 51, 255});
    DrawText(TextFormat("Mode: %s", modeName), statsPanelX + 12, statsPanelY + 202, 12, (Color){82, 66, 51, 255});
}

void DrawBuildMenuBar(void) {
    DrawRectangle(0, 0, 700, 190, (Color){255, 251, 242, 200});
    DrawLine(700, 0, 700, 190, (Color){125, 98, 72, 255});
}

void DrawMenuTooltip(const char* title, const char* body) {
    if (title == NULL || body == NULL) return;
    
    DrawRectangle(560, 56, 430, 58, (Color){255, 251, 242, 230});
    DrawRectangleLines(560, 56, 430, 58, (Color){125, 98, 72, 255});
    DrawText(title, 572, 64, 18, (Color){67, 49, 35, 255});
    DrawText(body, 572, 86, 14, (Color){82, 66, 51, 255});
}

void DrawTileTooltip(const char* tip, Vector2 mousePos, int screenW, int screenH) {
    if (tip == NULL || tip[0] == '\0') return;
    
    int tipW = 270;
    int tipH = 34;
    int tipX = (int)mousePos.x + 16;
    int tipY = (int)mousePos.y + 14;
    
    if (tipX + tipW > screenW - 10) {
        tipX = screenW - tipW - 10;
    }
    if (tipY + tipH > screenH - 10) {
        tipY = screenH - tipH - 10;
    }
    
    DrawRectangle(tipX, tipY, tipW, tipH, (Color){255, 251, 242, 230});
    DrawRectangleLines(tipX, tipY, tipW, tipH, (Color){125, 98, 72, 255});
    DrawText(tip, tipX + 10, tipY + 9, 14, (Color){82, 66, 51, 255});
}

void DrawStatusMessage(const char* msg) {
    if (msg == NULL || msg[0] == '\0') return;
    DrawText(msg, 560, 28, 20, (Color){67, 49, 35, 255});
}

void DrawStarvationWarning(bool isStarving, bool noFood, int food, int villagerCount, int screenHeight, int screenWidth) {
    if (isStarving && noFood) {
        DrawRectangle(16, screenHeight - 72, screenWidth - 32, 56, (Color){200, 50, 50, 220});
        DrawRectangleLines(16, screenHeight - 72, screenWidth - 32, 56, (Color){140, 30, 30, 255});
        DrawText("WARNING: NO FOOD!", 32, screenHeight - 56, 24, WHITE);
        DrawText("Your villagers are starving! Build gatherer huts to produce food.", 32, screenHeight - 28, 16, (Color){255, 240, 240, 255});
    } else if (isStarving) {
        DrawRectangle(16, screenHeight - 56, screenWidth - 32, 40, (Color){200, 120, 50, 220});
        DrawRectangleLines(16, screenHeight - 56, screenWidth - 32, 40, (Color){140, 80, 30, 255});
        DrawText(TextFormat("CRITICAL: Low on food (%d villagers, %d food)! Increase production to survive.", villagerCount, food), 32, screenHeight - 40, 16, (Color){82, 66, 51, 255});
    }
}

void DrawAgeAdvanceButton(Age currentAge, bool canAdvance, int screenW, int screenH) {
    if (!canAdvance) return;
    
    Rectangle advanceBtn = {(float)(screenW - 280), (float)(screenH - 80), 260.0f, 60.0f};
    DrawRectangleRounded(advanceBtn, 0.1f, 8, (Color){120, 180, 120, 255});
    DrawRectangleLinesEx(advanceBtn, 2.0f, (Color){60, 120, 60, 255});
    
    if (currentAge == AGE_STONE) {
        DrawText("ADVANCE TO BRONZE AGE", screenW - 265, screenH - 65, 18, (Color){255, 255, 255, 255});
        DrawText("Req: pop 15 and food/tick 10", screenW - 265, screenH - 38, 14, (Color){240, 240, 240, 255});
    } else {
        DrawText("ADVANCE TO IRON AGE", screenW - 265, screenH - 65, 18, (Color){255, 255, 255, 255});
        DrawText("Req: pop 24, metal 30, stability 65", screenW - 265, screenH - 38, 14, (Color){240, 240, 240, 255});
    }
}

void DrawAgeUpScreen(bool showScreen, const char* title, const char* subtitle, Rectangle continueBtn, int screenW, int screenH) {
    if (!showScreen) return;
    
    DrawRectangle(0, 0, screenW, screenH, (Color){24, 18, 14, 170});
    
    Rectangle panel = {(float)(screenW * 0.5f - 280.0f), (float)(screenH * 0.5f - 150.0f), 560.0f, 300.0f};
    DrawRectangleRounded(panel, 0.06f, 10, (Color){255, 248, 236, 250});
    DrawRectangleRoundedLines(panel, 0.06f, 10, (Color){125, 98, 72, 255});
    
    DrawText(title, (int)panel.x + 186, (int)panel.y + 26, 34, (Color){200, 150, 0, 255});
    DrawText(subtitle, (int)panel.x + 156, (int)panel.y + 76, 24, (Color){125, 98, 72, 255});
    DrawText("Your settlement can now grow into more advanced systems.", (int)panel.x + 56, (int)panel.y + 126, 18, (Color){82, 66, 51, 255});
    DrawText("Next unlocks: metal, mines, workshops, and deeper progression.", (int)panel.x + 40, (int)panel.y + 154, 18, (Color){82, 66, 51, 255});
    
    DrawRectangleRounded(continueBtn, 0.2f, 8, (Color){120, 180, 120, 255});
    DrawRectangleLinesEx(continueBtn, 2.0f, (Color){60, 120, 60, 255});
    DrawText("Continue", (int)continueBtn.x + 47, (int)continueBtn.y + 10, 22, (Color){255, 255, 255, 255});
    DrawText("(Enter/Space also works)", (int)panel.x + 170, (int)panel.y + 250, 15, (Color){125, 98, 72, 255});
}

void DrawVictoryScreen(bool hasWon, SettlementStats stats, int screenW, int screenH) {
    if (!hasWon) return;
    
    DrawRectangle(0, 0, screenW, screenH, (Color){20, 40, 20, 150});
    
    Rectangle victoryPanel = {(float)(screenW * 0.5f - 300.0f), (float)(screenH * 0.5f - 120.0f), 600.0f, 240.0f};
    DrawRectangleRounded(victoryPanel, 0.08f, 10, (Color){255, 250, 200, 255});
    DrawRectangleRoundedLines(victoryPanel, 0.08f, 10, (Color){200, 180, 0, 255});
    
    DrawText("VICTORY ACHIEVED!", (int)victoryPanel.x + 100, (int)victoryPanel.y + 30, 40, (Color){200, 150, 0, 255});
    DrawText("Your settlement has flourished into a grand civilization!", (int)victoryPanel.x + 40, (int)victoryPanel.y + 90, 20, (Color){125, 98, 72, 255});
    DrawText(TextFormat("Population: %d  |  Stability: 100%%  |  Age: Iron", stats.villagerCount), (int)victoryPanel.x + 50, (int)victoryPanel.y + 130, 18, (Color){82, 66, 51, 255});
    DrawText("Press R to start a new game, or continue building.", (int)victoryPanel.x + 60, (int)victoryPanel.y + 180, 16, (Color){82, 66, 51, 255});
}

// Menu system functions
void DrawMainMenu(int screenW, int screenH) {
    // Dark overlay
    DrawRectangle(0, 0, screenW, screenH, (Color){0, 0, 0, 150});
    
    // Menu panel
    int panelW = 350;
    int panelH = 280;
    int panelX = (screenW - panelW) / 2;
    int panelY = (screenH - panelH) / 2;
    
    DrawRectangle(panelX, panelY, panelW, panelH, (Color){255, 251, 242, 255});
    DrawRectangleLines(panelX, panelY, panelW, panelH, (Color){125, 98, 72, 255});
    
    // Title
    DrawText("MAIN MENU", panelX + 30, panelY + 20, 28, (Color){67, 49, 35, 255});
    
    // Menu options
    int optionY = panelY + 80;
    int optionSpacing = 50;
    
    // B - Build
    Color buildColor = IsKeyDown(KEY_B) ? (Color){181, 118, 72, 255} : (Color){100, 100, 100, 255};
    DrawText("B - BUILD", panelX + 30, optionY, 20, buildColor);
    DrawText("Select and place buildings", panelX + 50, optionY + 25, 14, (Color){82, 66, 51, 255});
    
    // R - Research
    optionY += optionSpacing;
    Color researchColor = IsKeyDown(KEY_R) ? (Color){181, 118, 72, 255} : (Color){100, 100, 100, 255};
    DrawText("R - RESEARCH", panelX + 30, optionY, 20, researchColor);
    DrawText("Develop new technologies", panelX + 50, optionY + 25, 14, (Color){82, 66, 51, 255});
    
    // S - Settings
    optionY += optionSpacing;
    Color settingsColor = IsKeyDown(KEY_S) ? (Color){181, 118, 72, 255} : (Color){100, 100, 100, 255};
    DrawText("S - SETTINGS", panelX + 30, optionY, 20, settingsColor);
    DrawText("Game options and toggles", panelX + 50, optionY + 25, 14, (Color){82, 66, 51, 255});
    
    // Instructions
    DrawText("ESC - Close Menu", panelX + 30, panelY + panelH - 40, 12, (Color){125, 98, 72, 255});
}

void DrawBuildMenu(Age currentAge, int screenW, int screenH) {
    // Dark overlay
    DrawRectangle(0, 0, screenW, screenH, (Color){0, 0, 0, 150});
    
    // Menu panel (even taller for 10 buildings)
    int panelW = 400;
    int panelH = 550;
    int panelX = (screenW - panelW) / 2;
    int panelY = (screenH - panelH) / 2;
    
    DrawRectangle(panelX, panelY, panelW, panelH, (Color){255, 251, 242, 255});
    DrawRectangleLines(panelX, panelY, panelW, panelH, (Color){125, 98, 72, 255});
    
    // Title
    DrawText("BUILDINGS", panelX + 30, panelY + 15, 24, (Color){67, 49, 35, 255});
    
    int itemY = panelY + 55;
    int itemSpacing = 45;
    int itemX = panelX + 30;
    
    // Building list with costs
    struct { int key; const char* name; const char* cost; int reqAge; } buildings[] = {
        {KEY_ONE, "Hut", "4W, 2S", AGE_STONE},
        {KEY_TWO, "Gatherer", "3W, 1S", AGE_STONE},
        {KEY_THREE, "Campfire", "5W", AGE_STONE},
        {KEY_FOUR, "Road", "1W", AGE_STONE},
        {KEY_FIVE, "Mine", "6W, 4S", AGE_STONE},
        {KEY_SIX, "Workshop", "5W, 3S, 4M", AGE_BRONZE},
        {KEY_SEVEN, "Tavern", "6W, 2S, 2M", AGE_BRONZE},
        {KEY_EIGHT, "Smelter", "8W, 5S", AGE_BRONZE},
        {KEY_NINE, "Barracks", "8W, 4S, 2M", AGE_MEDIEVAL},
        {KEY_ZERO, "Monument", "50W, 50S, 10M", AGE_IRON}
    };
    
    for (int i = 0; i < 10; i++) {
        // Check if building is available
        bool available = (currentAge >= buildings[i].reqAge);
        Color textColor = available ? (Color){82, 66, 51, 255} : (Color){150, 150, 150, 255};
        Color keyColor = IsKeyDown(buildings[i].key) ? (Color){181, 118, 72, 255} : textColor;
        
        // Draw key and name
        const char *keyStr = i == 9 ? "0" : TextFormat("%d", i + 1);
        DrawText(keyStr, itemX, itemY, 16, keyColor);
        DrawText(TextFormat("- %s", buildings[i].name), itemX + 30, itemY, 16, textColor);
        
        // Draw cost
        DrawText(buildings[i].cost, itemX + 200, itemY, 13, (Color){100, 100, 100, 255});
        
        itemY += itemSpacing;
    }
    
    // Instructions
    DrawText("ESC - Back to Menu | LMB place | RMB remove", panelX + 20, panelY + panelH - 30, 11, (Color){125, 98, 72, 255});
}

void DrawResearchMenu(int advancedFarming, int metalworking, int defense, Age currentAge, int screenW, int screenH) {
    // Dark overlay
    DrawRectangle(0, 0, screenW, screenH, (Color){0, 0, 0, 150});
    
    // Menu panel
    int panelW = 400;
    int panelH = 280;
    int panelX = (screenW - panelW) / 2;
    int panelY = (screenH - panelH) / 2;
    
    DrawRectangle(panelX, panelY, panelW, panelH, (Color){255, 251, 242, 255});
    DrawRectangleLines(panelX, panelY, panelW, panelH, (Color){125, 98, 72, 255});
    
    // Title
    DrawText("RESEARCH", panelX + 30, panelY + 15, 24, (Color){67, 49, 35, 255});
    
    int itemY = panelY + 60;
    int itemSpacing = 60;
    
    // Research items
    struct { int key; const char* name; int* status; int reqAge; } research[] = {
        {KEY_ONE, "Advanced Farming", &advancedFarming, AGE_BRONZE},
        {KEY_TWO, "Metalworking", &metalworking, AGE_BRONZE},
        {KEY_THREE, "Defense", &defense, AGE_MEDIEVAL}
    };
    
    for (int i = 0; i < 3; i++) {
        bool available = (currentAge >= research[i].reqAge);
        Color keyColor = IsKeyDown(research[i].key) ? (Color){181, 118, 72, 255} : (Color){82, 66, 51, 255};
        
        // Key and name
        DrawText(TextFormat("%d - %s", i + 1, research[i].name), 30 + panelX, itemY, 16, keyColor);
        
        // Status
        Color statusColor;
        const char* statusText;
        
        if (!available) {
            statusColor = (Color){150, 150, 150, 255};
            statusText = "Locked";
        } else if (*research[i].status == 0) {
            statusColor = (Color){150, 150, 150, 255};
            statusText = "Available";
        } else if (*research[i].status == 1) {
            statusColor = YELLOW;
            statusText = "In Progress";
        } else {
            statusColor = (Color){100, 200, 100, 255};
            statusText = "Complete";
        }
        
        DrawText(statusText, 250 + panelX, itemY, 14, statusColor);
        
        itemY += itemSpacing;
    }
    
    // Instructions
    DrawText("Press number to activate research", panelX + 30, panelY + panelH - 35, 12, (Color){125, 98, 72, 255});
    DrawText("ESC - Back to Menu", panelX + 30, panelY + panelH - 20, 12, (Color){125, 98, 72, 255});
}

void DrawMenuSettings(int screenW, int screenH) {
    // Dark overlay
    DrawRectangle(0, 0, screenW, screenH, (Color){0, 0, 0, 150});
    
    // Menu panel
    int panelW = 350;
    int panelH = 300;
    int panelX = (screenW - panelW) / 2;
    int panelY = (screenH - panelH) / 2;
    
    DrawRectangle(panelX, panelY, panelW, panelH, (Color){255, 251, 242, 255});
    DrawRectangleLines(panelX, panelY, panelW, panelH, (Color){125, 98, 72, 255});
    
    // Title
    DrawText("SETTINGS", panelX + 30, panelY + 20, 24, (Color){67, 49, 35, 255});
    
    int itemY = panelY + 70;
    int itemSpacing = 50;
    
    // Settings options (for future)
    DrawText("Coming Soon", panelX + 30, itemY, 16, (Color){100, 100, 100, 255});
    DrawText("- Graphics", panelX + 40, itemY + 28, 14, (Color){125, 98, 72, 255});
    DrawText("- Audio", panelX + 40, itemY + 50, 14, (Color){125, 98, 72, 255});
    DrawText("- Difficulty", panelX + 40, itemY + 72, 14, (Color){125, 98, 72, 255});
    
    // Instructions
    DrawText("ESC - Back to Menu", panelX + 30, panelY + panelH - 30, 12, (Color){125, 98, 72, 255});
}

MenuState HandleMenuInput(MenuState currentMenu) {
    // From main menu
    if (currentMenu == MENU_MAIN) {
        if (IsKeyPressed(KEY_B)) return MENU_BUILD;
        if (IsKeyPressed(KEY_RIGHT_BRACKET)) return MENU_RESEARCH;  // Using ] for research in menu (R is taken)
        if (IsKeyPressed(KEY_S)) return MENU_SETTINGS;
    }
    
    return currentMenu;
}

void InitializeUI(void) {
    // Initialize any UI-related resources here
    // Currently empty, but reserved for future initialization
}
