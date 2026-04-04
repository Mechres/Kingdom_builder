#ifndef UI_H
#define UI_H

#include "raylib.h"
#include "sim.h"

// Menu state enum
typedef enum {
    MENU_NONE = 0,
    MENU_DIFFICULTY = 1,
    MENU_MAIN = 2,
    MENU_BUILD = 3,
    MENU_RESEARCH = 4,
    MENU_SETTINGS = 5,
    MENU_SAVE = 6
} MenuState;

// UI state structures
typedef struct {
    char text[96];
    float timer;
} StatusMessage;

typedef struct {
    int huts, gatherers, campfires, roads, mines, workshops;
    int workingGatherers, villagerCount, population;
} SettlementStats;

typedef struct {
    Rectangle hut;
    Rectangle gatherer;
    Rectangle campfire;
    Rectangle road;
    Rectangle mine;
    Rectangle workshop;
} BuildMenuButtons;

// Button initialization and rendering
BuildMenuButtons InitializeBuildMenuButtons(void);
void DrawBuildMenuButtons(BuildMenuButtons buttons, BuildMode currentMode);

// Main UI panels
void DrawResourcesPanel(int food, int wood, int stone, int metal, int storageCap, float stability, Age age, Season season, int screenWidth);
void DrawResearchPanel(int advancedFarming, float farmingResearch, int metalworking, float metalResearch, int defense, float defenseResearch, Age age, int screenWidth, int screenHeight);
void DrawSettlementStatsPanel(SettlementStats stats, BuildMode mode, int screenWidth, int screenHeight);
void DrawBuildMenuBar(void);

// Tooltip system
void DrawMenuTooltip(const char* title, const char* body);
void DrawTileTooltip(const char* tip, Vector2 mousePos, int screenW, int screenH);

// Status feedback
void DrawStatusMessage(const char* msg);
void DrawStarvationWarning(bool isStarving, bool noFood, int food, int villagerCount, int screenHeight, int screenWidth);

// Game state screens
void DrawAgeAdvanceButton(Age currentAge, bool canAdvance, int screenW, int screenH);
void DrawAgeUpScreen(bool showScreen, const char* title, const char* subtitle, Rectangle continueBtn, int screenW, int screenH);
void DrawVictoryScreen(bool hasWon, SettlementStats stats, int screenW, int screenH);
void DrawCombatStatusPanel(int militiaCount, int barbarianCount, int waveCount, int screenWidth, int screenHeight);

// Menu system
void DrawDifficultyMenu(int screenW, int screenH);
void DrawMainMenu(int screenW, int screenH);
void DrawBuildMenu(Age currentAge, int screenW, int screenH);
void DrawResearchMenu(int advancedFarming, int metalworking, int defense, Age currentAge, int screenW, int screenH);
void DrawMenuSettings(int screenW, int screenH);
void DrawSaveLoadMenu(int screenW, int screenH);
MenuState HandleMenuInput(MenuState currentMenu);

// Initialize UI system
void InitializeUI(void);

#endif // UI_H
