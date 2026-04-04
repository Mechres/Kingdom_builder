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
    // Modern dark theme buttons
    Color hutFill = (currentMode == BUILD_HUT) ? (Color){255, 200, 80, 255} : (Color){60, 55, 50, 220};
    Color gathererFill = (currentMode == BUILD_GATHERER) ? (Color){255, 200, 80, 255} : (Color){60, 55, 50, 220};
    Color campfireFill = (currentMode == BUILD_CAMPFIRE) ? (Color){255, 200, 80, 255} : (Color){60, 55, 50, 220};
    Color roadFill = (currentMode == BUILD_ROAD) ? (Color){255, 200, 80, 255} : (Color){60, 55, 50, 220};
    Color mineFill = (currentMode == BUILD_MINE) ? (Color){255, 200, 80, 255} : (Color){60, 55, 50, 220};
    Color workshopFill = (currentMode == BUILD_WORKSHOP) ? (Color){255, 200, 80, 255} : (Color){60, 55, 50, 220};
    
    // Gold borders for active, muted for inactive
    Color hutBorder = (currentMode == BUILD_HUT) ? (Color){200, 150, 80, 255} : (Color){100, 90, 80, 200};
    Color gathererBorder = (currentMode == BUILD_GATHERER) ? (Color){200, 150, 80, 255} : (Color){100, 90, 80, 200};
    Color campfireBorder = (currentMode == BUILD_CAMPFIRE) ? (Color){200, 150, 80, 255} : (Color){100, 90, 80, 200};
    Color roadBorder = (currentMode == BUILD_ROAD) ? (Color){200, 150, 80, 255} : (Color){100, 90, 80, 200};
    Color mineBorder = (currentMode == BUILD_MINE) ? (Color){200, 150, 80, 255} : (Color){100, 90, 80, 200};
    Color workshopBorder = (currentMode == BUILD_WORKSHOP) ? (Color){200, 150, 80, 255} : (Color){100, 90, 80, 200};
    
    DrawRectangleRounded(buttons.hut, 0.2f, 6, hutFill);
    DrawRectangleRounded(buttons.gatherer, 0.2f, 6, gathererFill);
    DrawRectangleRounded(buttons.campfire, 0.2f, 6, campfireFill);
    DrawRectangleRounded(buttons.road, 0.2f, 6, roadFill);
    DrawRectangleRounded(buttons.mine, 0.2f, 6, mineFill);
    DrawRectangleRounded(buttons.workshop, 0.2f, 6, workshopFill);
    
    DrawRectangleRoundedLines(buttons.hut, 0.2f, 6, hutBorder);
    DrawRectangleRoundedLines(buttons.gatherer, 0.2f, 6, gathererBorder);
    DrawRectangleRoundedLines(buttons.campfire, 0.2f, 6, campfireBorder);
    DrawRectangleRoundedLines(buttons.road, 0.2f, 6, roadBorder);
    DrawRectangleRoundedLines(buttons.mine, 0.2f, 6, mineBorder);
    DrawRectangleRoundedLines(buttons.workshop, 0.2f, 6, workshopBorder);
    
    // Text color: bright when selected, muted when not
    Color textColor = (Color){200, 200, 200, 255};
    Color textMuted = (Color){140, 140, 140, 200};
    
    DrawText("1 Hut", 52, 155, 16, (currentMode == BUILD_HUT) ? WHITE : textMuted);
    DrawText("2 Gather", 148, 155, 16, (currentMode == BUILD_GATHERER) ? WHITE : textMuted);
    DrawText("3 Fire", 280, 155, 16, (currentMode == BUILD_CAMPFIRE) ? WHITE : textMuted);
    DrawText("4 Road", 391, 155, 16, (currentMode == BUILD_ROAD) ? WHITE : textMuted);
    DrawText("5 Mine", 483, 155, 16, (currentMode == BUILD_MINE) ? WHITE : textMuted);
    DrawText("6 Work", 582, 155, 16, (currentMode == BUILD_WORKSHOP) ? WHITE : textMuted);
}

void DrawResourcesPanel(int food, int wood, int stone, int metal, int storageCap, float stability, Age age, Season season, int screenWidth) {
    const char *ageName = (age == AGE_STONE) ? "STONE AGE" : (age == AGE_BRONZE) ? "BRONZE AGE" : (age == AGE_IRON) ? "IRON AGE" : "MEDIEVAL";
    const char *seasonName = (season == SEASON_SPRING) ? "Spring" : (season == SEASON_SUMMER) ? "Summer" : (season == SEASON_FALL) ? "Fall" : "Winter";
    Color seasonColor = (season == SEASON_WINTER) ? (Color){100, 150, 200, 255} : (Color){82, 66, 51, 255};
    
    // Modern gradient background panel
    DrawRectangle(16, 16, 680, 108, (Color){40, 35, 30, 240});
    DrawRectangle(16, 16, 680, 4, (Color){200, 150, 80, 255});
    DrawRectangleLines(16, 16, 680, 108, (Color){150, 120, 80, 200});
    
    // Title with better spacing
    DrawText("KINGDOM BUILDER", 28, 26, 20, (Color){255, 200, 100, 255});
    
    // Age and Season on same line, right-aligned
    int ageLen = TextLength(TextFormat("Age: %s | Season: %s", ageName, seasonName));
    DrawText(TextFormat("Age: %s | Season: %s", ageName, seasonName), 680 - ageLen - 20, 30, 12, seasonColor);
    
    // Resource display with better organization
    int resY = 56;
    int resSpacing = 150;
    int resX = 28;
    
    // Food (Green icon indicator)
    DrawCircle(resX + 8, resY + 2, 4, (Color){100, 200, 100, 255});
    DrawText(TextFormat("Food: %d/%d", food, storageCap), resX + 16, resY - 2, 14, 
        food < storageCap * 0.3f ? (Color){255, 100, 100, 255} : (Color){200, 200, 200, 255});
    
    // Wood (Brown icon indicator)
    DrawCircle(resX + resSpacing + 8, resY + 2, 4, (Color){180, 140, 80, 255});
    DrawText(TextFormat("Wood: %d/%d", wood, storageCap), resX + resSpacing + 16, resY - 2, 14, (Color){200, 200, 200, 255});
    
    // Stone (Gray icon indicator)
    DrawCircle(resX + resSpacing * 2 + 8, resY + 2, 4, (Color){140, 140, 140, 255});
    DrawText(TextFormat("Stone: %d/%d", stone, storageCap), resX + resSpacing * 2 + 16, resY - 2, 14, (Color){200, 200, 200, 255});
    
    // Metal (Yellow icon indicator)
    DrawCircle(resX + resSpacing * 3 + 8, resY + 2, 4, (Color){255, 220, 100, 255});
    DrawText(TextFormat("Metal: %d/50", metal), resX + resSpacing * 3 + 16, resY - 2, 14, (Color){200, 200, 200, 255});
    
    // Stability bar (improved visual)
    int stabilityX = resX;
    int stabilityY = resY + 24;
    DrawText("Stability:", stabilityX, stabilityY - 2, 12, (Color){180, 180, 180, 255});
    
    float stabilityPercent = (stability / 100.0f) * 250.0f;
    Color stabilityColor = (stability >= 66.0f) ? (Color){100, 200, 100, 255} : 
                          (stability >= 33.0f) ? (Color){255, 200, 80, 255} : 
                          (Color){255, 80, 80, 255};
    
    DrawRectangle(stabilityX + 90, stabilityY + 2, 250, 14, (Color){60, 55, 50, 200});
    DrawRectangle(stabilityX + 90, stabilityY + 2, (int)stabilityPercent, 14, stabilityColor);
    DrawRectangleLines(stabilityX + 90, stabilityY + 2, 250, 14, (Color){150, 120, 80, 150});
    DrawText(TextFormat("%.0f%%", stability), stabilityX + 350, stabilityY, 12, (Color){180, 180, 180, 255});
}

void DrawResearchPanel(int advancedFarming, float farmingResearch, int metalworking, float metalResearch, int defense, float defenseResearch, Age age, int screenWidth, int screenHeight) {
    AnchorRect panel = GetAnchoredRect(ANCHOR_BOTTOM_RIGHT, -16, -16, 300, 130, screenWidth, screenHeight);
    int panelX = (int)panel.x;
    int panelY = (int)panel.y;
    
    // Modern dark panel
    DrawRectangle(panelX, panelY, 300, 130, (Color){40, 35, 30, 240});
    DrawRectangle(panelX, panelY, 300, 3, (Color){200, 150, 80, 255});
    DrawRectangleLines(panelX, panelY, 300, 130, (Color){150, 120, 80, 200});
    
    DrawText("RESEARCH (P/M/D)", panelX + 12, panelY + 8, 13, (Color){255, 200, 100, 255});
    
    int y = panelY + 28;
    int spacing = 17;
    
    // Advanced Farming (requires Bronze+)
    if (age >= AGE_BRONZE) {
        Color farmColor = (advancedFarming == 2) ? (Color){100, 200, 100, 255} : (advancedFarming == 1) ? (Color){255, 200, 80, 255} : (Color){120, 120, 120, 200};
        const char *farmStatus = (advancedFarming == 2) ? "✓" : (advancedFarming == 1) ? TextFormat("%.0f%%", farmingResearch) : "-";
        DrawCircle(panelX + 16, y + 5, 3, farmColor);
        DrawText(TextFormat("Farming: %s", farmStatus), panelX + 26, y, 11, farmColor);
    } else {
        DrawCircle(panelX + 16, y + 5, 3, (Color){100, 100, 100, 150});
        DrawText("Farming: Locked", panelX + 26, y, 11, (Color){100, 100, 100, 150});
    }
    
    y += spacing;
    
    // Metalworking (requires Bronze+)
    if (age >= AGE_BRONZE) {
        Color metalColor = (metalworking == 2) ? (Color){100, 200, 100, 255} : (metalworking == 1) ? (Color){255, 200, 80, 255} : (Color){120, 120, 120, 200};
        const char *metalStatus = (metalworking == 2) ? "✓" : (metalworking == 1) ? TextFormat("%.0f%%", metalResearch) : "-";
        DrawCircle(panelX + 16, y + 5, 3, metalColor);
        DrawText(TextFormat("Metal: %s", metalStatus), panelX + 26, y, 11, metalColor);
    } else {
        DrawCircle(panelX + 16, y + 5, 3, (Color){100, 100, 100, 150});
        DrawText("Metal: Locked", panelX + 26, y, 11, (Color){100, 100, 100, 150});
    }
    
    y += spacing;
    
    // Defense (requires Medieval+)
    if (age >= AGE_MEDIEVAL) {
        Color defenseColor = (defense == 2) ? (Color){100, 200, 100, 255} : (defense == 1) ? (Color){255, 200, 80, 255} : (Color){120, 120, 120, 200};
        const char *defenseStatus = (defense == 2) ? "✓" : (defense == 1) ? TextFormat("%.0f%%", defenseResearch) : "-";
        DrawCircle(panelX + 16, y + 5, 3, defenseColor);
        DrawText(TextFormat("Defense: %s", defenseStatus), panelX + 26, y, 11, defenseColor);
    } else {
        DrawCircle(panelX + 16, y + 5, 3, (Color){100, 100, 100, 150});
        DrawText("Defense: Locked", panelX + 26, y, 11, (Color){100, 100, 100, 150});
    }
}

void DrawSettlementStatsPanel(SettlementStats stats, BuildMode mode, int screenWidth, int screenHeight) {
    const char* modeNames[] = {"Hut", "Gatherer", "Campfire", "Road", "Mine", "Workshop", "Tavern", "Smelter"};
    const char* modeName = (mode >= 0 && mode < 8) ? modeNames[mode] : "Unknown";
    
    AnchorRect statsPanelAnchor = GetAnchoredRect(ANCHOR_TOP_RIGHT, -16, 138, 244, 260, screenWidth, screenHeight);
    int statsPanelX = (int)statsPanelAnchor.x;
    int statsPanelY = (int)statsPanelAnchor.y;
    int statsPanelW = (int)statsPanelAnchor.width;
    int statsPanelH = (int)statsPanelAnchor.height;
    
    // Modern dark panel with accent
    DrawRectangle(statsPanelX, statsPanelY, statsPanelW, statsPanelH, (Color){40, 35, 30, 240});
    DrawRectangle(statsPanelX, statsPanelY, statsPanelW, 3, (Color){200, 150, 80, 255});
    DrawRectangleLines(statsPanelX, statsPanelY, statsPanelW, statsPanelH, (Color){150, 120, 80, 200});
    
    // Title
    DrawText("SETTLEMENT", statsPanelX + 12, statsPanelY + 10, 13, (Color){255, 200, 100, 255});
    
    // Building stats with icons (small circles)
    int y = statsPanelY + 32;
    int spacing = 16;
    
    DrawCircle(statsPanelX + 16, y + 5, 3, (Color){210, 180, 140, 200});
    DrawText(TextFormat("Huts: %d", stats.huts), statsPanelX + 26, y, 11, (Color){200, 200, 200, 255});
    
    y += spacing;
    DrawCircle(statsPanelX + 16, y + 5, 3, (Color){180, 140, 80, 200});
    DrawText(TextFormat("Gatherers: %d", stats.gatherers), statsPanelX + 26, y, 11, (Color){200, 200, 200, 255});
    
    y += spacing;
    DrawCircle(statsPanelX + 16, y + 5, 3, (Color){255, 150, 80, 200});
    DrawText(TextFormat("Fires: %d", stats.campfires), statsPanelX + 26, y, 11, (Color){200, 200, 200, 255});
    
    y += spacing;
    DrawCircle(statsPanelX + 16, y + 5, 3, (Color){160, 160, 160, 200});
    DrawText(TextFormat("Roads: %d", stats.roads), statsPanelX + 26, y, 11, (Color){200, 200, 200, 255});
    
    y += spacing;
    DrawCircle(statsPanelX + 16, y + 5, 3, (Color){100, 100, 100, 200});
    DrawText(TextFormat("Mines: %d", stats.mines), statsPanelX + 26, y, 11, (Color){200, 200, 200, 255});
    
    y += spacing;
    DrawCircle(statsPanelX + 16, y + 5, 3, (Color){200, 120, 80, 200});
    DrawText(TextFormat("Shops: %d", stats.workshops), statsPanelX + 26, y, 11, (Color){200, 200, 200, 255});
    
    // Separator line
    y += 18;
    DrawLine(statsPanelX + 12, y, statsPanelX + statsPanelW - 12, y, (Color){100, 90, 80, 150});
    
    // Population stats
    y += 12;
    DrawCircle(statsPanelX + 16, y + 5, 3, (Color){150, 200, 100, 200});
    DrawText(TextFormat("Active: %d/%d", stats.villagerCount, stats.population), statsPanelX + 26, y, 11, 
        stats.villagerCount < stats.population ? (Color){255, 200, 100, 255} : (Color){150, 200, 100, 255});
    
    y += spacing;
    DrawCircle(statsPanelX + 16, y + 5, 3, (Color){200, 180, 100, 200});
    DrawText(TextFormat("Working: %d", stats.workingGatherers), statsPanelX + 26, y, 11, (Color){200, 200, 200, 255});
    
    y += spacing;
    DrawText(TextFormat("Mode: %s", modeName), statsPanelX + 12, y + 4, 10, (Color){200, 150, 80, 255});
}

void DrawBuildMenuBar(void) {
    DrawRectangle(0, 0, 700, 190, (Color){255, 251, 242, 200});
    DrawLine(700, 0, 700, 190, (Color){125, 98, 72, 255});
}

void DrawMenuTooltip(const char* title, const char* body) {
    if (title == NULL || body == NULL) return;
    
    // Modern dark tooltip
    DrawRectangle(560, 56, 430, 58, (Color){40, 35, 30, 245});
    DrawRectangle(560, 56, 430, 3, (Color){200, 150, 80, 255});
    DrawRectangleLines(560, 56, 430, 58, (Color){150, 120, 80, 200});
    DrawText(title, 572, 64, 16, (Color){255, 200, 100, 255});
    DrawText(body, 572, 86, 13, (Color){180, 180, 180, 255});
}

void DrawTileTooltip(const char* tip, Vector2 mousePos, int screenW, int screenH) {
    if (tip == NULL || tip[0] == '\0') return;
    
    int tipW = 280;
    int tipH = 38;
    int tipX = (int)mousePos.x + 16;
    int tipY = (int)mousePos.y + 14;
    
    if (tipX + tipW > screenW - 10) {
        tipX = screenW - tipW - 10;
    }
    if (tipY + tipH > screenH - 10) {
        tipY = screenH - tipH - 10;
    }
    
    // Modern dark tooltip
    DrawRectangle(tipX, tipY, tipW, tipH, (Color){40, 35, 30, 245});
    DrawRectangle(tipX, tipY, tipW, 3, (Color){200, 150, 80, 255});
    DrawRectangleLines(tipX, tipY, tipW, tipH, (Color){150, 120, 80, 200});
    DrawText(tip, tipX + 12, tipY + 10, 13, (Color){200, 200, 200, 255});
}

void DrawStatusMessage(const char* msg) {
    if (msg == NULL || msg[0] == '\0') return;
    DrawText(msg, 560, 28, 18, (Color){255, 200, 100, 255});
}

void DrawStarvationWarning(bool isStarving, bool noFood, int food, int villagerCount, int screenHeight, int screenWidth) {
    if (isStarving && noFood) {
        // Critical alert styling
        DrawRectangle(16, screenHeight - 72, screenWidth - 32, 56, (Color){139, 40, 40, 240});
        DrawRectangle(16, screenHeight - 72, screenWidth - 32, 3, (Color){255, 100, 100, 255});
        DrawRectangleLines(16, screenHeight - 72, screenWidth - 32, 56, (Color){200, 80, 80, 200});
        DrawText("⚠ WARNING: NO FOOD!", 32, screenHeight - 56, 22, (Color){255, 150, 150, 255});
        DrawText("Your villagers are starving! Build gatherer huts immediately to produce food.", 32, screenHeight - 28, 14, (Color){255, 200, 200, 255});
    } else if (isStarving) {
        // Caution alert styling
        DrawRectangle(16, screenHeight - 56, screenWidth - 32, 40, (Color){120, 90, 40, 240});
        DrawRectangle(16, screenHeight - 56, screenWidth - 32, 3, (Color){255, 180, 80, 255});
        DrawRectangleLines(16, screenHeight - 56, screenWidth - 32, 40, (Color){200, 140, 80, 200});
        DrawText("⚠ CRITICAL: Low on food - Production declining!", 32, screenHeight - 40, 14, (Color){255, 220, 150, 255});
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
void DrawDifficultyMenu(int screenW, int screenH) {
    // Dark overlay
    DrawRectangle(0, 0, screenW, screenH, (Color){0, 0, 0, 200});
    
    // Menu panel
    int panelW = 420;
    int panelH = 360;
    int panelX = (screenW - panelW) / 2;
    int panelY = (screenH - panelH) / 2;
    
    // Modern panel design
    DrawRectangle(panelX, panelY, panelW, panelH, (Color){40, 35, 30, 250});
    DrawRectangle(panelX, panelY, panelW, 4, (Color){200, 150, 80, 255});
    DrawRectangleLines(panelX, panelY, panelW, panelH, (Color){150, 120, 80, 200});
    
    // Title
    DrawText("SELECT DIFFICULTY", panelX + 40, panelY + 20, 24, (Color){255, 200, 100, 255});
    
    // Difficulty options
    int optionY = panelY + 80;
    int optionSpacing = 70;
    
    // EASY (Press 1)
    Color easyColor = IsKeyDown(KEY_ONE) ? (Color){100, 200, 100, 255} : (Color){100, 200, 100, 200};
    DrawRectangle(panelX + 30, optionY - 2, 30, 24, IsKeyDown(KEY_ONE) ? (Color){60, 100, 60, 200} : (Color){40, 70, 40, 150});
    DrawRectangleLines(panelX + 30, optionY - 2, 30, 24, easyColor);
    DrawText("1", panelX + 39, optionY + 2, 16, easyColor);
    DrawText("EASY", panelX + 70, optionY, 18, easyColor);
    DrawText("Relaxed, forgiving gameplay", panelX + 70, optionY + 22, 12, (Color){150, 200, 150, 200});
    
    // NORMAL (Press 2)
    optionY += optionSpacing;
    Color normalColor = IsKeyDown(KEY_TWO) ? (Color){200, 200, 100, 255} : (Color){200, 200, 100, 200};
    DrawRectangle(panelX + 30, optionY - 2, 30, 24, IsKeyDown(KEY_TWO) ? (Color){100, 100, 60, 200} : (Color){70, 70, 40, 150});
    DrawRectangleLines(panelX + 30, optionY - 2, 30, 24, normalColor);
    DrawText("2", panelX + 39, optionY + 2, 16, normalColor);
    DrawText("NORMAL", panelX + 70, optionY, 18, normalColor);
    DrawText("Balanced challenge", panelX + 70, optionY + 22, 12, (Color){200, 200, 150, 200});
    
    // HARD (Press 3)
    optionY += optionSpacing;
    Color hardColor = IsKeyDown(KEY_THREE) ? (Color){200, 100, 100, 255} : (Color){200, 100, 100, 200};
    DrawRectangle(panelX + 30, optionY - 2, 30, 24, IsKeyDown(KEY_THREE) ? (Color){100, 60, 60, 200} : (Color){70, 40, 40, 150});
    DrawRectangleLines(panelX + 30, optionY - 2, 30, 24, hardColor);
    DrawText("3", panelX + 39, optionY + 2, 16, hardColor);
    DrawText("HARD", panelX + 70, optionY, 18, hardColor);
    DrawText("Intense and punishing", panelX + 70, optionY + 22, 12, (Color){200, 150, 150, 200});
    
    // Instructions
    DrawText("Press 1, 2, or 3 to select difficulty", panelX + 40, panelY + panelH - 40, 14, (Color){150, 150, 150, 200});
}

void DrawMainMenu(int screenW, int screenH) {
    // Dark overlay
    DrawRectangle(0, 0, screenW, screenH, (Color){0, 0, 0, 180});
    
    // Menu panel - larger for better visual impact
    int panelW = 420;
    int panelH = 460;
    int panelX = (screenW - panelW) / 2;
    int panelY = (screenH - panelH) / 2;
    
    // Modern panel design
    DrawRectangle(panelX, panelY, panelW, panelH, (Color){40, 35, 30, 250});
    DrawRectangle(panelX, panelY, panelW, 4, (Color){200, 150, 80, 255});
    DrawRectangleLines(panelX, panelY, panelW, panelH, (Color){150, 120, 80, 200});
    
    // Title with better styling
    DrawText("⚔ KINGDOM BUILDER ⚔", panelX + 20, panelY + 15, 22, (Color){255, 200, 100, 255});
    
    // Menu options with better organization
    int optionY = panelY + 70;
    int optionSpacing = 60;
    
    // B - BUILD
    Color buildColor = IsKeyDown(KEY_B) ? (Color){255, 200, 80, 255} : (Color){200, 200, 200, 255};
    DrawRectangle(panelX + 30, optionY - 2, 30, 24, IsKeyDown(KEY_B) ? (Color){100, 80, 60, 200} : (Color){60, 55, 50, 150});
    DrawRectangleLines(panelX + 30, optionY - 2, 30, 24, buildColor);
    DrawText("B", panelX + 39, optionY + 2, 14, buildColor);
    
    DrawText("BUILD", panelX + 70, optionY, 16, (Color){200, 200, 200, 255});
    DrawText("Select and place buildings", panelX + 70, optionY + 18, 12, (Color){150, 150, 150, 200});
    
    // R - RESEARCH
    optionY += optionSpacing;
    Color researchColor = IsKeyDown(KEY_RIGHT_BRACKET) ? (Color){255, 200, 80, 255} : (Color){200, 200, 200, 255};
    DrawRectangle(panelX + 30, optionY - 2, 30, 24, IsKeyDown(KEY_RIGHT_BRACKET) ? (Color){100, 80, 60, 200} : (Color){60, 55, 50, 150});
    DrawRectangleLines(panelX + 30, optionY - 2, 30, 24, researchColor);
    DrawText("R", panelX + 39, optionY + 2, 14, researchColor);
    
    DrawText("RESEARCH", panelX + 70, optionY, 16, (Color){200, 200, 200, 255});
    DrawText("Develop new technologies", panelX + 70, optionY + 18, 12, (Color){150, 150, 150, 200});
    
    // S - SETTINGS
    optionY += optionSpacing;
    Color settingsColor = IsKeyDown(KEY_S) ? (Color){255, 200, 80, 255} : (Color){200, 200, 200, 255};
    DrawRectangle(panelX + 30, optionY - 2, 30, 24, IsKeyDown(KEY_S) ? (Color){100, 80, 60, 200} : (Color){60, 55, 50, 150});
    DrawRectangleLines(panelX + 30, optionY - 2, 30, 24, settingsColor);
    DrawText("S", panelX + 39, optionY + 2, 14, settingsColor);
    
    DrawText("SETTINGS", panelX + 70, optionY, 16, (Color){200, 200, 200, 255});
    DrawText("Game options and toggles", panelX + 70, optionY + 18, 12, (Color){150, 150, 150, 200});
    
    // Ctrl+S - QUICK SAVE
    optionY += optionSpacing;
    Color saveBtnColor = (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyDown(KEY_S)) ? (Color){255, 200, 80, 255} : (Color){200, 200, 200, 255};
    DrawRectangle(panelX + 30, optionY - 2, 30, 24, (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyDown(KEY_S)) ? (Color){100, 80, 60, 200} : (Color){60, 55, 50, 150});
    DrawRectangleLines(panelX + 30, optionY - 2, 30, 24, saveBtnColor);
    DrawText("V", panelX + 39, optionY + 2, 14, saveBtnColor);
    
    DrawText("SAVE", panelX + 70, optionY, 16, (Color){200, 200, 200, 255});
    DrawText("Save or load your game", panelX + 70, optionY + 18, 12, (Color){150, 150, 150, 200});
    
    // Instructions at bottom with separator
    DrawLine(panelX + 20, panelY + panelH - 40, panelX + panelW - 20, panelY + panelH - 40, (Color){100, 90, 80, 150});
    DrawText("ESC - Close menu and resume", panelX + 30, panelY + panelH - 25, 12, (Color){200, 150, 80, 255});
}

void DrawBuildMenu(Age currentAge, int screenW, int screenH) {
    // Dark overlay
    DrawRectangle(0, 0, screenW, screenH, (Color){0, 0, 0, 180});
    
    // Menu panel - two columns for better layout
    int panelW = 520;
    int panelH = 450;
    int panelX = (screenW - panelW) / 2;
    int panelY = (screenH - panelH) / 2;
    
    // Modern panel design
    DrawRectangle(panelX, panelY, panelW, panelH, (Color){40, 35, 30, 250});
    DrawRectangle(panelX, panelY, panelW, 4, (Color){200, 150, 80, 255});
    DrawRectangleLines(panelX, panelY, panelW, panelH, (Color){150, 120, 80, 200});
    
    // Title
    DrawText("BUILD MENU", panelX + 30, panelY + 15, 24, (Color){255, 200, 100, 255});
    
    int col1X = panelX + 30;
    int col2X = panelX + 280;
    int itemY = panelY + 50;
    int itemSpacing = 34;
    
    // Building list with costs - arranged in 2 columns
    struct { int key; const char* name; const char* cost; int reqAge; } buildings[] = {
        {KEY_ZERO, "Monument", "50W, 50S, 10M", AGE_IRON},
        {KEY_ONE, "Hut", "4W, 2S", AGE_STONE},
        {KEY_TWO, "Gatherer", "3W, 1S", AGE_STONE},
        {KEY_THREE, "Campfire", "5W", AGE_STONE},
        {KEY_FOUR, "Road", "1W", AGE_STONE},
        {KEY_FIVE, "Mine", "6W, 4S", AGE_STONE},
        {KEY_SIX, "Workshop", "5W, 3S, 4M", AGE_BRONZE},
        {KEY_SEVEN, "Tavern", "6W, 2S, 2M", AGE_BRONZE},
        {KEY_EIGHT, "Smelter", "8W, 5S", AGE_BRONZE},
        {KEY_NINE, "Barracks", "8W, 4S, 2M", AGE_MEDIEVAL}
    };
    
    for (int i = 0; i < 10; i++) {
        // Check if building is available
        bool available = (currentAge >= buildings[i].reqAge);
        Color textColor = available ? (Color){200, 200, 200, 255} : (Color){100, 100, 100, 150};
        Color keyColor = IsKeyDown(buildings[i].key) ? (Color){255, 200, 80, 255} : textColor;
        Color costColor = available ? (Color){150, 180, 150, 255} : (Color){100, 100, 100, 150};
        
        int currentX = (i < 5) ? col1X : col2X;
        int currentY = itemY + ((i % 5) * itemSpacing);
        
        // Draw key in a small box
        DrawRectangle(currentX, currentY - 2, 24, 20, available ? (Color){100, 80, 60, 200} : (Color){50, 50, 50, 150});
        DrawRectangleLines(currentX, currentY - 2, 24, 20, keyColor);
        
        const char *keyStr = i == 0 ? "0" : TextFormat("%d", i);
        DrawText(keyStr, currentX + 7, currentY + 2, 14, keyColor);
        
        // Draw name
        DrawText(TextFormat("%s", buildings[i].name), currentX + 30, currentY, 14, textColor);
        
        // Draw cost (smaller and muted)
        DrawText(buildings[i].cost, currentX + 30, currentY + 16, 10, costColor);
    }
    
    // Instructions at bottom with better formatting
    DrawLine(panelX + 20, panelY + panelH - 50, panelX + panelW - 20, panelY + panelH - 50, (Color){100, 90, 80, 150});
    DrawText("LMB place | RMB remove | ESC back", panelX + 30, panelY + panelH - 30, 12, (Color){200, 150, 80, 255});
}

void DrawResearchMenu(int advancedFarming, int metalworking, int defense, Age currentAge, int screenW, int screenH) {
    // Dark overlay
    DrawRectangle(0, 0, screenW, screenH, (Color){0, 0, 0, 180});
    
    // Menu panel
    int panelW = 450;
    int panelH = 320;
    int panelX = (screenW - panelW) / 2;
    int panelY = (screenH - panelH) / 2;
    
    // Modern panel design
    DrawRectangle(panelX, panelY, panelW, panelH, (Color){40, 35, 30, 250});
    DrawRectangle(panelX, panelY, panelW, 4, (Color){200, 150, 80, 255});
    DrawRectangleLines(panelX, panelY, panelW, panelH, (Color){150, 120, 80, 200});
    
    // Title
    DrawText("RESEARCH", panelX + 30, panelY + 15, 24, (Color){255, 200, 100, 255});
    DrawText("Press key to start research (takes ~10 seconds)", panelX + 30, panelY + 45, 12, (Color){180, 180, 180, 200});
    
    int itemY = panelY + 75;
    int itemSpacing = 60;
    
    // Research items
    struct { int key; const char* name; int* status; int reqAge; } research[] = {
        {KEY_ONE, "Advanced Farming", &advancedFarming, AGE_BRONZE},
        {KEY_TWO, "Metalworking", &metalworking, AGE_BRONZE},
        {KEY_THREE, "Defense", &defense, AGE_MEDIEVAL}
    };
    
    for (int i = 0; i < 3; i++) {
        bool available = (currentAge >= research[i].reqAge);
        Color keyColor = IsKeyDown(research[i].key) ? (Color){255, 200, 80, 255} : (Color){200, 200, 200, 200};
        
        // Key in box
        DrawRectangle(panelX + 30, itemY - 2, 28, 22, available ? (Color){100, 80, 60, 200} : (Color){50, 50, 50, 150});
        DrawRectangleLines(panelX + 30, itemY - 2, 28, 22, keyColor);
        DrawText(TextFormat("%d", i + 1), panelX + 39, itemY + 2, 14, keyColor);
        
        // Name and status
        Color nameColor = available ? (Color){200, 200, 200, 255} : (Color){100, 100, 100, 150};
        DrawText(research[i].name, panelX + 70, itemY, 15, nameColor);
        
        // Status indicator
        Color statusColor;
        const char* statusText;
        
        if (!available) {
            statusColor = (Color){100, 100, 100, 150};
            statusText = "Locked";
        } else if (*research[i].status == 0) {
            statusColor = (Color){150, 150, 150, 200};
            statusText = "Ready";
        } else if (*research[i].status == 1) {
            statusColor = (Color){255, 200, 80, 255};
            statusText = "In Progress";
        } else {
            statusColor = (Color){100, 200, 100, 255};
            statusText = "✓ Complete";
        }
        
        DrawText(statusText, panelX + 280, itemY, 13, statusColor);
        
        itemY += itemSpacing;
    }
    
    // Instructions at bottom
    DrawLine(panelX + 20, panelY + panelH - 40, panelX + panelW - 20, panelY + panelH - 40, (Color){100, 90, 80, 150});
    DrawText("Press R for settings | ESC back to menu", panelX + 30, panelY + panelH - 25, 12, (Color){200, 150, 80, 255});
}

void DrawMenuSettings(int screenW, int screenH) {
    // Dark overlay
    DrawRectangle(0, 0, screenW, screenH, (Color){0, 0, 0, 180});
    
    // Menu panel
    int panelW = 400;
    int panelH = 350;
    int panelX = (screenW - panelW) / 2;
    int panelY = (screenH - panelH) / 2;
    
    // Modern panel design
    DrawRectangle(panelX, panelY, panelW, panelH, (Color){40, 35, 30, 250});
    DrawRectangle(panelX, panelY, panelW, 4, (Color){200, 150, 80, 255});
    DrawRectangleLines(panelX, panelY, panelW, panelH, (Color){150, 120, 80, 200});
    
    // Title
    DrawText("SETTINGS", panelX + 30, panelY + 15, 24, (Color){255, 200, 100, 255});
    
    int itemY = panelY + 65;
    int itemSpacing = 50;
    
    // Settings options with icons
    DrawCircle(panelX + 20, itemY + 10, 3, (Color){200, 150, 80, 200});
    DrawText("Graphics", panelX + 30, itemY, 16, (Color){200, 200, 200, 255});
    DrawText("Future upgrade", panelX + 160, itemY, 13, (Color){150, 150, 150, 200});
    
    itemY += itemSpacing;
    DrawCircle(panelX + 20, itemY + 10, 3, (Color){150, 180, 220, 200});
    DrawText("Audio", panelX + 30, itemY, 16, (Color){200, 200, 200, 255});
    DrawText("Future upgrade", panelX + 160, itemY, 13, (Color){150, 150, 150, 200});
    
    itemY += itemSpacing;
    DrawCircle(panelX + 20, itemY + 10, 3, (Color){200, 100, 100, 200});
    DrawText("Difficulty", panelX + 30, itemY, 16, (Color){200, 200, 200, 255});
    DrawText("Future upgrade", panelX + 160, itemY, 13, (Color){150, 150, 150, 200});
    
    itemY += itemSpacing;
    DrawCircle(panelX + 20, itemY + 10, 3, (Color){150, 200, 150, 200});
    DrawText("Help", panelX + 30, itemY, 16, (Color){200, 200, 200, 255});
    DrawText("Press H in-game", panelX + 160, itemY, 13, (Color){150, 200, 150, 200});
    
    // Instructions at bottom
    DrawLine(panelX + 20, panelY + panelH - 40, panelX + panelW - 20, panelY + panelH - 40, (Color){100, 90, 80, 150});
    DrawText("More settings coming soon!", panelX + 30, panelY + panelH - 25, 12, (Color){200, 150, 80, 255});
}

void DrawSaveLoadMenu(int screenW, int screenH) {
    // Dark overlay
    DrawRectangle(0, 0, screenW, screenH, (Color){0, 0, 0, 180});
    
    // Menu panel
    int panelW = 500;
    int panelH = 400;
    int panelX = (screenW - panelW) / 2;
    int panelY = (screenH - panelH) / 2;
    
    // Modern panel design
    DrawRectangle(panelX, panelY, panelW, panelH, (Color){40, 35, 30, 250});
    DrawRectangle(panelX, panelY, panelW, 4, (Color){200, 150, 80, 255});
    DrawRectangleLines(panelX, panelY, panelW, panelH, (Color){150, 120, 80, 200});
    
    // Title
    DrawText("SAVE & LOAD GAME", panelX + 30, panelY + 15, 24, (Color){255, 200, 100, 255});
    
    // Two columns: Save and Load
    int colWidth = (panelW - 60) / 2;
    int col1X = panelX + 20;
    int col2X = panelX + 20 + colWidth + 20;
    int contentY = panelY + 65;
    
    // SAVE COLUMN
    DrawText("SAVE GAME", col1X, contentY, 18, (Color){200, 200, 200, 255});
    DrawLine(col1X, contentY + 22, col1X + colWidth, contentY + 22, (Color){100, 90, 80, 150});
    
    int slotY = contentY + 40;
    int slotSpacing = 50;
    
    for (int i = 1; i <= 5; i++) {
        // Slot button background
        Rectangle slot = {(float)col1X, (float)slotY, (float)colWidth, 40};
        DrawRectangleRounded(slot, 0.05f, 4, (Color){60, 55, 50, 200});
        DrawRectangleRoundedLines(slot, 0.05f, 4, (Color){100, 90, 80, 150});
        
        // Slot number and info
        DrawText(TextFormat("Slot %d", i), col1X + 10, slotY + 8, 14, (Color){200, 150, 80, 255});
        DrawText(TextFormat("[Ctrl+%d]", i), col1X + 100, slotY + 8, 12, (Color){150, 150, 150, 180});
        
        slotY += slotSpacing;
    }
    
    // LOAD COLUMN
    DrawText("LOAD GAME", col2X, contentY, 18, (Color){200, 200, 200, 255});
    DrawLine(col2X, contentY + 22, col2X + colWidth, contentY + 22, (Color){100, 90, 80, 150});
    
    slotY = contentY + 40;
    for (int i = 1; i <= 5; i++) {
        // Slot button background
        Rectangle slot = {(float)col2X, (float)slotY, (float)colWidth, 40};
        DrawRectangleRounded(slot, 0.05f, 4, (Color){60, 55, 50, 200});
        DrawRectangleRoundedLines(slot, 0.05f, 4, (Color){100, 90, 80, 150});
        
        // Slot number and info
        DrawText(TextFormat("Slot %d", i), col2X + 10, slotY + 8, 14, (Color){200, 150, 80, 255});
        DrawText(TextFormat("[Alt+%d]", i), col2X + 100, slotY + 8, 12, (Color){150, 150, 150, 180});
        
        slotY += slotSpacing;
    }
    
    // Instructions at bottom
    DrawLine(panelX + 20, panelY + panelH - 40, panelX + panelW - 20, panelY + panelH - 40, (Color){100, 90, 80, 150});
    DrawText("ESC - Back to main menu", panelX + 30, panelY + panelH - 25, 12, (Color){200, 150, 80, 255});
}

MenuState HandleMenuInput(MenuState currentMenu) {
    // From main menu
    if (currentMenu == MENU_MAIN) {
        if (IsKeyPressed(KEY_B)) return MENU_BUILD;
        if (IsKeyPressed(KEY_RIGHT_BRACKET)) return MENU_RESEARCH;  // Using ] for research in menu (R is taken)
        if (IsKeyPressed(KEY_S)) return MENU_SETTINGS;
        if (IsKeyPressed(KEY_V)) return MENU_SAVE;  // V for saVe
    }
    
    return currentMenu;
}

void InitializeUI(void) {
    // Initialize any UI-related resources here
    // Currently empty, but reserved for future initialization
}

void DrawCombatStatusPanel(int militiaCount, int barbarianCount, int waveCount, int screenWidth, int screenHeight) {
    // Draw in bottom-right corner
    int panelWidth = 240;
    int panelHeight = 100;
    int panelX = screenWidth - panelWidth - 10;
    int panelY = screenHeight - panelHeight - 10;
    
    Rectangle panel = {(float)panelX, (float)panelY, (float)panelWidth, (float)panelHeight};
    
    // Draw panel background
    DrawRectangleRounded(panel, 0.1f, 6, (Color){40, 35, 30, 240});
    DrawRectangleRoundedLines(panel, 0.1f, 6, (Color){150, 120, 80, 200});
    
    // Draw accent bar at top
    DrawRectangle(panelX, panelY, panelWidth, 3, (Color){200, 150, 80, 255});
    
    // Draw combat status
    int textX = panelX + 12;
    int textY = panelY + 12;
    
    DrawText("COMBAT STATUS", textX, textY, 14, (Color){255, 200, 100, 255});
    
    // Militia count (blue indicator)
    DrawCircle(textX + 3, textY + 30, 3, (Color){50, 120, 200, 255});
    DrawText(TextFormat("Militia: %d", militiaCount), textX + 12, textY + 24, 12, (Color){200, 200, 200, 255});
    
    // Barbarian count (red indicator)
    DrawCircle(textX + 3, textY + 48, 3, (Color){200, 80, 80, 255});
    DrawText(TextFormat("Enemies: %d", barbarianCount), textX + 12, textY + 42, 12, (Color){200, 200, 200, 255});
    
    // Wave count (gold indicator)
    DrawCircle(textX + 3, textY + 66, 3, (Color){200, 150, 80, 255});
    DrawText(TextFormat("Wave: %d", waveCount), textX + 12, textY + 60, 12, (Color){200, 200, 200, 255});
}
