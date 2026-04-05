#ifndef UI_H
#define UI_H

#include "raylib.h"
#include "sim.h"
#include "save.h"

// Menu state enum
typedef enum {
    MENU_NONE = 0,
    MENU_DIFFICULTY = 1,
    MENU_MAIN = 2,
    MENU_BUILD = 3,
    MENU_RESEARCH = 4,
    MENU_SETTINGS = 5,
    MENU_SAVE = 6,
    MENU_START = 7
} MenuState;

typedef enum {
    UI_TEXT_SCALE_DEFAULT = 0,
    UI_TEXT_SCALE_LARGE = 1
} UITextScalePreset;

// UI state structures
typedef struct {
    char text[96];
    float timer;
} StatusMessage;

typedef struct {
    int huts, gatherers, campfires, roads, mines, workshops;
    int workingGatherers, villagerCount, population;
    int specNone, specFarmer, specMiner, specSmith, specGuard;
} SettlementStats;

typedef struct {
    Rectangle hut;
    Rectangle gatherer;
    Rectangle campfire;
    Rectangle road;
    Rectangle mine;
    Rectangle workshop;
} BuildMenuButtons;

// Mouse-centric quick action buttons
typedef struct {
    Rectangle buildMenu;      // Opens build menu
    Rectangle researchMenu;   // Opens research menu
    Rectangle save;           // Save game
    Rectangle load;           // Load game
    Rectangle settings;       // Settings menu
} QuickActionButtons;

// Helper to check if mouse is over rectangle
static inline bool IsMouseOverRect(Rectangle rect, Vector2 mouse) {
    return mouse.x >= rect.x && mouse.x <= rect.x + rect.width &&
           mouse.y >= rect.y && mouse.y <= rect.y + rect.height;
}

// Button initialization and rendering
BuildMenuButtons InitializeBuildMenuButtons(void);
void DrawBuildMenuButtons(BuildMenuButtons buttons, BuildMode currentMode);

// Mouse-centric UI
QuickActionButtons InitializeQuickActionButtons(int screenWidth, int screenHeight);
void DrawQuickActionButtons(QuickActionButtons buttons, Vector2 mouse, int screenWidth, int screenHeight);
BuildMode HandleBuildButtonClicks(BuildMenuButtons buttons, Vector2 mouse, bool mouseClicked, Age age);
BuildMode HandleQuickActionClicks(QuickActionButtons buttons, Vector2 mouse, bool mouseClicked, MenuState *currentMenu, bool *showSettings);

// Main UI panels
void DrawResourcesPanel(int food, int wood, int stone, int metal, int storageCap, float stability, Age age, Season season, int screenWidth);
void DrawResearchPanel(int advancedFarming, float farmingResearch, int metalworking, float metalResearch, int defense, float defenseResearch, Age age, int screenWidth, int screenHeight);
void DrawSettlementStatsPanel(SettlementStats stats, BuildMode mode, int screenWidth, int screenHeight);
Rectangle GetSettlementPanelRect(int screenWidth, int screenHeight);
Rectangle GetSettlementPanelCloseRect(int screenWidth, int screenHeight);
Rectangle GetSettlementPanelReopenRect(int screenWidth, int screenHeight);
Rectangle GetInfoPanelRect(int screenWidth, int screenHeight);
Rectangle GetInfoPanelCloseRect(int screenWidth, int screenHeight);
Rectangle GetInfoPanelReopenRect(int screenWidth, int screenHeight);
void DrawInfoPanel(const char* objectiveTitle, const char* objectiveProgress, bool objectiveComplete,
                   int militiaCount, int barbarianCount, int waveCount, const char *waveTypeText,
                   int guardCount, int spearCount, int skirmisherCount, const char *counterplayHint,
                   int screenWidth, int screenHeight);
void DrawBuildMenuBar(void);

// Tooltip system
void DrawMenuTooltip(const char* title, const char* body);
void DrawTileTooltip(const char* tip, Vector2 mousePos, int screenW, int screenH);

// Status feedback
void DrawStatusMessage(const char* msg);
void DrawOnboardingHint(const char* msg, int screenWidth, int screenHeight);
void DrawStarvationWarning(bool isStarving, bool noFood, int food, int villagerCount, int screenHeight, int screenWidth);
void DrawBalanceScenarioPanel(const char* title, const char* detail, Color statusColor, int passed, int total, int screenWidth, int screenHeight);

// AoE-style HUD bar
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
                       Age age, int screenWidth, int screenHeight);

// Game state screens
void DrawAgeAdvanceButton(Age currentAge, bool canAdvance, int screenW, int screenH);
void DrawAgeUpScreen(bool showScreen, const char* title, const char* subtitle, Rectangle continueBtn, int screenW, int screenH);
void DrawVictoryScreen(bool hasWon, SettlementStats stats, int screenW, int screenH);
void DrawCombatStatusPanel(int militiaCount, int barbarianCount, int waveCount, int screenWidth, int screenHeight);

// Menu system
void DrawDifficultyMenu(int legacyPoints, const char *perkSummary, int screenW, int screenH);
void DrawStartupMenu(int screenW, int screenH);
void DrawMainMenu(int screenW, int screenH);
void DrawBuildMenu(Age currentAge, BuildMode selectedMode, int screenW, int screenH);
void DrawResearchMenu(int advancedFarming, int metalworking, int defense, int logistics, int commandDrills,
                      int smelterUpgradeLevel, int workshopUpgradeLevel, int tavernUpgradeLevel, int barracksUpgradeLevel,
                      Age currentAge, int screenW, int screenH);
void DrawMenuSettings(int screenW, int screenH);
bool HandleMenuSettingsClick(Vector2 mouse, int screenW, int screenH);
void DrawSaveLoadMenu(int screenW, int screenH, const SaveSlotMetadata slotMeta[MAX_SAVE_SLOTS], int hoveredSlot, bool hoverIsSave, const char *actionHint);
MenuState HandleMenuInput(MenuState currentMenu);
Rectangle GetMenuPanelRect(MenuState menu, int screenW, int screenH);
Rectangle GetMenuCloseRect(MenuState menu, int screenW, int screenH);

// Initialize UI system
void InitializeUI(void);
void SetUITextScalePreset(UITextScalePreset preset);
UITextScalePreset GetUITextScalePreset(void);
float GetUITextScale(void);

#endif // UI_H
