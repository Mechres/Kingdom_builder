#include "ui.h"
#include "render.h"
#include "config.h"
#include <stdio.h>
#include <time.h>

static const Color UI_PANEL_BG = {40, 35, 30, 240};
static const Color UI_PANEL_ACCENT = {200, 150, 80, 255};
static const Color UI_PANEL_BORDER = {150, 120, 80, 200};
static const Color UI_TEXT_PRIMARY = {220, 214, 204, 255};
static const Color UI_TEXT_MUTED = {156, 148, 136, 220};
static const Color UI_STATE_NORMAL = {60, 55, 50, 220};
static const Color UI_STATE_NORMAL_BORDER = {110, 98, 82, 205};
static const Color UI_STATE_HOVER = {85, 74, 60, 240};
static const Color UI_STATE_HOVER_BORDER = {212, 168, 98, 255};
static const Color UI_STATE_ACTIVE = {150, 114, 68, 255};
static const Color UI_STATE_ACTIVE_BORDER = {230, 188, 116, 255};
static const Color UI_STATE_DISABLED = {52, 50, 48, 170};
static const Color UI_STATE_DISABLED_BORDER = {90, 84, 76, 170};
static const Color UI_STATE_WARNING = {138, 96, 52, 240};
static const Color UI_STATE_WARNING_BORDER = {226, 168, 96, 255};
static const Color UI_STATE_DANGER = {122, 60, 56, 245};
static const Color UI_STATE_DANGER_BORDER = {220, 120, 112, 240};
static const Color UI_MODAL_OVERLAY = {0, 0, 0, 186};
static UITextScalePreset gUiTextScalePreset = UI_TEXT_SCALE_DEFAULT;

typedef enum {
    UI_BTN_NORMAL = 0,
    UI_BTN_HOVER,
    UI_BTN_ACTIVE,
    UI_BTN_DISABLED
} UiButtonState;

static void GetButtonColors(UiButtonState state, Color *fill, Color *border, Color *text) {
    if (state == UI_BTN_DISABLED) {
        *fill = UI_STATE_DISABLED;
        *border = UI_STATE_DISABLED_BORDER;
        *text = UI_TEXT_MUTED;
    } else if (state == UI_BTN_ACTIVE) {
        *fill = UI_STATE_ACTIVE;
        *border = UI_STATE_ACTIVE_BORDER;
        *text = (Color){248, 242, 232, 255};
    } else if (state == UI_BTN_HOVER) {
        *fill = UI_STATE_HOVER;
        *border = UI_STATE_HOVER_BORDER;
        *text = (Color){248, 242, 232, 255};
    } else {
        *fill = UI_STATE_NORMAL;
        *border = UI_STATE_NORMAL_BORDER;
        *text = UI_TEXT_PRIMARY;
    }
}

static float UiScale(void) {
    return (gUiTextScalePreset == UI_TEXT_SCALE_LARGE) ? 1.25f : 1.0f;
}

static int UIFont(int size) {
    int scaled = (int)(size * UiScale() + 0.5f);
    return scaled < 8 ? 8 : scaled;
}

static void DrawMenuButton(Rectangle rect, const char* label, int fontSize, UiButtonState state) {
    Color fill, border, text;
    GetButtonColors(state, &fill, &border, &text);
    int scaledFont = UIFont(fontSize);
    DrawRectangleRounded(rect, 0.1f, 6, fill);
    DrawRectangleRoundedLines(rect, 0.1f, 6, border);
    int textW = MeasureText(label, scaledFont);
    DrawText(label, (int)(rect.x + (rect.width - textW) * 0.5f), (int)(rect.y + (rect.height - scaledFont) * 0.5f), scaledFont, text);
}

static void DrawModalChrome(Rectangle panel) {
    DrawRectangle((int)panel.x, (int)panel.y, (int)panel.width, (int)panel.height, UI_PANEL_BG);
    DrawRectangle((int)panel.x, (int)panel.y, (int)panel.width, 4, UI_PANEL_ACCENT);
    DrawRectangleLines((int)panel.x, (int)panel.y, (int)panel.width, (int)panel.height, UI_PANEL_BORDER);
}

Rectangle GetMenuPanelRect(MenuState menu, int screenW, int screenH) {
    int panelW = 420;
    int panelH = 340;
    if (menu == MENU_DIFFICULTY) { panelW = 440; panelH = 380; }
    else if (menu == MENU_BUILD) { panelW = 520; panelH = 450; }
    else if (menu == MENU_RESEARCH) { panelW = 450; panelH = 470; }
    else if (menu == MENU_SETTINGS) { panelW = 420; panelH = 360; }
    else if (menu == MENU_SAVE) { panelW = 560; panelH = 440; }
    return (Rectangle){(float)((screenW - panelW) / 2), (float)((screenH - panelH) / 2), (float)panelW, (float)panelH};
}

Rectangle GetMenuCloseRect(MenuState menu, int screenW, int screenH) {
    Rectangle panel = GetMenuPanelRect(menu, screenW, screenH);
    return (Rectangle){panel.x + panel.width - 34.0f, panel.y + 10.0f, 22.0f, 22.0f};
}

static void FormatCompactInt(int value, char *out, int outSize) {
    if (value >= 1000000) {
        snprintf(out, outSize, "%.1fM", value / 1000000.0f);
    } else if (value >= 1000) {
        snprintf(out, outSize, "%.1fk", value / 1000.0f);
    } else {
        snprintf(out, outSize, "%d", value);
    }
}

static const char* GetBuildModeName(BuildMode mode) {
    switch (mode) {
        case BUILD_HUT: return "Hut";
        case BUILD_GATHERER: return "Gatherer";
        case BUILD_CAMPFIRE: return "Campfire";
        case BUILD_ROAD: return "Road";
        case BUILD_MINE: return "Mine";
        case BUILD_TAVERN: return "Tavern";
        case BUILD_WORKSHOP: return "Workshop";
        case BUILD_SMELTER: return "Smelter";
        case BUILD_BARRACKS: return "Barracks";
        case BUILD_MONUMENT: return "Monument";
        default: return "Unknown";
    }
}

static const char* GetAgeLabel(Age age) {
    switch (age) {
        case AGE_STONE: return "Stone";
        case AGE_BRONZE: return "Bronze";
        case AGE_IRON: return "Iron";
        case AGE_MEDIEVAL: return "Medieval";
        default: return "Unknown";
    }
}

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

QuickActionButtons InitializeQuickActionButtons(int screenWidth, int screenHeight) {
    QuickActionButtons buttons;
    int baseY = 16;  // Pinned to top after top HUD/title removal
    int baseX = 28;
    int btnW = 122;
    int btnH = 28;
    int spacing = 8;
    
    buttons.buildMenu = (Rectangle){(float)baseX, (float)baseY, (float)btnW, (float)btnH};
    buttons.researchMenu = (Rectangle){(float)(baseX + btnW + spacing), (float)baseY, (float)btnW, (float)btnH};
    buttons.save = (Rectangle){(float)(baseX + (btnW + spacing) * 2), (float)baseY, (float)btnW, (float)btnH};
    buttons.load = (Rectangle){(float)(baseX + (btnW + spacing) * 3), (float)baseY, (float)btnW, (float)btnH};
    buttons.settings = (Rectangle){(float)(baseX + (btnW + spacing) * 4), (float)baseY, (float)btnW, (float)btnH};
    return buttons;
}

void DrawBuildMenuButtons(BuildMenuButtons buttons, BuildMode currentMode) {
    Color hutFill = (currentMode == BUILD_HUT) ? UI_STATE_ACTIVE : UI_STATE_NORMAL;
    Color gathererFill = (currentMode == BUILD_GATHERER) ? UI_STATE_ACTIVE : UI_STATE_NORMAL;
    Color campfireFill = (currentMode == BUILD_CAMPFIRE) ? UI_STATE_ACTIVE : UI_STATE_NORMAL;
    Color roadFill = (currentMode == BUILD_ROAD) ? UI_STATE_ACTIVE : UI_STATE_NORMAL;
    Color mineFill = (currentMode == BUILD_MINE) ? UI_STATE_ACTIVE : UI_STATE_NORMAL;
    Color workshopFill = (currentMode == BUILD_WORKSHOP) ? UI_STATE_ACTIVE : UI_STATE_NORMAL;
    
    Color hutBorder = (currentMode == BUILD_HUT) ? UI_STATE_ACTIVE_BORDER : UI_STATE_NORMAL_BORDER;
    Color gathererBorder = (currentMode == BUILD_GATHERER) ? UI_STATE_ACTIVE_BORDER : UI_STATE_NORMAL_BORDER;
    Color campfireBorder = (currentMode == BUILD_CAMPFIRE) ? UI_STATE_ACTIVE_BORDER : UI_STATE_NORMAL_BORDER;
    Color roadBorder = (currentMode == BUILD_ROAD) ? UI_STATE_ACTIVE_BORDER : UI_STATE_NORMAL_BORDER;
    Color mineBorder = (currentMode == BUILD_MINE) ? UI_STATE_ACTIVE_BORDER : UI_STATE_NORMAL_BORDER;
    Color workshopBorder = (currentMode == BUILD_WORKSHOP) ? UI_STATE_ACTIVE_BORDER : UI_STATE_NORMAL_BORDER;
    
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
    
    DrawText("1 Hut", 52, 155, 16, (currentMode == BUILD_HUT) ? (Color){248, 242, 232, 255} : UI_TEXT_MUTED);
    DrawText("2 Gather", 148, 155, 16, (currentMode == BUILD_GATHERER) ? (Color){248, 242, 232, 255} : UI_TEXT_MUTED);
    DrawText("3 Fire", 280, 155, 16, (currentMode == BUILD_CAMPFIRE) ? (Color){248, 242, 232, 255} : UI_TEXT_MUTED);
    DrawText("4 Road", 391, 155, 16, (currentMode == BUILD_ROAD) ? (Color){248, 242, 232, 255} : UI_TEXT_MUTED);
    DrawText("5 Mine", 483, 155, 16, (currentMode == BUILD_MINE) ? (Color){248, 242, 232, 255} : UI_TEXT_MUTED);
    DrawText("6 Work", 582, 155, 16, (currentMode == BUILD_WORKSHOP) ? (Color){248, 242, 232, 255} : UI_TEXT_MUTED);
}

void DrawQuickActionButtons(QuickActionButtons buttons, Vector2 mouse, int screenWidth, int screenHeight) {
    bool buildHovered = IsMouseOverRect(buttons.buildMenu, mouse);
    bool researchHovered = IsMouseOverRect(buttons.researchMenu, mouse);
    bool saveHovered = IsMouseOverRect(buttons.save, mouse);
    bool loadHovered = IsMouseOverRect(buttons.load, mouse);
    bool settingsHovered = IsMouseOverRect(buttons.settings, mouse);
    DrawMenuButton(buttons.buildMenu, "BUILD", 12, buildHovered ? UI_BTN_HOVER : UI_BTN_NORMAL);
    DrawMenuButton(buttons.researchMenu, "RESEARCH", 12, researchHovered ? UI_BTN_HOVER : UI_BTN_NORMAL);
    DrawMenuButton(buttons.save, "SAVE", 12, saveHovered ? UI_BTN_HOVER : UI_BTN_NORMAL);
    DrawMenuButton(buttons.load, "LOAD", 12, loadHovered ? UI_BTN_HOVER : UI_BTN_NORMAL);
    DrawMenuButton(buttons.settings, "SETTINGS", 12, settingsHovered ? UI_BTN_HOVER : UI_BTN_NORMAL);
}

BuildMode HandleBuildButtonClicks(BuildMenuButtons buttons, Vector2 mouse, bool mouseClicked, Age age) {
    if (!mouseClicked) return -1;
    
    if (IsMouseOverRect(buttons.hut, mouse)) return BUILD_HUT;
    if (IsMouseOverRect(buttons.gatherer, mouse)) return BUILD_GATHERER;
    if (IsMouseOverRect(buttons.campfire, mouse)) return BUILD_CAMPFIRE;
    if (IsMouseOverRect(buttons.road, mouse)) return BUILD_ROAD;
    if (IsMouseOverRect(buttons.mine, mouse)) return BUILD_MINE;
    if (IsMouseOverRect(buttons.workshop, mouse)) return BUILD_WORKSHOP;
    
    return -1;
}

BuildMode HandleQuickActionClicks(QuickActionButtons buttons, Vector2 mouse, bool mouseClicked, MenuState *currentMenu, bool *showSettings) {
    if (!mouseClicked) return -1;
    
    bool buttonClicked = false;
    if (IsMouseOverRect(buttons.buildMenu, mouse)) {
        *currentMenu = MENU_BUILD;  // Just open - no toggle
        buttonClicked = true;
    }
    if (IsMouseOverRect(buttons.researchMenu, mouse)) {
        *currentMenu = MENU_RESEARCH;  // Just open - no toggle
        buttonClicked = true;
    }
    if (IsMouseOverRect(buttons.save, mouse)) {
        *currentMenu = MENU_SAVE;  // Just open - no toggle
        buttonClicked = true;
    }
    if (IsMouseOverRect(buttons.load, mouse)) {
        *currentMenu = MENU_SAVE;  // Just open - no toggle
        buttonClicked = true;
    }
    if (IsMouseOverRect(buttons.settings, mouse)) {
        *showSettings = false;
        *currentMenu = MENU_SETTINGS;
        buttonClicked = true;
    }
    
    // Return 1 if a button was clicked (used to prevent click-through)
    if (buttonClicked) return 1;
    return -1;
}


void DrawResourcesPanel(int food, int wood, int stone, int metal, int storageCap, float stability, Age age, Season season, int screenWidth) {
    const char *ageName = (age == AGE_STONE) ? "STONE AGE" : (age == AGE_BRONZE) ? "BRONZE AGE" : (age == AGE_IRON) ? "IRON AGE" : "MEDIEVAL";
    const char *seasonName = (season == SEASON_SPRING) ? "Spring" : (season == SEASON_SUMMER) ? "Summer" : (season == SEASON_FALL) ? "Fall" : "Winter";
    Color seasonColor = (season == SEASON_WINTER) ? (Color){132, 172, 212, 255} : (Color){170, 150, 126, 255};
    
    // Modern gradient background panel
    DrawRectangle(16, 16, 720, 108, UI_PANEL_BG);
    DrawRectangle(16, 16, 720, 4, UI_PANEL_ACCENT);
    DrawRectangleLines(16, 16, 720, 108, UI_PANEL_BORDER);
    
    // Age and Season on same line, right-aligned
    const char *ageSeasonText = TextFormat("Age: %s | Season: %s", ageName, seasonName);
    int agePx = MeasureText(ageSeasonText, 12);
    DrawText(ageSeasonText, 16 + 720 - agePx - 20, 30, 12, seasonColor);
    
    // Resource display with better organization
    int resY = 56;
    int resSpacing = 165;
    int resX = 28;
    
    char foodBuf[16], woodBuf[16], stoneBuf[16], metalBuf[16], capBuf[16];
    FormatCompactInt(food, foodBuf, sizeof(foodBuf));
    FormatCompactInt(wood, woodBuf, sizeof(woodBuf));
    FormatCompactInt(stone, stoneBuf, sizeof(stoneBuf));
    FormatCompactInt(metal, metalBuf, sizeof(metalBuf));
    FormatCompactInt(storageCap, capBuf, sizeof(capBuf));

    // Food (Green icon indicator)
    DrawCircle(resX + 8, resY + 2, 4, (Color){100, 200, 100, 255});
    DrawText(TextFormat("Food: %s/%s", foodBuf, capBuf), resX + 16, resY - 2, 14, 
        food < storageCap * 0.3f ? UI_STATE_DANGER_BORDER : UI_TEXT_PRIMARY);
    
    // Wood (Brown icon indicator)
    DrawCircle(resX + resSpacing + 8, resY + 2, 4, (Color){180, 140, 80, 255});
    DrawText(TextFormat("Wood: %s/%s", woodBuf, capBuf), resX + resSpacing + 16, resY - 2, 14, UI_TEXT_PRIMARY);
    
    // Stone (Gray icon indicator)
    DrawCircle(resX + resSpacing * 2 + 8, resY + 2, 4, (Color){140, 140, 140, 255});
    DrawText(TextFormat("Stone: %s/%s", stoneBuf, capBuf), resX + resSpacing * 2 + 16, resY - 2, 14, UI_TEXT_PRIMARY);
    
    // Metal (Yellow icon indicator)
    DrawCircle(resX + resSpacing * 3 + 8, resY + 2, 4, (Color){255, 220, 100, 255});
    DrawText(TextFormat("Metal: %s/50", metalBuf), resX + resSpacing * 3 + 16, resY - 2, 14, UI_TEXT_PRIMARY);
    
    // Stability bar (improved visual)
    int stabilityX = resX;
    int stabilityY = resY + 24;
    DrawText("Stability:", stabilityX, stabilityY - 2, 12, UI_TEXT_MUTED);
    
    float stabilityPercent = (stability / 100.0f) * 250.0f;
    Color stabilityColor = (stability >= 66.0f) ? (Color){100, 200, 100, 255} : 
                          (stability >= 33.0f) ? (Color){255, 200, 80, 255} : 
                          (Color){255, 80, 80, 255};
    
    DrawRectangle(stabilityX + 90, stabilityY + 2, 250, 14, UI_STATE_NORMAL);
    DrawRectangle(stabilityX + 90, stabilityY + 2, (int)stabilityPercent, 14, stabilityColor);
    DrawRectangleLines(stabilityX + 90, stabilityY + 2, 250, 14, UI_PANEL_BORDER);
    DrawText(TextFormat("%.0f%%", stability), stabilityX + 350, stabilityY, 12, UI_TEXT_MUTED);
}

void DrawResearchPanel(int advancedFarming, float farmingResearch, int metalworking, float metalResearch, int defense, float defenseResearch, Age age, int screenWidth, int screenHeight) {
    // This function is now integrated into DrawGameBottomBar()
    // Keeping empty for compatibility - research is drawn in the bottom HUD bar
}

Rectangle GetSettlementPanelRect(int screenWidth, int screenHeight) {
    AnchorRect statsPanelAnchor = GetAnchoredRect(ANCHOR_TOP_RIGHT, -16, 138, 244, 320, screenWidth, screenHeight);
    return (Rectangle){statsPanelAnchor.x, statsPanelAnchor.y, statsPanelAnchor.width, statsPanelAnchor.height};
}

Rectangle GetSettlementPanelCloseRect(int screenWidth, int screenHeight) {
    Rectangle panel = GetSettlementPanelRect(screenWidth, screenHeight);
    return (Rectangle){panel.x + panel.width - 30.0f, panel.y + 8.0f, 20.0f, 20.0f};
}

Rectangle GetSettlementPanelReopenRect(int screenWidth, int screenHeight) {
    Rectangle panel = GetSettlementPanelRect(screenWidth, screenHeight);
    return (Rectangle){panel.x + panel.width - 166.0f, panel.y - 34.0f, 166.0f, 28.0f};
}

Rectangle GetInfoPanelRect(int screenWidth, int screenHeight) {
    Rectangle settlementPanel = GetSettlementPanelRect(screenWidth, screenHeight);
    float panelW = 292.0f;
    float panelH = 178.0f;
    float panelX = settlementPanel.x + settlementPanel.width - panelW;
    float panelY = settlementPanel.y + settlementPanel.height + 12.0f;
    return (Rectangle){panelX, panelY, panelW, panelH};
}

Rectangle GetInfoPanelCloseRect(int screenWidth, int screenHeight) {
    Rectangle panel = GetInfoPanelRect(screenWidth, screenHeight);
    return (Rectangle){panel.x + panel.width - 30.0f, panel.y + 8.0f, 20.0f, 20.0f};
}

Rectangle GetInfoPanelReopenRect(int screenWidth, int screenHeight) {
    Rectangle panel = GetInfoPanelRect(screenWidth, screenHeight);
    return (Rectangle){panel.x + panel.width - 166.0f, panel.y - 34.0f, 166.0f, 28.0f};
}

void DrawSettlementStatsPanel(SettlementStats stats, BuildMode mode, int screenWidth, int screenHeight) {
    const char* modeName = GetBuildModeName(mode);
    
    Rectangle panelRect = GetSettlementPanelRect(screenWidth, screenHeight);
    Rectangle closeRect = GetSettlementPanelCloseRect(screenWidth, screenHeight);
    int statsPanelX = (int)panelRect.x;
    int statsPanelY = (int)panelRect.y;
    int statsPanelW = (int)panelRect.width;
    int statsPanelH = (int)panelRect.height;
    
    // Modern dark panel with accent
    DrawRectangle(statsPanelX, statsPanelY, statsPanelW, statsPanelH, (Color){40, 35, 30, 240});
    DrawRectangle(statsPanelX, statsPanelY, statsPanelW, 3, (Color){200, 150, 80, 255});
    DrawRectangleLines(statsPanelX, statsPanelY, statsPanelW, statsPanelH, (Color){150, 120, 80, 200});
    
    // Title
    DrawText("SETTLEMENT", statsPanelX + 12, statsPanelY + 10, 13, (Color){255, 200, 100, 255});
    DrawRectangleRec(closeRect, (Color){70, 60, 54, 220});
    DrawRectangleLinesEx(closeRect, 1.0f, (Color){150, 120, 90, 220});
    DrawText("x", (int)closeRect.x + 6, (int)closeRect.y + 2, 14, (Color){220, 180, 140, 255});
    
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

    y += spacing + 2;
    DrawLine(statsPanelX + 12, y, statsPanelX + statsPanelW - 12, y, (Color){100, 90, 80, 150});
    y += 10;
    DrawText("Specializations", statsPanelX + 12, y, 10, (Color){180, 170, 160, 220});
    y += 14;
    DrawText(TextFormat("None: %d  Farmer: %d", stats.specNone, stats.specFarmer), statsPanelX + 14, y, 10, (Color){200, 200, 200, 255});
    y += 14;
    DrawText(TextFormat("Miner: %d  Smith: %d", stats.specMiner, stats.specSmith), statsPanelX + 14, y, 10, (Color){200, 200, 200, 255});
    y += 14;
    DrawText(TextFormat("Guard: %d", stats.specGuard), statsPanelX + 14, y, 10, (Color){200, 200, 200, 255});
    
    y += spacing + 4;
    DrawText("Selected Build", statsPanelX + 12, y + 2, 10, (Color){180, 170, 160, 220});
    DrawText(modeName, statsPanelX + 12, y + 14, 12, (Color){255, 200, 100, 255});
}

void DrawInfoPanel(const char* objectiveTitle, const char* objectiveProgress, bool objectiveComplete,
                   int militiaCount, int barbarianCount, int waveCount, const char *waveTypeText,
                   int guardCount, int spearCount, int skirmisherCount, const char *counterplayHint,
                   int screenWidth, int screenHeight) {
    Rectangle panelRect = GetInfoPanelRect(screenWidth, screenHeight);
    Rectangle closeRect = GetInfoPanelCloseRect(screenWidth, screenHeight);
    int panelX = (int)panelRect.x;
    int panelY = (int)panelRect.y;
    int panelW = (int)panelRect.width;

    DrawRectangle(panelX, panelY, panelW, (int)panelRect.height, (Color){40, 35, 30, 240});
    DrawRectangle(panelX, panelY, panelW, 3, (Color){200, 150, 80, 255});
    DrawRectangleLines(panelX, panelY, panelW, (int)panelRect.height, (Color){150, 120, 80, 200});

    DrawText("OBJECTIVES + COMBAT", panelX + 12, panelY + 10, UIFont(13), (Color){255, 200, 100, 255});
    DrawRectangleRec(closeRect, (Color){70, 60, 54, 220});
    DrawRectangleLinesEx(closeRect, 1.0f, (Color){150, 120, 90, 220});
    DrawText("x", (int)closeRect.x + 6, (int)closeRect.y + 2, UIFont(14), (Color){220, 180, 140, 255});

    DrawText("Objective", panelX + 12, panelY + 30, UIFont(10), (Color){180, 170, 160, 220});
    DrawText(objectiveTitle ? objectiveTitle : "No objective", panelX + 12, panelY + 44, UIFont(12),
             objectiveComplete ? (Color){140, 220, 150, 255} : (Color){220, 214, 204, 255});
    DrawText(objectiveProgress ? objectiveProgress : "", panelX + 12, panelY + 60, UIFont(11), (Color){200, 190, 175, 230});

    DrawLine(panelX + 12, panelY + 78, panelX + panelW - 12, panelY + 78, (Color){100, 90, 80, 150});
    bool combatEmergency = (waveCount > 0 && barbarianCount > militiaCount);
    DrawText(TextFormat("%s Militia %d | Enemy %d | Wave %d",
             combatEmergency ? "[!!]" : "[i]", militiaCount, barbarianCount, waveCount),
             panelX + 12, panelY + 88, UIFont(11),
             combatEmergency ? (Color){255, 170, 170, 240} : (Color){185, 198, 214, 235});
    DrawText(TextFormat("Type: %s", waveTypeText != NULL ? waveTypeText : "None"),
             panelX + 12, panelY + 104, UIFont(10), (Color){206, 176, 136, 225});
    DrawText(TextFormat("Roles G:%d S:%d K:%d", guardCount, spearCount, skirmisherCount),
             panelX + 12, panelY + 118, UIFont(10), (Color){170, 205, 225, 225});
    DrawText(counterplayHint ? counterplayHint : "Mix militia roles for counterplay.",
             panelX + 12, panelY + 134, UIFont(10), (Color){184, 194, 170, 225});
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
    int panelW = 700;
    int panelH = (int)(34 * UiScale());
    int panelX = (1280 - panelW) / 2;
    int panelY = 174;
    int msgFont = UIFont(14);
    DrawRectangle(panelX, panelY, panelW, panelH, UI_PANEL_BG);
    DrawRectangle(panelX, panelY, panelW, 3, UI_PANEL_ACCENT);
    DrawRectangleLines(panelX, panelY, panelW, panelH, UI_PANEL_BORDER);
    DrawText(TextFormat("Status: %s", msg), panelX + 14, panelY + (int)(7 * UiScale()), msgFont, (Color){236, 198, 124, 255});
}

void DrawOnboardingHint(const char* msg, int screenWidth, int screenHeight) {
    if (msg == NULL || msg[0] == '\0') return;
    int panelW = 520;
    int panelH = (int)(28 * UiScale());
    int panelX = (screenWidth - panelW) / 2;
    int panelY = screenHeight - 138;
    DrawRectangle(panelX, panelY, panelW, panelH, (Color){35, 45, 60, 210});
    DrawRectangle(panelX, panelY, panelW, 2, (Color){120, 170, 230, 230});
    DrawRectangleLines(panelX, panelY, panelW, panelH, (Color){90, 130, 180, 180});
    DrawText(msg, panelX + 10, panelY + (int)(6 * UiScale()), UIFont(12), (Color){190, 220, 255, 240});
}

void DrawStarvationWarning(bool isStarving, bool noFood, int food, int villagerCount, int screenHeight, int screenWidth) {
    if (isStarving && noFood) {
        int panelW = 700;
        int panelH = (int)(52 * UiScale());
        int panelX = (screenWidth - panelW) / 2;
        int panelY = 174;
        
        DrawRectangle(panelX, panelY, panelW, panelH, UI_STATE_DANGER);
        DrawRectangle(panelX, panelY, panelW, 3, UI_STATE_DANGER_BORDER);
        DrawRectangleLines(panelX, panelY, panelW, panelH, (Color){185, 92, 88, 220});
        for (int x = panelX + 8; x < panelX + panelW - 8; x += 22) {
            DrawLine(x, panelY + panelH - 14, x + 10, panelY + panelH - 4, (Color){240, 180, 170, 120});
        }
        DrawText("[!!] CRITICAL STARVATION", panelX + 14, panelY + (int)(6 * UiScale()), UIFont(15), (Color){255, 220, 220, 255});
        DrawText(TextFormat("Food %d for %d villagers - build gatherers now", food, villagerCount), panelX + 14, panelY + (int)(26 * UiScale()), UIFont(13), (Color){255, 180, 170, 255});
    } else if (isStarving) {
        int panelW = 700;
        int panelH = (int)(40 * UiScale());
        int panelX = (screenWidth - panelW) / 2;
        int panelY = 174;
        
        DrawRectangle(panelX, panelY, panelW, panelH, UI_STATE_WARNING);
        DrawRectangle(panelX, panelY, panelW, 3, UI_STATE_WARNING_BORDER);
        DrawRectangleLines(panelX, panelY, panelW, panelH, (Color){176, 132, 86, 220});
        DrawText("[!] LOW FOOD - production declining", panelX + 14, panelY + (int)(10 * UiScale()), UIFont(14), (Color){255, 235, 185, 255});
    }
}

void DrawAgeAdvanceButton(Age currentAge, bool canAdvance, int screenW, int screenH) {
    if (!canAdvance) return;
    
    Rectangle advanceBtn = {(float)(screenW - 280), (float)(screenH - 80), 260.0f, 60.0f};
    DrawRectangleRounded(advanceBtn, 0.1f, 8, UI_STATE_ACTIVE);
    DrawRectangleLinesEx(advanceBtn, 2.0f, UI_STATE_ACTIVE_BORDER);
    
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
    
    DrawRectangleRounded(continueBtn, 0.2f, 8, UI_STATE_ACTIVE);
    DrawRectangleLinesEx(continueBtn, 2.0f, UI_STATE_ACTIVE_BORDER);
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
void DrawDifficultyMenu(int legacyPoints, const char *perkSummary, int screenW, int screenH) {
    DrawRectangle(0, 0, screenW, screenH, UI_MODAL_OVERLAY);
    Rectangle panel = GetMenuPanelRect(MENU_DIFFICULTY, screenW, screenH);
    int panelX = (int)panel.x;
    int panelY = (int)panel.y;
    int panelW = (int)panel.width;
    int panelH = (int)panel.height;
    DrawModalChrome(panel);
    
    // Title
    DrawText("SELECT DIFFICULTY", panelX + 40, panelY + 20, 24, (Color){255, 200, 100, 255});
    
    // Difficulty options (mouse-first)
    int optionY = panelY + 80;
    int optionSpacing = 70;
    
    // EASY
    Color easyColor = IsKeyDown(KEY_ONE) ? (Color){100, 200, 100, 255} : (Color){100, 200, 100, 200};
    DrawRectangle(panelX + 30, optionY - 2, 30, 24, IsKeyDown(KEY_ONE) ? (Color){60, 100, 60, 200} : (Color){40, 70, 40, 150});
    DrawRectangleLines(panelX + 30, optionY - 2, 30, 24, easyColor);
    DrawText("E", panelX + 39, optionY + 2, 16, easyColor);
    DrawText("EASY", panelX + 70, optionY, 18, easyColor);
    DrawText("Relaxed, forgiving gameplay", panelX + 70, optionY + 22, 12, (Color){150, 200, 150, 200});
    
    // NORMAL
    optionY += optionSpacing;
    Color normalColor = IsKeyDown(KEY_TWO) ? (Color){200, 200, 100, 255} : (Color){200, 200, 100, 200};
    DrawRectangle(panelX + 30, optionY - 2, 30, 24, IsKeyDown(KEY_TWO) ? (Color){100, 100, 60, 200} : (Color){70, 70, 40, 150});
    DrawRectangleLines(panelX + 30, optionY - 2, 30, 24, normalColor);
    DrawText("N", panelX + 39, optionY + 2, 16, normalColor);
    DrawText("NORMAL", panelX + 70, optionY, 18, normalColor);
    DrawText("Balanced challenge", panelX + 70, optionY + 22, 12, (Color){200, 200, 150, 200});
    
    // HARD
    optionY += optionSpacing;
    Color hardColor = IsKeyDown(KEY_THREE) ? (Color){200, 100, 100, 255} : (Color){200, 100, 100, 200};
    DrawRectangle(panelX + 30, optionY - 2, 30, 24, IsKeyDown(KEY_THREE) ? (Color){100, 60, 60, 200} : (Color){70, 40, 40, 150});
    DrawRectangleLines(panelX + 30, optionY - 2, 30, 24, hardColor);
    DrawText("H", panelX + 39, optionY + 2, 16, hardColor);
    DrawText("HARD", panelX + 70, optionY, 18, hardColor);
    DrawText("Intense and punishing", panelX + 70, optionY + 22, 12, (Color){200, 150, 150, 200});
    
    // DEV MODE
    optionY += optionSpacing;
    Color devColor = IsKeyDown(KEY_ZERO) ? (Color){150, 150, 255, 255} : (Color){150, 150, 255, 200};
    DrawRectangle(panelX + 30, optionY - 2, 30, 24, IsKeyDown(KEY_ZERO) ? (Color){80, 80, 150, 200} : (Color){60, 60, 100, 150});
    DrawRectangleLines(panelX + 30, optionY - 2, 30, 24, devColor);
    DrawText("D", panelX + 39, optionY + 2, 16, devColor);
    DrawText("DEV MODE", panelX + 70, optionY, 18, devColor);
    DrawText("Test Medieval Age immediately", panelX + 70, optionY + 22, 12, (Color){180, 180, 200, 200});
    
    // Instructions
    DrawText("Click a difficulty to start", panelX + 40, panelY + panelH - 60, 14, (Color){150, 150, 150, 200});
    DrawText(TextFormat("Legacy Points: %d", legacyPoints), panelX + 40, panelY + panelH - 40, 14, (Color){220, 190, 130, 240});
    DrawText(perkSummary ? perkSummary : "Perks: none", panelX + 40, panelY + panelH - 22, 12, (Color){185, 170, 145, 220});
}

void DrawMainMenu(int screenW, int screenH) {
    DrawRectangle(0, 0, screenW, screenH, UI_MODAL_OVERLAY);
    Rectangle panel = GetMenuPanelRect(MENU_MAIN, screenW, screenH);
    Rectangle closeRect = GetMenuCloseRect(MENU_MAIN, screenW, screenH);
    Vector2 mouse = GetMousePosition();
    bool closeHovered = CheckCollisionPointRec(mouse, closeRect);
    int panelW = (int)panel.width;
    int panelH = (int)panel.height;
    int panelX = (int)panel.x;
    int panelY = (int)panel.y;
    DrawModalChrome(panel);
    
    // Title with better styling
    DrawText("⚔ KINGDOM BUILDER ⚔", panelX + 20, panelY + 15, 22, (Color){255, 200, 100, 255});
    
    // Mouse-centric pause options
    int optionY = panelY + 70;
    int optionSpacing = 60;
    
    Rectangle saveRect = {(float)(panelX + 22), (float)(optionY - 8), (float)(panelW - 64), 42.0f};
    Rectangle settingsRect = {(float)(panelX + 22), (float)(optionY + optionSpacing - 8), (float)(panelW - 64), 42.0f};
    Rectangle resumeRect = {(float)(panelX + 22), (float)(optionY + optionSpacing * 2 - 8), (float)(panelW - 64), 42.0f};
    DrawMenuButton(saveRect, "SAVE / LOAD", 16, CheckCollisionPointRec(mouse, saveRect) ? UI_BTN_HOVER : UI_BTN_NORMAL);
    DrawText("Manage save slots", panelX + 70, optionY + 18, 12, (Color){150, 150, 150, 200});
    
    optionY += optionSpacing;
    DrawMenuButton(settingsRect, "SETTINGS", 16, CheckCollisionPointRec(mouse, settingsRect) ? UI_BTN_HOVER : UI_BTN_NORMAL);
    DrawText("Game options and toggles", panelX + 70, optionY + 18, 12, (Color){150, 150, 150, 200});
    
    optionY += optionSpacing;
    DrawMenuButton(resumeRect, "RESUME", 16, CheckCollisionPointRec(mouse, resumeRect) ? UI_BTN_HOVER : UI_BTN_NORMAL);
    DrawText("Return to the game", panelX + 70, optionY + 18, 12, (Color){150, 150, 150, 200});
    DrawMenuButton(closeRect, "X", 14, closeHovered ? UI_BTN_HOVER : UI_BTN_NORMAL);
    
    // Instructions at bottom with separator
    DrawLine(panelX + 20, panelY + panelH - 40, panelX + panelW - 20, panelY + panelH - 40, (Color){100, 90, 80, 150});
    DrawText("Click option, outside, X, or ESC to close", panelX + 30, panelY + panelH - 25, 12, (Color){200, 150, 80, 255});
}

void DrawStartupMenu(int screenW, int screenH) {
    DrawRectangle(0, 0, screenW, screenH, UI_MODAL_OVERLAY);
    Rectangle panel = GetMenuPanelRect(MENU_MAIN, screenW, screenH);
    Vector2 mouse = GetMousePosition();
    int panelW = (int)panel.width;
    int panelH = (int)panel.height;
    int panelX = (int)panel.x;
    int panelY = (int)panel.y;
    DrawModalChrome(panel);

    DrawText("⚔ KINGDOM BUILDER ⚔", panelX + 20, panelY + 15, UIFont(22), (Color){255, 200, 100, 255});

    int optionY = panelY + 64;
    int optionSpacing = 50;
    Rectangle playRect = {(float)(panelX + 22), (float)(optionY - 8), (float)(panelW - 44), 38.0f};
    Rectangle continueRect = {(float)(panelX + 22), (float)(optionY + optionSpacing - 8), (float)(panelW - 44), 38.0f};
    Rectangle loadRect = {(float)(panelX + 22), (float)(optionY + optionSpacing * 2 - 8), (float)(panelW - 44), 38.0f};
    Rectangle settingsRect = {(float)(panelX + 22), (float)(optionY + optionSpacing * 3 - 8), (float)(panelW - 44), 38.0f};
    Rectangle exitRect = {(float)(panelX + 22), (float)(optionY + optionSpacing * 4 - 8), (float)(panelW - 44), 38.0f};
    DrawMenuButton(playRect, "PLAY", UIFont(16), CheckCollisionPointRec(mouse, playRect) ? UI_BTN_HOVER : UI_BTN_NORMAL);
    DrawMenuButton(continueRect, "CONTINUE", UIFont(16), CheckCollisionPointRec(mouse, continueRect) ? UI_BTN_HOVER : UI_BTN_NORMAL);
    DrawMenuButton(loadRect, "LOAD GAME", UIFont(16), CheckCollisionPointRec(mouse, loadRect) ? UI_BTN_HOVER : UI_BTN_NORMAL);
    DrawMenuButton(settingsRect, "SETTINGS", UIFont(16), CheckCollisionPointRec(mouse, settingsRect) ? UI_BTN_HOVER : UI_BTN_NORMAL);
    DrawMenuButton(exitRect, "EXIT", UIFont(16), CheckCollisionPointRec(mouse, exitRect) ? UI_BTN_HOVER : UI_BTN_NORMAL);

    DrawLine(panelX + 20, panelY + panelH - 34, panelX + panelW - 20, panelY + panelH - 34, (Color){100, 90, 80, 150});
    DrawText("Mouse-first startup menu", panelX + 30, panelY + panelH - 22, UIFont(12), (Color){200, 150, 80, 255});
}

void DrawBuildMenu(Age currentAge, BuildMode selectedMode, int screenW, int screenH) {
    DrawRectangle(0, 0, screenW, screenH, UI_MODAL_OVERLAY);
    Rectangle panel = GetMenuPanelRect(MENU_BUILD, screenW, screenH);
    Rectangle closeRect = GetMenuCloseRect(MENU_BUILD, screenW, screenH);
    Vector2 mouse = GetMousePosition();
    int panelW = (int)panel.width;
    int panelH = (int)panel.height;
    int panelX = (int)panel.x;
    int panelY = (int)panel.y;
    DrawModalChrome(panel);
    DrawMenuButton(closeRect, "X", 14, CheckCollisionPointRec(mouse, closeRect) ? UI_BTN_HOVER : UI_BTN_NORMAL);
    
    // Title
    DrawText("BUILD MENU", panelX + 20, panelY + 15, 24, (Color){255, 200, 100, 255});
    DrawText(TextFormat("Current: %s", GetBuildModeName(selectedMode)), panelX + 240, panelY + 20, 16, (Color){210, 180, 120, 255});
    
    int itemX = panelX + 30;
    int itemY = panelY + 60;
    int itemSpacing = 36;
    
    // Building list with costs and requirements
    struct { const char* name; const char* cost; int reqAge; } buildings[] = {
        {"Hut", "4 Wood, 2 Stone", AGE_STONE},
        {"Gatherer", "3 Wood, 1 Stone", AGE_STONE},
        {"Campfire", "5 Wood", AGE_STONE},
        {"Road", "1 Wood", AGE_STONE},
        {"Mine", "6 Wood, 4 Stone", AGE_BRONZE},
        {"Workshop", "5 Wood, 3 Stone, 4 Metal", AGE_IRON},
        {"Tavern", "6 Wood, 2 Stone, 2 Metal", AGE_BRONZE},
        {"Smelter", "8 Wood, 5 Stone", AGE_BRONZE},
        {"Barracks", "8 Wood, 4 Stone, 2 Metal", AGE_MEDIEVAL},
        {"Monument", "50 Wood, 50 Stone, 10 Metal", AGE_IRON}
    };
    
    for (int i = 0; i < 10; i++) {
        Rectangle itemRect = {(float)(itemX - 10), (float)(itemY - 4), 468.0f, 24.0f};
        bool available = (currentAge >= buildings[i].reqAge);
        bool hovered = CheckCollisionPointRec(mouse, itemRect);
        bool selected = (selectedMode == (BuildMode)i);
        Color textColor = available ? (selected ? (Color){255, 220, 120, 255} : (Color){255, 255, 255, 255}) : (Color){100, 100, 100, 150};
        Color costColor = available ? (Color){150, 180, 150, 200} : (Color){100, 100, 100, 120};
        if (selected || (available && hovered)) {
            UiButtonState state = selected ? UI_BTN_ACTIVE : UI_BTN_HOVER;
            Color fill, border, text;
            GetButtonColors(state, &fill, &border, &text);
            DrawRectangleRounded(itemRect, 0.08f, 4, fill);
            DrawRectangleRoundedLines(itemRect, 0.08f, 4, border);
        }
        
        // Draw number and name
        DrawText(TextFormat("%d.", i + 1), itemX, itemY, 18, textColor);
        DrawText(buildings[i].name, itemX + 30, itemY, 18, textColor);
        
        // Draw cost
        DrawText(buildings[i].cost, itemX + 200, itemY, 14, costColor);
        
        itemY += itemSpacing;
    }
    
    // Instructions at bottom
    DrawLine(panelX + 20, panelY + panelH - 50, panelX + panelW - 20, panelY + panelH - 50, (Color){100, 90, 80, 150});
    DrawText("Click a building | Click outside, X, or ESC to close", panelX + 30, panelY + panelH - 30, 12, (Color){200, 150, 80, 255});
}

void DrawResearchMenu(int advancedFarming, int metalworking, int defense, int logistics, int commandDrills,
                      int smelterUpgradeLevel, int workshopUpgradeLevel, int tavernUpgradeLevel, int barracksUpgradeLevel,
                      Age currentAge, int screenW, int screenH) {
    DrawRectangle(0, 0, screenW, screenH, UI_MODAL_OVERLAY);
    Rectangle panel = GetMenuPanelRect(MENU_RESEARCH, screenW, screenH);
    Rectangle closeRect = GetMenuCloseRect(MENU_RESEARCH, screenW, screenH);
    Vector2 mouse = GetMousePosition();
    int panelW = (int)panel.width;
    int panelH = (int)panel.height;
    int panelX = (int)panel.x;
    int panelY = (int)panel.y;
    DrawModalChrome(panel);
    DrawMenuButton(closeRect, "X", 14, CheckCollisionPointRec(mouse, closeRect) ? UI_BTN_HOVER : UI_BTN_NORMAL);
    
    // Title
    DrawText("RESEARCH", panelX + 30, panelY + 15, 24, (Color){255, 200, 100, 255});
    DrawText("Press key to start research (takes ~10 seconds)", panelX + 30, panelY + 45, 12, (Color){180, 180, 180, 200});
    
    int itemY = panelY + 75;
    int itemSpacing = 54;
    
    // Research items
    struct { int key; const char* name; int* status; int reqAge; } research[] = {
        {KEY_ONE, "Advanced Farming", &advancedFarming, AGE_BRONZE},
        {KEY_TWO, "Metalworking", &metalworking, AGE_BRONZE},
        {KEY_THREE, "Defense", &defense, AGE_MEDIEVAL},
        {KEY_FOUR, "Logistics", &logistics, AGE_IRON},
        {KEY_FIVE, "Command Drills", &commandDrills, AGE_MEDIEVAL}
    };
    
    for (int i = 0; i < 5; i++) {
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
    
    int upgradesY = panelY + 346;
    DrawLine(panelX + 20, upgradesY - 10, panelX + panelW - 20, upgradesY - 10, (Color){100, 90, 80, 130});
    DrawText("BUILDING UPGRADES", panelX + 30, upgradesY, 14, (Color){230, 190, 120, 240});
    DrawText(TextFormat("[8] Smelter L%d (need Logistics/Trade Network)", smelterUpgradeLevel), panelX + 30, upgradesY + 24, 12, (Color){190, 190, 190, 220});
    DrawText(TextFormat("[9] Workshop L%d (need Logistics/Trade Network)", workshopUpgradeLevel), panelX + 30, upgradesY + 42, 12, (Color){190, 190, 190, 220});
    DrawText(TextFormat("[J] Tavern L%d (need Logistics I)", tavernUpgradeLevel), panelX + 30, upgradesY + 60, 12, (Color){190, 190, 190, 220});
    DrawText(TextFormat("[G] Barracks L%d (need Command Drills I)", barracksUpgradeLevel), panelX + 30, upgradesY + 78, 12, (Color){190, 190, 190, 220});
    DrawText("[V] Frontier Doctrine (after Frontier Accord step 1)", panelX + 30, upgradesY + 96, 12, (Color){170, 205, 235, 230});

    // Instructions at bottom
    DrawLine(panelX + 20, panelY + panelH - 40, panelX + panelW - 20, panelY + panelH - 40, (Color){100, 90, 80, 150});
    DrawText("Press 1-9/J/G/V, or click outside/X/ESC to close", panelX + 30, panelY + panelH - 25, 12, (Color){200, 150, 80, 255});
}

void DrawMenuSettings(int screenW, int screenH) {
    DrawRectangle(0, 0, screenW, screenH, UI_MODAL_OVERLAY);
    Rectangle panel = GetMenuPanelRect(MENU_SETTINGS, screenW, screenH);
    Rectangle closeRect = GetMenuCloseRect(MENU_SETTINGS, screenW, screenH);
    Vector2 mouse = GetMousePosition();
    int panelW = (int)panel.width;
    int panelH = (int)panel.height;
    int panelX = (int)panel.x;
    int panelY = (int)panel.y;
    DrawModalChrome(panel);
    DrawMenuButton(closeRect, "X", 14, CheckCollisionPointRec(mouse, closeRect) ? UI_BTN_HOVER : UI_BTN_NORMAL);
    
    // Title
    DrawText("SETTINGS", panelX + 30, panelY + 15, UIFont(24), (Color){255, 200, 100, 255});
    
    int itemY = panelY + 65;
    int itemSpacing = 50;
    
    // Settings options with icons
    DrawCircle(panelX + 20, itemY + 10, 3, (Color){200, 150, 80, 200});
    DrawText("Graphics", panelX + 30, itemY, UIFont(16), (Color){200, 200, 200, 255});
    DrawText("Future upgrade", panelX + 160, itemY, UIFont(13), (Color){150, 150, 150, 200});
    
    itemY += itemSpacing;
    DrawCircle(panelX + 20, itemY + 10, 3, (Color){150, 180, 220, 200});
    DrawText("Audio", panelX + 30, itemY, UIFont(16), (Color){200, 200, 200, 255});
    DrawText("Future upgrade", panelX + 160, itemY, UIFont(13), (Color){150, 150, 150, 200});
    
    itemY += itemSpacing;
    DrawCircle(panelX + 20, itemY + 10, 3, (Color){200, 100, 100, 200});
    DrawText("Difficulty", panelX + 30, itemY, UIFont(16), (Color){200, 200, 200, 255});
    DrawText("Future upgrade", panelX + 160, itemY, UIFont(13), (Color){150, 150, 150, 200});
    
    itemY += itemSpacing;
    DrawCircle(panelX + 20, itemY + 10, 3, (Color){150, 200, 150, 200});
    DrawText("Help", panelX + 30, itemY, UIFont(16), (Color){200, 200, 200, 255});
    DrawText("Press H in-game", panelX + 160, itemY, UIFont(13), (Color){150, 200, 150, 200});

    int scaleY = panelY + panelH - 88;
    Rectangle defaultScaleRect = {(float)(panelX + 30), (float)scaleY, 120.0f, 30.0f};
    Rectangle largeScaleRect = {(float)(panelX + 162), (float)scaleY, 120.0f, 30.0f};
    UiButtonState defaultState = (gUiTextScalePreset == UI_TEXT_SCALE_DEFAULT) ? UI_BTN_ACTIVE : (CheckCollisionPointRec(mouse, defaultScaleRect) ? UI_BTN_HOVER : UI_BTN_NORMAL);
    UiButtonState largeState = (gUiTextScalePreset == UI_TEXT_SCALE_LARGE) ? UI_BTN_ACTIVE : (CheckCollisionPointRec(mouse, largeScaleRect) ? UI_BTN_HOVER : UI_BTN_NORMAL);
    DrawText("Text Scale", panelX + 30, scaleY - 18, UIFont(12), (Color){195, 185, 175, 230});
    DrawMenuButton(defaultScaleRect, "Default", 13, defaultState);
    DrawMenuButton(largeScaleRect, "Large", 13, largeState);
    
    // Instructions at bottom
    DrawLine(panelX + 20, panelY + panelH - 40, panelX + panelW - 20, panelY + panelH - 40, (Color){100, 90, 80, 150});
    DrawText("Click scale buttons, outside, X, or ESC to close", panelX + 30, panelY + panelH - 25, UIFont(12), (Color){200, 150, 80, 255});
}

bool HandleMenuSettingsClick(Vector2 mouse, int screenW, int screenH) {
    Rectangle panel = GetMenuPanelRect(MENU_SETTINGS, screenW, screenH);
    int panelX = (int)panel.x;
    int panelY = (int)panel.y;
    int panelH = (int)panel.height;
    int scaleY = panelY + panelH - 88;
    Rectangle defaultScaleRect = {(float)(panelX + 30), (float)scaleY, 120.0f, 30.0f};
    Rectangle largeScaleRect = {(float)(panelX + 162), (float)scaleY, 120.0f, 30.0f};
    if (CheckCollisionPointRec(mouse, defaultScaleRect)) {
        gUiTextScalePreset = UI_TEXT_SCALE_DEFAULT;
        return true;
    }
    if (CheckCollisionPointRec(mouse, largeScaleRect)) {
        gUiTextScalePreset = UI_TEXT_SCALE_LARGE;
        return true;
    }
    return false;
}

static void FormatSaveSlotTimestamp(time_t ts, char *out, int outSize) {
    if (ts <= 0) {
        snprintf(out, outSize, "Unknown time");
        return;
    }
    struct tm localTm = {0};
#if defined(_WIN32)
    localtime_s(&localTm, &ts);
#else
    localtime_r(&ts, &localTm);
#endif
    strftime(out, outSize, "%Y-%m-%d %H:%M", &localTm);
}

void DrawSaveLoadMenu(int screenW, int screenH, const SaveSlotMetadata slotMeta[MAX_SAVE_SLOTS], int hoveredSlot, bool hoverIsSave, const char *actionHint) {
    DrawRectangle(0, 0, screenW, screenH, UI_MODAL_OVERLAY);
    Rectangle panel = GetMenuPanelRect(MENU_SAVE, screenW, screenH);
    Rectangle closeRect = GetMenuCloseRect(MENU_SAVE, screenW, screenH);
    Vector2 mouse = GetMousePosition();
    int panelW = (int)panel.width;
    int panelH = (int)panel.height;
    int panelX = (int)panel.x;
    int panelY = (int)panel.y;
    DrawModalChrome(panel);
    DrawMenuButton(closeRect, "X", 14, CheckCollisionPointRec(mouse, closeRect) ? UI_BTN_HOVER : UI_BTN_NORMAL);
    
    // Title
    DrawText("SAVE & LOAD GAME", panelX + 30, panelY + 15, UIFont(24), (Color){255, 200, 100, 255});
    
    // Two columns: Save and Load
    int colWidth = (panelW - 70) / 2;
    int col1X = panelX + 20;
    int col2X = panelX + 30 + colWidth;
    int contentY = panelY + 65;
    
    // SAVE COLUMN
    DrawText("SAVE GAME", col1X, contentY, UIFont(18), (Color){200, 200, 200, 255});
    DrawLine(col1X, contentY + 22, col1X + colWidth, contentY + 22, (Color){100, 90, 80, 150});
    
    int slotY = contentY + 36;
    int slotSpacing = 58;
    
    for (int i = 0; i < MAX_SAVE_SLOTS; i++) {
        Rectangle slot = {(float)col1X, (float)slotY, (float)colWidth, 48};
        bool isHovered = CheckCollisionPointRec(mouse, slot);
        DrawMenuButton(slot, TextFormat("Slot %d", i + 1), 14, isHovered ? UI_BTN_HOVER : UI_BTN_NORMAL);

        const SaveSlotMetadata *meta = &slotMeta[i];
        if (!meta->exists) {
            DrawText("Empty slot", col1X + 92, slotY + 7, UIFont(12), (Color){168, 164, 158, 210});
            DrawText("Click to save current run", col1X + 92, slotY + 24, UIFont(11), (Color){140, 140, 140, 185});
        } else {
            char summary[96] = "";
            char stamp[64] = "";
            FormatSaveSlotTimestamp(meta->timestamp, stamp, sizeof(stamp));
            snprintf(summary, sizeof(summary), "%s Age | Pop %d | F:%d W:%d", meta->is_compatible ? GetAgeLabel(meta->age) : "Unreadable", meta->population, meta->food, meta->wood);
            DrawText(summary, col1X + 92, slotY + 7, UIFont(12), meta->is_compatible ? (Color){176, 196, 168, 225} : (Color){206, 138, 128, 220});
            DrawText(stamp, col1X + 92, slotY + 24, UIFont(11), (Color){140, 140, 140, 185});
        }
        slotY += slotSpacing;
    }
    
    // LOAD COLUMN
    DrawText("LOAD GAME", col2X, contentY, UIFont(18), (Color){200, 200, 200, 255});
    DrawLine(col2X, contentY + 22, col2X + colWidth, contentY + 22, (Color){100, 90, 80, 150});
    
    slotY = contentY + 40;
    for (int i = 0; i < MAX_SAVE_SLOTS; i++) {
        Rectangle slot = {(float)col2X, (float)slotY, (float)colWidth, 48};
        bool isHovered = CheckCollisionPointRec(mouse, slot);
        DrawMenuButton(slot, TextFormat("Slot %d", i + 1), 14, isHovered ? UI_BTN_HOVER : UI_BTN_NORMAL);

        const SaveSlotMetadata *meta = &slotMeta[i];
        if (!meta->exists) {
            DrawText("Empty slot", col2X + 92, slotY + 7, UIFont(12), (Color){168, 164, 158, 210});
            DrawText("Nothing to load", col2X + 92, slotY + 24, UIFont(11), (Color){140, 140, 140, 185});
        } else if (!meta->is_compatible) {
            DrawText("Needs migration / incompatible", col2X + 92, slotY + 7, UIFont(12), (Color){214, 142, 126, 220});
            DrawText("Try another slot or newer build", col2X + 92, slotY + 24, UIFont(11), (Color){170, 140, 126, 200});
        } else {
            char summary[96] = "";
            char stamp[64] = "";
            FormatSaveSlotTimestamp(meta->timestamp, stamp, sizeof(stamp));
            snprintf(summary, sizeof(summary), "%s Age | Pop %d | S:%d M:%d", GetAgeLabel(meta->age), meta->population, meta->stone, meta->metal);
            DrawText(summary, col2X + 92, slotY + 7, UIFont(12), (Color){176, 196, 168, 225});
            DrawText(stamp, col2X + 92, slotY + 24, UIFont(11), (Color){140, 140, 140, 185});
        }
        slotY += slotSpacing;
    }
    
    // Instructions at bottom
    DrawLine(panelX + 20, panelY + panelH - 40, panelX + panelW - 20, panelY + panelH - 40, (Color){100, 90, 80, 150});
    if (actionHint && actionHint[0]) {
        DrawText(actionHint, panelX + 26, panelY + panelH - 25, UIFont(12), (Color){210, 186, 142, 245});
    } else if (hoveredSlot >= 0 && hoveredSlot < MAX_SAVE_SLOTS) {
        DrawText(hoverIsSave ? "Click to overwrite this slot." : "Click to load this slot.", panelX + 26, panelY + panelH - 25, UIFont(12), (Color){210, 186, 142, 245});
    } else {
        DrawText("Mouse-first: click slot to save/load, outside/X/ESC to close", panelX + 26, panelY + panelH - 25, UIFont(12), (Color){200, 150, 80, 255});
    }
}

MenuState HandleMenuInput(MenuState currentMenu) {
    if (currentMenu == MENU_MAIN) {
        if (IsKeyPressed(KEY_S)) return MENU_SETTINGS;
        if (IsKeyPressed(KEY_V)) return MENU_SAVE;
    }
    return currentMenu;
}

void InitializeUI(void) {
    // Initialize any UI-related resources here
    // Currently empty, but reserved for future initialization
}

void SetUITextScalePreset(UITextScalePreset preset) {
    gUiTextScalePreset = (preset == UI_TEXT_SCALE_LARGE) ? UI_TEXT_SCALE_LARGE : UI_TEXT_SCALE_DEFAULT;
}

UITextScalePreset GetUITextScalePreset(void) {
    return gUiTextScalePreset;
}

float GetUITextScale(void) {
    return UiScale();
}

void DrawCombatStatusPanel(int militiaCount, int barbarianCount, int waveCount, int screenWidth, int screenHeight) {
    // This function is now integrated into DrawGameBottomBar()
    // Keeping empty for compatibility - combat status is drawn in the bottom HUD bar
}

// AoE-style bottom HUD bar consolidating combat, research, and key info
void DrawGameBottomBar(int food, int wood, int stone, int metal, int storageCap, float stability, 
                       int militiaCount, int barbarianCount, int waveCount,
                       const char *waveTypeText,
                       int advancedFarming, float farmingResearch, 
                       int metalworking, float metalResearch, 
                       int defense, float defenseResearch,
                       int ore, int goods,
                       int smelterOutput, int workshopOutput,
                       bool smelterBlocked, bool workshopBlocked,
                       int logisticsConnected, int logisticsStrained, int logisticsIsolated,
                       int logisticsDroppedFood, int logisticsDroppedOre, int logisticsDroppedGoods,
                       int smelterUpgradeLevel, int workshopUpgradeLevel,
                       int tavernUpgradeLevel, int barracksUpgradeLevel,
                       VillagerWorkPolicy workPolicy, bool emergencyPolicy,
                       bool rallyActive, bool defenseActive, int targetPriority,
                       int guardCount, int spearCount, int skirmisherCount,
                       const char *counterplayHint,
                       int territoryCoreTiles, int territoryFrontierTiles,
                       float territoryProdBonusPct, float territoryDefenseBonusPct,
                       Age age, int screenWidth, int screenHeight) {
    int font9 = UIFont(9);
    int font10 = UIFont(10);
    int font13 = UIFont(13);
    bool foodCritical = (food <= 0);
    bool foodLow = (food < storageCap * 0.3f);
    bool stabilityCritical = (stability < 33.0f);
    bool combatEmergency = (waveCount > 0 && barbarianCount > militiaCount);
    bool hasEmergency = foodCritical || stabilityCritical || combatEmergency;

    // Bottom bar dimensions (like AoE)
    int barHeight = 104;
    int barY = screenHeight - barHeight;
    
    // Draw background bar with better definition
    DrawRectangle(0, barY, screenWidth, barHeight, (Color){40, 35, 30, 245});
    DrawLine(0, barY, screenWidth, barY, (Color){200, 150, 80, 255});
    DrawRectangleLines(0, barY, screenWidth, barHeight, (Color){150, 120, 80, 150});
    
    int sectionX = 16;
    int labelY = barY + 7;
    int valueY = barY + 24;
    int subLabelY = barY + 46;
    int econY = barY + 68;
    int colSpacing = 72;
    char foodBuf[16], woodBuf[16], stoneBuf[16], metalBuf[16];
    char militiaBuf[16], barbarianBuf[16], waveBuf[16];
    char oreBuf[16], goodsBuf[16];
    FormatCompactInt(food, foodBuf, sizeof(foodBuf));
    FormatCompactInt(wood, woodBuf, sizeof(woodBuf));
    FormatCompactInt(stone, stoneBuf, sizeof(stoneBuf));
    FormatCompactInt(metal, metalBuf, sizeof(metalBuf));
    FormatCompactInt(ore, oreBuf, sizeof(oreBuf));
    FormatCompactInt(goods, goodsBuf, sizeof(goodsBuf));
    FormatCompactInt(militiaCount, militiaBuf, sizeof(militiaBuf));
    FormatCompactInt(barbarianCount, barbarianBuf, sizeof(barbarianBuf));
    FormatCompactInt(waveCount, waveBuf, sizeof(waveBuf));
    
    // === SECTION 1: Resources ===
    DrawText("RESOURCES", sectionX, labelY, font10, (Color){255, 200, 100, 255});
    
    // Food
    DrawCircle(sectionX + 6, valueY + 1, 3, (Color){100, 200, 100, 255});
    DrawText(foodBuf, sectionX + 16, valueY - 4, font13,
        foodLow ? (Color){255, 100, 100, 255} : (Color){200, 200, 200, 255});
    
    // Wood
    DrawCircle(sectionX + colSpacing + 6, valueY + 1, 3, (Color){180, 140, 80, 255});
    DrawText(woodBuf, sectionX + colSpacing + 16, valueY - 4, font13, (Color){200, 200, 200, 255});
    
    // Stone
    DrawCircle(sectionX + colSpacing * 2 + 6, valueY + 1, 3, (Color){140, 140, 140, 255});
    DrawText(stoneBuf, sectionX + colSpacing * 2 + 16, valueY - 4, font13, (Color){200, 200, 200, 255});
    
    // Metal
    DrawCircle(sectionX + colSpacing * 3 + 6, valueY + 1, 3, (Color){255, 220, 100, 255});
    DrawText(metalBuf, sectionX + colSpacing * 3 + 16, valueY - 4, font13, (Color){200, 200, 200, 255});
    
    // Resource labels below numbers (small)
    DrawText("Food", sectionX + 16, subLabelY, font9, (Color){150, 150, 150, 220});
    DrawText("Wood", sectionX + colSpacing + 16, subLabelY, font9, (Color){150, 150, 150, 220});
    DrawText("Stone", sectionX + colSpacing * 2 + 16, subLabelY, font9, (Color){150, 150, 150, 220});
    DrawText("Metal", sectionX + colSpacing * 3 + 16, subLabelY, font9, (Color){150, 150, 150, 220});

    // Stability indicator (moved from removed top panel)
    Color stabilityColor = (stability >= 66.0f) ? (Color){100, 200, 100, 255} :
                          (stability >= 33.0f) ? (Color){255, 200, 80, 255} :
                          (Color){255, 100, 100, 255};
    float stabilityBarW = 130.0f;
    float stabilityFillW = (stability / 100.0f) * stabilityBarW;
    if (stabilityFillW < 0.0f) stabilityFillW = 0.0f;
    if (stabilityFillW > stabilityBarW) stabilityFillW = stabilityBarW;
    DrawText(stabilityCritical ? "Stability [!]" : "Stability [OK]", sectionX + 310, subLabelY, font9, (Color){150, 150, 150, 220});
    DrawRectangle(sectionX + 364, subLabelY + 2, (int)stabilityBarW, 8, (Color){80, 75, 70, 220});
    DrawRectangle(sectionX + 364, subLabelY + 2, (int)stabilityFillW, 8, stabilityColor);
    DrawRectangleLines(sectionX + 364, subLabelY + 2, (int)stabilityBarW, 8, (Color){130, 115, 95, 220});
    DrawText(TextFormat("%.0f%%", stability), sectionX + 500, subLabelY, font9, stabilityColor);

    // Economy throughput line (ore -> metal -> goods)
    DrawText(TextFormat("Ore %s  ->  Metal %s  ->  Goods %s", oreBuf, metalBuf, goodsBuf), sectionX, econY, font10, (Color){170, 170, 170, 225});
    DrawText(TextFormat("Smelter %+d%s  Workshop %+d%s",
             smelterOutput, smelterBlocked ? " (blocked)" : "",
             workshopOutput, workshopBlocked ? " (blocked)" : ""),
             sectionX + 250, econY, font10, (Color){200, 170, 120, 225});
    Color logisticsColor = logisticsIsolated > 0 ? (Color){255, 110, 110, 230} :
                           logisticsStrained > 0 ? (Color){255, 205, 120, 230} :
                           (Color){140, 220, 160, 230};
    DrawText(TextFormat("Route C:%d S:%d I:%d  Lost F:%d O:%d G:%d",
             logisticsConnected, logisticsStrained, logisticsIsolated,
             logisticsDroppedFood, logisticsDroppedOre, logisticsDroppedGoods),
             sectionX + 250, econY + 14, font10, logisticsColor);
    DrawText(TextFormat("Upgrades S:%d W:%d T:%d B:%d",
             smelterUpgradeLevel, workshopUpgradeLevel, tavernUpgradeLevel, barracksUpgradeLevel),
             sectionX + 620, econY, font10, (Color){200, 190, 140, 225});

    const char *policyName = "Balanced";
    if (workPolicy == WORK_POLICY_FOOD) policyName = "Food";
    else if (workPolicy == WORK_POLICY_INDUSTRY) policyName = "Industry";
    DrawText(TextFormat("Policy: %s%s  [F]=Food [I]=Industry [B]=Balanced",
             policyName, emergencyPolicy ? " (Emergency)" : ""),
             sectionX, econY + 28, font10, (Color){160, 190, 210, 225});
    const char *prio = (targetPriority == 1) ? "Weakest" : (targetPriority == 2) ? "Strongest" : "Nearest";
    DrawText(TextFormat("Combat Cmd: Rally[%s] Defense[%s] Priority[%s]",
             rallyActive ? "ON" : "OFF",
             defenseActive ? "ON" : "OFF",
             prio),
             sectionX + 520, econY + 28, font10, (Color){210, 170, 170, 225});
    DrawText(TextFormat("Territory C:%d F:%d | Prod %+d%% | Guard %+d%%",
             territoryCoreTiles, territoryFrontierTiles,
             (int)(territoryProdBonusPct + (territoryProdBonusPct >= 0.0f ? 0.5f : -0.5f)),
             (int)(territoryDefenseBonusPct + (territoryDefenseBonusPct >= 0.0f ? 0.5f : -0.5f))),
             sectionX + 520, econY + 40, font10, (Color){145, 205, 225, 225});
    
    sectionX += 460;
    
    // === SECTION 2: Combat Status ===
    if (waveCount > 0) {
        DrawText(combatEmergency ? "COMBAT [!!]" : "COMBAT", sectionX, labelY, font10, (Color){255, 100, 100, 255});
        
        // Militia
        DrawCircle(sectionX + 6, valueY + 1, 3, (Color){50, 120, 200, 255});
        DrawText(militiaBuf, sectionX + 16, valueY - 4, font13, (Color){50, 120, 200, 255});
        DrawText("Militia", sectionX + 16, subLabelY, font9, (Color){150, 150, 150, 220});
        
        // Barbarians
        DrawCircle(sectionX + colSpacing + 6, valueY + 1, 3, (Color){200, 80, 80, 255});
        DrawText(barbarianBuf, sectionX + colSpacing + 16, valueY - 4, font13, (Color){200, 80, 80, 255});
        DrawText("Enemy", sectionX + colSpacing + 16, subLabelY, font9, (Color){150, 150, 150, 220});
        
        // Wave
        DrawCircle(sectionX + colSpacing * 2 + 6, valueY + 1, 3, (Color){255, 200, 80, 255});
        DrawText(waveBuf, sectionX + colSpacing * 2 + 16, valueY - 4, font13, (Color){255, 200, 80, 255});
        DrawText("Wave", sectionX + colSpacing * 2 + 16, subLabelY, font9, (Color){150, 150, 150, 220});
        DrawText(TextFormat("Type: %s", waveTypeText != NULL ? waveTypeText : "None"), sectionX + 16, econY, font10, (Color){230, 180, 120, 230});
        DrawText(TextFormat("Roles G:%d S:%d K:%d", guardCount, spearCount, skirmisherCount),
                 sectionX + 16, econY + 14, font10, (Color){170, 210, 228, 225});
    }
    
    sectionX += 240;
    
    // === SECTION 3: Research Status ===
    if (age >= AGE_BRONZE) {
        DrawText("RESEARCH", sectionX, labelY, font10, (Color){150, 200, 150, 255});
        
        int researchX = sectionX;
        int researchSpacing = 76;
        
        // Farming
        Color farmColor = (advancedFarming == 2) ? (Color){100, 200, 100, 255} : (advancedFarming == 1) ? (Color){255, 200, 80, 255} : (Color){120, 120, 120, 200};
        const char *farmStatus = (advancedFarming == 2) ? "✓" : (advancedFarming == 1) ? "↻" : "-";
        DrawCircle(researchX + 4, valueY + 1, 2, farmColor);
        DrawText(farmStatus, researchX + 12, valueY - 4, UIFont(12), farmColor);
        DrawText("Farm", researchX + 16, subLabelY, font9, (Color){150, 150, 150, 220});
        
        // Metal
        Color metalColor = (metalworking == 2) ? (Color){100, 200, 100, 255} : (metalworking == 1) ? (Color){255, 200, 80, 255} : (Color){120, 120, 120, 200};
        const char *metalStatus = (metalworking == 2) ? "✓" : (metalworking == 1) ? "↻" : "-";
        DrawCircle(researchX + researchSpacing + 4, valueY + 1, 2, metalColor);
        DrawText(metalStatus, researchX + researchSpacing + 12, valueY - 4, UIFont(12), metalColor);
        DrawText("Metal", researchX + researchSpacing + 16, subLabelY, font9, (Color){150, 150, 150, 220});
        
        // Defense (Medieval+)
        if (age >= AGE_MEDIEVAL) {
            Color defenseColor = (defense == 2) ? (Color){100, 200, 100, 255} : (defense == 1) ? (Color){255, 200, 80, 255} : (Color){120, 120, 120, 200};
            const char *defenseStatus = (defense == 2) ? "✓" : (defense == 1) ? "↻" : "-";
            DrawCircle(researchX + researchSpacing * 2 + 4, valueY + 1, 2, defenseColor);
            DrawText(defenseStatus, researchX + researchSpacing * 2 + 12, valueY - 4, UIFont(12), defenseColor);
            DrawText("Defense", researchX + researchSpacing * 2 + 16, subLabelY, font9, (Color){150, 150, 150, 220});
        }
    }
    if (counterplayHint != NULL && counterplayHint[0] != '\0') {
        DrawText(counterplayHint, 16, barY - 18, font10, (Color){180, 200, 170, 215});
    }

    if (hasEmergency) {
        int emergencyY = barY - (int)(24 * UiScale());
        int emergencyH = (int)(20 * UiScale());
        int emergencyX = 16;
        int emergencyW = 420;
        DrawRectangle(emergencyX, emergencyY, emergencyW, emergencyH, (Color){60, 24, 24, 225});
        DrawRectangleLines(emergencyX, emergencyY, emergencyW, emergencyH, (Color){230, 120, 110, 230});
        const char *stateText = combatEmergency ? "COMBAT PRESSURE" :
                                (foodCritical ? "NO FOOD" :
                                (stabilityCritical ? "STABILITY CRITICAL" : "LOW FOOD"));
        DrawText(TextFormat("[!!] ALERT: %s", stateText), emergencyX + 10, emergencyY + (int)(4 * UiScale()), UIFont(12), (Color){255, 215, 205, 255});
    }
}

void DrawBalanceScenarioPanel(const char* title, const char* detail, Color statusColor, int passed, int total, int screenWidth, int screenHeight) {
    if (title == NULL || detail == NULL) {
        return;
    }

    int panelW = 430;
    int panelH = 70;
    int panelX = screenWidth - panelW - 18;
    int panelY = 136;

    DrawRectangleRounded((Rectangle){(float)panelX, (float)panelY, (float)panelW, (float)panelH}, 0.08f, 6, (Color){28, 28, 32, 220});
    DrawRectangleRoundedLines((Rectangle){(float)panelX, (float)panelY, (float)panelW, (float)panelH}, 0.08f, 6, (Color){110, 105, 120, 180});
    DrawRectangle(panelX + 10, panelY + 10, 8, panelH - 20, statusColor);

    DrawText(title, panelX + 24, panelY + 10, 15, (Color){240, 240, 240, 255});
    DrawText(TextFormat("Checkpoint score: %d/%d", passed, total), panelX + 24, panelY + 30, 12, (Color){180, 180, 190, 230});
    DrawText(detail, panelX + 24, panelY + 46, 11, (Color){205, 205, 210, 230});
}
