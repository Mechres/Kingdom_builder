#include "raylib.h"
#include "sim.h"
#include "render.h"
#include "ui.h"
#include "audio.h"
#include "save.h"
#include "combat.h"
#include "meta.h"
#include "sprites.h"
#include "config.h"
#include "balance.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#define SCREEN_WIDTH 1280
#define SCREEN_HEIGHT 720

typedef enum {
    OBJECTIVE_METRIC_GOODS = 0,
    OBJECTIVE_METRIC_STABILITY = 1,
    OBJECTIVE_METRIC_MILITIA = 2,
    OBJECTIVE_METRIC_METAL = 3
} ObjectiveMetric;

typedef struct {
    const char *title;
    ObjectiveMetric metric;
    int target;
    int rewardGoods;
    int rewardMetal;
    float rewardStability;
} ObjectiveChainStep;

typedef struct {
    const char *name;
    ObjectiveChainStep steps[3];
    int stepCount;
} ObjectiveChainDefinition;

typedef struct {
    const char *name;
    int checkpointSec;
    int minVillagers;
    int minFood;
    int minGatherers;
    float minStability;
    Age expectedAge;
} BalanceScenarioDef;

typedef struct {
    bool evaluated;
    bool passed;
    int passedMetrics;
    int totalMetrics;
} BalanceScenarioResult;

#define OBJECTIVE_CHAIN_COUNT 3

static const ObjectiveChainDefinition kObjectiveChains[OBJECTIVE_CHAIN_COUNT] = {
    {
        .name = "Trade League",
        .steps = {
            {.title = "Stock Goods", .metric = OBJECTIVE_METRIC_GOODS, .target = 30, .rewardGoods = 6, .rewardMetal = 0, .rewardStability = 0.0f},
            {.title = "Smelt Metal", .metric = OBJECTIVE_METRIC_METAL, .target = 35, .rewardGoods = 4, .rewardMetal = 0, .rewardStability = 4.0f},
            {.title = "Civic Confidence", .metric = OBJECTIVE_METRIC_STABILITY, .target = 78, .rewardGoods = 12, .rewardMetal = 0, .rewardStability = 0.0f}
        },
        .stepCount = 3
    },
    {
        .name = "Iron Vanguard",
        .steps = {
            {.title = "Raise Militia", .metric = OBJECTIVE_METRIC_MILITIA, .target = 10, .rewardGoods = 0, .rewardMetal = 8, .rewardStability = 0.0f},
            {.title = "Armory Stockpile", .metric = OBJECTIVE_METRIC_METAL, .target = 55, .rewardGoods = 2, .rewardMetal = 6, .rewardStability = 0.0f},
            {.title = "War Readiness", .metric = OBJECTIVE_METRIC_STABILITY, .target = 72, .rewardGoods = 8, .rewardMetal = 4, .rewardStability = 6.0f}
        },
        .stepCount = 3
    },
    {
        .name = "Frontier Accord",
        .steps = {
            {.title = "Secure Supply Lines", .metric = OBJECTIVE_METRIC_GOODS, .target = 28, .rewardGoods = 3, .rewardMetal = 6, .rewardStability = 0.0f},
            {.title = "Raise Border Watch", .metric = OBJECTIVE_METRIC_MILITIA, .target = 14, .rewardGoods = 0, .rewardMetal = 8, .rewardStability = 3.0f},
            {.title = "Hold the Frontier", .metric = OBJECTIVE_METRIC_STABILITY, .target = 82, .rewardGoods = 12, .rewardMetal = 10, .rewardStability = 5.0f}
        },
        .stepCount = 3
    }
};

static int GetObjectiveMetricValue(ObjectiveMetric metric, int goods, float stability, int metal, const CombatSystem *combat) {
    switch (metric) {
        case OBJECTIVE_METRIC_GOODS:
            return goods;
        case OBJECTIVE_METRIC_STABILITY:
            return stability >= 0.0f ? (int)stability : 0;
        case OBJECTIVE_METRIC_MILITIA:
            return combat->militia_count;
        case OBJECTIVE_METRIC_METAL:
            return metal;
        default:
            return 0;
    }
}

static void StartRunWithMeta(MetaProgressData *meta, int *food, int *wood, int *stone, int *metal, bool campfires[MAP_W][MAP_H], bool forceCampfire, char *statusMessage, size_t statusSize) {
    meta->runsStarted++;
    bool metaCampfire = false;
    ApplyMetaStarterPerks(meta, food, wood, stone, metal, &metaCampfire);
    if (metaCampfire || forceCampfire) {
        campfires[EASY_MODE_START_CAMPFIRE_X][EASY_MODE_START_CAMPFIRE_Y] = true;
    }
    SaveMetaProgress(meta);
    snprintf(statusMessage, statusSize, "Run started | Legacy %d LP | Starter perks active", meta->legacyPoints);
}

static void EmitTileFeedback(FloatingTextSystem *floatingTexts, ParticleSystem *particles, int gx, int gy, const char *text, Color textColor, Color particleColor, int particleCount, float particleSpeed) {
    EmitFloatingText(floatingTexts, (float)gx, (float)gy, text, textColor);
    float worldX = (gx - gy) * (TILE_W * 0.5f);
    float worldY = (gx + gy) * (TILE_H * 0.5f);
    EmitParticles(particles, worldX, worldY, particleCount, particleColor, particleSpeed);
}

static void EmitCenterFeedback(FloatingTextSystem *floatingTexts, ParticleSystem *particles, const char *text, Color textColor, Color particleColor) {
    const int fx = MAP_W / 2;
    const int fy = MAP_H / 2;
    EmitTileFeedback(floatingTexts, particles, fx, fy, text, textColor, particleColor, 8, 1.0f);
}

static int ComputeSafeLoss(int stock, int minLoss, int maxLoss, float maxPct) {
    if (stock <= 0) {
        return 0;
    }
    int loss = GetRandomValue(minLoss, maxLoss);
    int cap = (int)(stock * maxPct);
    if (cap < 1) {
        cap = 1;
    }
    if (loss > cap) {
        loss = cap;
    }
    if (loss > stock) {
        loss = stock;
    }
    return loss;
}

static const BalanceScenarioDef kBalanceScenarios[BALANCE_SCENARIO_COUNT] = {
    {"Early Settlement", BALANCE_EARLY_CHECK_SEC, BALANCE_EARLY_MIN_VILLAGERS, BALANCE_EARLY_MIN_FOOD, BALANCE_EARLY_MIN_GATHERERS, BALANCE_EARLY_MIN_STABILITY, (Age)BALANCE_EARLY_EXPECTED_AGE},
    {"Mid Expansion", BALANCE_MID_CHECK_SEC, BALANCE_MID_MIN_VILLAGERS, BALANCE_MID_MIN_FOOD, BALANCE_MID_MIN_GATHERERS, BALANCE_MID_MIN_STABILITY, (Age)BALANCE_MID_EXPECTED_AGE},
    {"Late Pressure", BALANCE_LATE_CHECK_SEC, BALANCE_LATE_MIN_VILLAGERS, BALANCE_LATE_MIN_FOOD, BALANCE_LATE_MIN_GATHERERS, BALANCE_LATE_MIN_STABILITY, (Age)BALANCE_LATE_EXPECTED_AGE}
};

static const char* GetAgeName(Age age) {
    switch (age) {
        case AGE_STONE: return "Stone";
        case AGE_BRONZE: return "Bronze";
        case AGE_IRON: return "Iron";
        case AGE_MEDIEVAL: return "Medieval";
        default: return "Unknown";
    }
}

static int CountScenarioMetricsMet(const BalanceScenarioDef *scenario, int villagerCount, int food, int gathererCount, float stability, Age age) {
    int passed = 0;
    if (villagerCount >= scenario->minVillagers) passed++;
    if (food >= scenario->minFood) passed++;
    if (gathererCount >= scenario->minGatherers) passed++;
    if (stability >= scenario->minStability) passed++;
    if (age >= scenario->expectedAge) passed++;
    return passed;
}

static float GetAgeFoodConsumptionMultiplier(Age age) {
    switch (age) {
        case AGE_STONE: return AGE_FOOD_CONSUMPTION_STONE;
        case AGE_BRONZE: return AGE_FOOD_CONSUMPTION_BRONZE;
        case AGE_IRON: return AGE_FOOD_CONSUMPTION_IRON;
        case AGE_MEDIEVAL: return AGE_FOOD_CONSUMPTION_MEDIEVAL;
        default: return AGE_FOOD_CONSUMPTION_BRONZE;
    }
}

static float GetAgeBuildingUpkeepMultiplier(Age age) {
    switch (age) {
        case AGE_STONE: return AGE_BUILDING_UPKEEP_STONE;
        case AGE_BRONZE: return AGE_BUILDING_UPKEEP_BRONZE;
        case AGE_IRON: return AGE_BUILDING_UPKEEP_IRON;
        case AGE_MEDIEVAL: return AGE_BUILDING_UPKEEP_MEDIEVAL;
        default: return AGE_BUILDING_UPKEEP_BRONZE;
    }
}

static const Color TILE_BASE = {208, 192, 164, 255};
static const Color TILE_BORDER = {144, 122, 94, 255};
static const Color TILE_HOVER = {228, 210, 176, 255};
static const Color TILE_FOREST = {128, 154, 106, 255};
static const Color TILE_FERTILE = {158, 182, 122, 255};
static const Color TILE_ORE = {132, 134, 152, 255};
static const Color TILE_BUILD_GATHERER = {180, 204, 148, 255};
static const Color TILE_BUILD_CAMPFIRE = {214, 168, 116, 255};
static const Color TILE_BUILD_MINE = {168, 170, 182, 255};
static const Color TILE_BUILD_WORKSHOP = {210, 186, 124, 255};
static const Color TILE_BUILD_SMELTER = {176, 136, 98, 255};
static const Color TILE_BUILD_TAVERN = {180, 118, 94, 255};
static const Color TILE_BUILD_BARRACKS = {158, 98, 96, 255};
static const Color TILE_BUILD_MONUMENT = {224, 196, 142, 255};
static const Color TILE_ROAD = {194, 176, 152, 255};
static const Color PREVIEW_VALID_FILL = {114, 168, 110, 96};
static const Color PREVIEW_VALID_BORDER = {74, 122, 74, 208};
static const Color PREVIEW_WARNING_FILL = {202, 152, 86, 98};
static const Color PREVIEW_WARNING_BORDER = {146, 96, 42, 212};
static const Color PREVIEW_INVALID_FILL = {184, 86, 84, 100};
static const Color PREVIEW_INVALID_BORDER = {130, 54, 52, 214};
static const Color TERRITORY_CORE_OVERLAY = {84, 198, 134, 72};
static const Color TERRITORY_FRONTIER_OVERLAY = {214, 182, 102, 56};

int main(void) {
    SetConfigFlags(FLAG_VSYNC_HINT);  // Enable vsync
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Kingdom Builder - raylib starter");
    SetTargetFPS(60);

    // Initialize audio system
    InitializeAudioSystem();
    InitializeAudioCache(&gAudioCache);
    
    // Initialize save system
    InitializeSaveSystem();
    
    // Initialize combat system
    CombatSystem combat = {0};
    InitializeCombatSystem(&combat);
    MetaProgressData metaProgress = {0};
    LoadMetaProgress(&metaProgress);

    bool huts[MAP_W][MAP_H] = {0};
    bool gatherers[MAP_W][MAP_H] = {0};
    bool campfires[MAP_W][MAP_H] = {0};
    bool roads[MAP_W][MAP_H] = {0};
    bool mines[MAP_W][MAP_H] = {0};
    bool workshops[MAP_W][MAP_H] = {0};
    bool smelters[MAP_W][MAP_H] = {0};
    bool taverns[MAP_W][MAP_H] = {0};
    bool barracks[MAP_W][MAP_H] = {0};
    bool monuments[MAP_W][MAP_H] = {0};
    bool forests[MAP_W][MAP_H] = {0};  // Forest tiles boost food production
    bool orePatches[MAP_W][MAP_H] = {0};
    bool fertileLands[MAP_W][MAP_H] = {0};
    TerritoryZone territoryZones[MAP_W][MAP_H] = {0};
    
    // Initialize forests procedurally using balance constants
    srand(12345);  // Deterministic forests for consistency
    for (int cluster = 0; cluster < FOREST_CLUSTER_COUNT; cluster++) {
        int centerX = 5 + (rand() % 20);
        int centerY = 5 + (rand() % 20);
        for (int fy = centerY - 2; fy <= centerY + 2; fy++) {
            for (int fx = centerX - 2; fx <= centerX + 2; fx++) {
                if (fx >= 0 && fx < MAP_W && fy >= 0 && fy < MAP_H) {
                    if ((rand() % 100) < FOREST_DENSITY) {  // Use balance.h constant for density
                        forests[fx][fy] = true;
                    }
                }
            }
        }
    }
    for (int cluster = 0; cluster < 3; cluster++) {
        int centerX = 4 + (rand() % 22);
        int centerY = 4 + (rand() % 22);
        for (int fy = centerY - 2; fy <= centerY + 2; fy++) {
            for (int fx = centerX - 2; fx <= centerX + 2; fx++) {
                if (fx >= 0 && fx < MAP_W && fy >= 0 && fy < MAP_H) {
                    if ((rand() % 100) < 28) {
                        fertileLands[fx][fy] = true;
                    }
                }
            }
        }
    }
    for (int cluster = 0; cluster < 3; cluster++) {
        int centerX = 4 + (rand() % 22);
        int centerY = 4 + (rand() % 22);
        for (int fy = centerY - 2; fy <= centerY + 2; fy++) {
            for (int fx = centerX - 2; fx <= centerX + 2; fx++) {
                if (fx >= 0 && fx < MAP_W && fy >= 0 && fy < MAP_H) {
                    if ((rand() % 100) < 30) {
                        orePatches[fx][fy] = true;
                    }
                }
            }
        }
    }

    Vec2 camOffset = {
        .x = SCREEN_WIDTH * 0.5f,
        .y = 120.0f
    };
    float zoom = 1.0f;

    int food = 20;
    int wood = 18;
    int stone = 10;
    int metal = 0;
    int ore = 0;
    int goods = 0;
    int smelterOutput = 0;
    int workshopOutput = 0;
    bool smelterBlocked = false;
    bool workshopBlocked = false;
    int territoryCoreBuildings = 0;
    int territoryFrontierBuildings = 0;
    int territoryOutsideBuildings = 0;
    int territoryCoreTiles = 0;
    int territoryFrontierTiles = 0;
    float territoryProductionBonusPct = 0.0f;
    float territoryDefenseBonusPct = 0.0f;
    int logisticsConnected = 0;
    int logisticsStrained = 0;
    int logisticsIsolated = 0;
    int logisticsDroppedFood = 0;
    int logisticsDroppedOre = 0;
    int logisticsDroppedGoods = 0;
    int tavernOutput = 0;
    int barracksOutput = 0;
    int monumentProgress = 0;
    bool hasCoronation = false;
    int objectiveChainIndex = 0;
    int objectiveStepIndex = 0;
    bool objectiveStepComplete = false;
    bool objectiveChainFinished = false;
    bool frontierDoctrineUnlocked = false;
    bool rewardedBronzeAge = false;
    bool rewardedIronAge = false;
    bool rewardedMedievalAge = false;
    bool rewardedVictory = false;
    float eventFoodMult = 1.0f;
    float eventOreMult = 1.0f;
    float eventStabilityDelta = 0.0f;
    float eventEffectTimer = 0.0f;
    int eventObjectivePulse = 0;
    int elapsedSeconds = 0;
    bool showBalanceDebug = false;
    int activeScenarioIndex = 0;
    BalanceScenarioResult scenarioResults[BALANCE_SCENARIO_COUNT] = {0};
    int tickCount = 0;
    float tickAccumulator = 0.0f;
    float seasonTimer = 0.0f;
    Season currentSeason = SEASON_SPRING;
    float eventTimer = 0.0f;
    const float EVENT_CHECK_INTERVAL = 20.0f;  // Check for events every 20 seconds
    
    // Technology research tracking
    int advancedFarming = 0;        // 0=locked, 1=researching, 2=complete
    int metalworking = 0;
    int defense = 0;
    int logistics = 0;
    int commandDrills = 0;
    int smelterUpgradeLevel = 1;
    int workshopUpgradeLevel = 1;
    int tavernUpgradeLevel = 1;
    int barracksUpgradeLevel = 1;
    float farmingResearch = 0.0f;    // Progress 0-100
    float metalResearch = 0.0f;
    float defenseResearch = 0.0f;
    float logisticsResearch = 0.0f;
    float commandResearch = 0.0f;
    bool farmingMidNotified = false;
    bool metalMidNotified = false;
    bool defenseMidNotified = false;
    bool logisticsMidNotified = false;
    bool commandMidNotified = false;
    const float RESEARCH_COST = 500.0f;  // Metal cost for research per 10 seconds
    
    char statusMessage[196] = "Press ESC to open menu system. (Ctrl+Q to quit)";
    float statusTimer = 5.0f;
    bool isStarving = false;
    float stability = 50.0f;
    bool canAdvance = false;
    bool showAgeUpScreen = false;
    bool hasWon = false;
    bool shouldQuit = false;  // Custom quit flag instead of relying on WindowShouldClose() for ESC
    bool showSettlementPanel = true;
    bool showInfoPanel = true;
    
    // Menu system
    MenuState currentMenu = MENU_START;  // Start with startup menu
    bool inGameStarted = false;
    SaveSlotMetadata saveSlotMeta[MAX_SAVE_SLOTS] = {0};
    int saveMenuHoveredSlot = -1;
    bool saveMenuHoverIsSave = true;
    char saveMenuActionHint[180] = "";
    GameDifficulty gameDifficulty = DIFFICULTY_NORMAL;
    float difficultyModifier = DIFFICULTY_NORMAL_MODIFIER;
    Age currentAge = AGE_STONE;
    char ageUpTitle[64] = "Age Up Complete";
    char ageUpSubtitle[96] = "Welcome to the Bronze Age";
    Villager villagers[MAX_VILLAGERS] = {0};
    BuildMode buildMode = BUILD_HUT;
    VillagerWorkPolicy workPolicy = WORK_POLICY_BALANCED;
    bool emergencyFoodPolicy = false;
    int onboardingStep = 0;
    int guidedOnboardingStep = 0;
    bool guidedOnboardingActive = true;
    bool onboardingSuppressed = false;
    DragPlacementState dragState = {0};
    InitializeDragPlacement(&dragState);
    GameSettings settings = {0};
    InitializeGameSettings(&settings);
    FloatingTextSystem floatingTexts = {0};
    InitializeFloatingTexts(&floatingTexts);
    PlacementAnimSystem placementAnims = {0};
    InitializePlacementAnims(&placementAnims);
    TextureCache textures = {0};
    InitializeTextureCache(&textures);
    HarvestableResource resources[MAX_HARVESTABLE] = {0};
    InitializeResources(resources);
    Decoration decorations[MAX_DECORATIONS] = {0};
    InitializeDecorations(decorations);
    ParticleSystem particles = {0};
    InitializeParticles(&particles);

    while (!shouldQuit) {
        float dt = GetFrameTime();

        // Update music stream
        if (IsAudioDeviceReady() && IsMusicStreamPlaying(gAudioCache.backgroundMusic)) {
            UpdateMusicStream(gAudioCache.backgroundMusic);
        }
        if (IsAudioDeviceReady() && IsMusicStreamPlaying(gAudioCache.battleMusic)) {
            UpdateMusicStream(gAudioCache.battleMusic);
        }

        // Handle startup menu
        if (currentMenu == MENU_START && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 menuMouse = GetMousePosition();
            Rectangle panelRect = GetMenuPanelRect(MENU_MAIN, SCREEN_WIDTH, SCREEN_HEIGHT);
            int panelX = (int)panelRect.x;
            int panelY = (int)panelRect.y;
            int panelW = (int)panelRect.width;
            int optionY = panelY + 64;
            int optionSpacing = 50;
            Rectangle playRect = {(float)(panelX + 22), (float)(optionY - 8), (float)(panelW - 44), 38.0f};
            Rectangle continueRect = {(float)(panelX + 22), (float)(optionY + optionSpacing - 8), (float)(panelW - 44), 38.0f};
            Rectangle loadRect = {(float)(panelX + 22), (float)(optionY + optionSpacing * 2 - 8), (float)(panelW - 44), 38.0f};
            Rectangle settingsRect = {(float)(panelX + 22), (float)(optionY + optionSpacing * 3 - 8), (float)(panelW - 44), 38.0f};
            Rectangle exitRect = {(float)(panelX + 22), (float)(optionY + optionSpacing * 4 - 8), (float)(panelW - 44), 38.0f};
            if (CheckCollisionPointRec(menuMouse, playRect)) {
                currentMenu = MENU_DIFFICULTY;
            } else if (CheckCollisionPointRec(menuMouse, continueRect)) {
                bool loaded = LoadGameFromSlot(0, &currentAge, &food, &wood, &stone, &metal, &stability,
                                               huts, gatherers, campfires, roads, mines, workshops, villagers);
                if (loaded) {
                    inGameStarted = true;
                    currentMenu = MENU_NONE;
                    snprintf(statusMessage, sizeof(statusMessage), "Continued from slot 1.");
                } else {
                    snprintf(statusMessage, sizeof(statusMessage), "Continue failed: %s | %s", GetLastSlotError(), GetLastSlotRecoveryHint());
                }
                statusTimer = 2.0f;
            } else if (CheckCollisionPointRec(menuMouse, loadRect)) {
                currentMenu = MENU_SAVE;
            } else if (CheckCollisionPointRec(menuMouse, settingsRect)) {
                currentMenu = MENU_SETTINGS;
            } else if (CheckCollisionPointRec(menuMouse, exitRect)) {
                shouldQuit = true;
            }
        }

        // Handle difficulty selection menu
        else if (currentMenu == MENU_DIFFICULTY) {
            if (IsKeyPressed(KEY_ONE)) {
                gameDifficulty = DIFFICULTY_EASY;
                difficultyModifier = DIFFICULTY_EASY_MODIFIER;
                inGameStarted = true;
                currentMenu = MENU_NONE;
                StartRunWithMeta(&metaProgress, &food, &wood, &stone, &metal, campfires, true, statusMessage, sizeof(statusMessage));
                statusTimer = 3.0f;
                rewardedBronzeAge = false;
                rewardedIronAge = false;
                rewardedMedievalAge = false;
                rewardedVictory = false;
            } else if (IsKeyPressed(KEY_TWO)) {
                gameDifficulty = DIFFICULTY_NORMAL;
                difficultyModifier = DIFFICULTY_NORMAL_MODIFIER;
                inGameStarted = true;
                currentMenu = MENU_NONE;
                StartRunWithMeta(&metaProgress, &food, &wood, &stone, &metal, campfires, false, statusMessage, sizeof(statusMessage));
                statusTimer = 3.0f;
                rewardedBronzeAge = false;
                rewardedIronAge = false;
                rewardedMedievalAge = false;
                rewardedVictory = false;
            } else if (IsKeyPressed(KEY_THREE)) {
                gameDifficulty = DIFFICULTY_HARD;
                difficultyModifier = DIFFICULTY_HARD_MODIFIER;
                inGameStarted = true;
                currentMenu = MENU_NONE;
                StartRunWithMeta(&metaProgress, &food, &wood, &stone, &metal, campfires, false, statusMessage, sizeof(statusMessage));
                statusTimer = 3.0f;
                rewardedBronzeAge = false;
                rewardedIronAge = false;
                rewardedMedievalAge = false;
                rewardedVictory = false;
            } else if (IsKeyPressed(KEY_ZERO)) {
                // DEV MODE - TODO: REMOVE BEFORE RELEASE
                gameDifficulty = DIFFICULTY_NORMAL;
                difficultyModifier = DIFFICULTY_NORMAL_MODIFIER;
                inGameStarted = true;
                currentMenu = MENU_NONE;
                currentAge = AGE_MEDIEVAL;  // Skip to Medieval Age for testing
                // Give some starting resources for testing
                food = 100;
                wood = 80;
                stone = 60;
                metal = 30;
                // Add a barracks for testing combat
                barracks[15][15] = true;
                snprintf(statusMessage, sizeof(statusMessage), "DEV MODE: Medieval Age unlocked. Barracks added for testing!");
                statusTimer = 3.0f;
            }
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                Vector2 menuMouse = GetMousePosition();
                int panelW = 420;
                int panelH = 360;
                int panelX = (SCREEN_WIDTH - panelW) / 2;
                int panelY = (SCREEN_HEIGHT - panelH) / 2;
                int optionY = panelY + 80;
                int optionSpacing = 70;
                Rectangle easyRect = {(float)(panelX + 20), (float)(optionY - 8), (float)(panelW - 40), 46.0f};
                Rectangle normalRect = {(float)(panelX + 20), (float)(optionY + optionSpacing - 8), (float)(panelW - 40), 46.0f};
                Rectangle hardRect = {(float)(panelX + 20), (float)(optionY + optionSpacing * 2 - 8), (float)(panelW - 40), 46.0f};
                Rectangle devRect = {(float)(panelX + 20), (float)(optionY + optionSpacing * 3 - 8), (float)(panelW - 40), 46.0f};
                if (CheckCollisionPointRec(menuMouse, easyRect)) {
                    gameDifficulty = DIFFICULTY_EASY;
                    difficultyModifier = DIFFICULTY_EASY_MODIFIER;
                    inGameStarted = true;
                    currentMenu = MENU_NONE;
                    StartRunWithMeta(&metaProgress, &food, &wood, &stone, &metal, campfires, true, statusMessage, sizeof(statusMessage));
                    statusTimer = 3.0f;
                    rewardedBronzeAge = false;
                    rewardedIronAge = false;
                    rewardedMedievalAge = false;
                    rewardedVictory = false;
                } else if (CheckCollisionPointRec(menuMouse, normalRect)) {
                    gameDifficulty = DIFFICULTY_NORMAL;
                    difficultyModifier = DIFFICULTY_NORMAL_MODIFIER;
                    inGameStarted = true;
                    currentMenu = MENU_NONE;
                    StartRunWithMeta(&metaProgress, &food, &wood, &stone, &metal, campfires, false, statusMessage, sizeof(statusMessage));
                    statusTimer = 3.0f;
                    rewardedBronzeAge = false;
                    rewardedIronAge = false;
                    rewardedMedievalAge = false;
                    rewardedVictory = false;
                } else if (CheckCollisionPointRec(menuMouse, hardRect)) {
                    gameDifficulty = DIFFICULTY_HARD;
                    difficultyModifier = DIFFICULTY_HARD_MODIFIER;
                    inGameStarted = true;
                    currentMenu = MENU_NONE;
                    StartRunWithMeta(&metaProgress, &food, &wood, &stone, &metal, campfires, false, statusMessage, sizeof(statusMessage));
                    statusTimer = 3.0f;
                    rewardedBronzeAge = false;
                    rewardedIronAge = false;
                    rewardedMedievalAge = false;
                    rewardedVictory = false;
                } else if (CheckCollisionPointRec(menuMouse, devRect)) {
                    gameDifficulty = DIFFICULTY_NORMAL;
                    difficultyModifier = DIFFICULTY_NORMAL_MODIFIER;
                    inGameStarted = true;
                    currentMenu = MENU_NONE;
                    currentAge = AGE_MEDIEVAL;
                    food = 100;
                    wood = 80;
                    stone = 60;
                    metal = 30;
                    barracks[15][15] = true;
                    snprintf(statusMessage, sizeof(statusMessage), "DEV MODE: Medieval Age unlocked. Barracks added for testing!");
                    statusTimer = 3.0f;
                }
            }
        }

        float panSpeed = 500.0f * dt / zoom;
        // WASD and arrow keys for panning only
        if (!showAgeUpScreen && (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))) camOffset.x += panSpeed;
        if (!showAgeUpScreen && (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT))) camOffset.x -= panSpeed;
        if (!showAgeUpScreen && (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))) camOffset.y += panSpeed;
        if (!showAgeUpScreen && (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))) camOffset.y -= panSpeed;

        // Q/E for zoom only
        if (!showAgeUpScreen && IsKeyDown(KEY_E)) zoom += 1.2f * dt;
        if (!showAgeUpScreen && IsKeyDown(KEY_Q)) zoom -= 1.2f * dt;
        if (zoom < 0.35f) zoom = 0.35f;
        if (zoom > 2.5f) zoom = 2.5f;
        
        // Settings menu toggle (mouse click based, no key)
        // Removed - will be button-based instead

        // Quick build shortcuts removed - all building via mouse clicks now

        if (statusTimer > 0.0f) {
            statusTimer -= dt;
            if (statusTimer <= 0.0f) {
                statusMessage[0] = '\0';
            }
        }
        
        // Update floating text effects
        UpdateFloatingTexts(&floatingTexts, dt);
        
        // Update placement animations
        UpdatePlacementAnims(&placementAnims, dt);
         
        BuildTerritoryMap(campfires, territoryZones);
        territoryCoreTiles = 0;
        territoryFrontierTiles = 0;
        for (int ty = 0; ty < MAP_H; ty++) {
            for (int tx = 0; tx < MAP_W; tx++) {
                if (territoryZones[tx][ty] == TERRITORY_ZONE_CORE) {
                    territoryCoreTiles++;
                } else if (territoryZones[tx][ty] == TERRITORY_ZONE_FRONTIER) {
                    territoryFrontierTiles++;
                }
            }
        }
        Vector2 mouse = GetMousePosition();
        Vector2 hovered = ScreenToGrid(mouse.x, mouse.y, zoom, camOffset);
        QuickActionButtons quickButtons = InitializeQuickActionButtons(SCREEN_WIDTH, SCREEN_HEIGHT);
        
        // Use anchored positioning for responsive layout
        AnchorRect ageContinueAnchor = GetAnchoredRect(ANCHOR_CENTER, 0, 66.0f, 180.0f, 40.0f, SCREEN_WIDTH, SCREEN_HEIGHT);
        Rectangle ageContinueButton = {ageContinueAnchor.x, ageContinueAnchor.y, ageContinueAnchor.width, ageContinueAnchor.height};
        
        const char *menuTipTitle = NULL;
        const char *menuTipBody = NULL;
        bool quickActionClicked = false;
        bool commandClickConsumed = false;
        bool inBounds = hovered.x >= 0 && hovered.y >= 0 && hovered.x < MAP_W && hovered.y < MAP_H;
        bool hoverAffordable = false;
        bool hoverValid = false;
        int hoverGx = (int)hovered.x;
        int hoverGy = (int)hovered.y;
        PlaceRuleResult hoverRule = PLACE_OK;
        bool showTileTip = false;
        char tileTip[128] = "";
        
        // Handle quick action clicks early so UI clicks never pass through to map placement.
        if (inGameStarted && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && currentMenu == MENU_NONE) {
            int result = HandleQuickActionClicks(quickButtons, mouse, true, &currentMenu, &settings.showSettingsMenu);
            if (result == 1) {
                quickActionClicked = true;
            }
        }
        if (inGameStarted && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && currentMenu == MENU_NONE) {
            Rectangle settlementPanelRect = GetSettlementPanelRect(SCREEN_WIDTH, SCREEN_HEIGHT);
            Rectangle settlementCloseRect = GetSettlementPanelCloseRect(SCREEN_WIDTH, SCREEN_HEIGHT);
            Rectangle settlementReopenRect = GetSettlementPanelReopenRect(SCREEN_WIDTH, SCREEN_HEIGHT);
            Rectangle infoPanelRect = GetInfoPanelRect(SCREEN_WIDTH, SCREEN_HEIGHT);
            Rectangle infoCloseRect = GetInfoPanelCloseRect(SCREEN_WIDTH, SCREEN_HEIGHT);
            Rectangle infoReopenRect = GetInfoPanelReopenRect(SCREEN_WIDTH, SCREEN_HEIGHT);

            if (showSettlementPanel) {
                if (CheckCollisionPointRec(mouse, settlementCloseRect)) {
                    showSettlementPanel = false;
                    quickActionClicked = true;
                } else if (CheckCollisionPointRec(mouse, settlementPanelRect)) {
                    quickActionClicked = true;
                }
            } else if (CheckCollisionPointRec(mouse, settlementReopenRect)) {
                showSettlementPanel = true;
                quickActionClicked = true;
            }

            if (showInfoPanel) {
                if (CheckCollisionPointRec(mouse, infoCloseRect)) {
                    showInfoPanel = false;
                    quickActionClicked = true;
                } else if (CheckCollisionPointRec(mouse, infoPanelRect)) {
                    quickActionClicked = true;
                }
            } else if (CheckCollisionPointRec(mouse, infoReopenRect)) {
                showInfoPanel = true;
                quickActionClicked = true;
            }
        }
        
        // Update drag state for multi-tile placement preview
        bool isMouseDown = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
        UpdateDragPlacement(&dragState, (int)hovered.x, (int)hovered.y, isMouseDown);

        if (inBounds) {
            hoverRule = ValidatePlacement(buildMode, hoverGx, hoverGy, huts, gatherers, campfires, roads, mines, workshops, smelters, taverns, barracks, monuments, villagers);
            if (buildMode == BUILD_HUT) {
                hoverAffordable = wood >= HUT_WOOD_COST && stone >= HUT_STONE_COST;
            } else if (buildMode == BUILD_GATHERER) {
                hoverAffordable = wood >= GATHERER_WOOD_COST && stone >= GATHERER_STONE_COST;
            } else if (buildMode == BUILD_CAMPFIRE) {
                hoverAffordable = wood >= CAMPFIRE_WOOD_COST && stone >= CAMPFIRE_STONE_COST;
            } else if (buildMode == BUILD_ROAD) {
                hoverAffordable = wood >= ROAD_WOOD_COST;
            } else if (buildMode == BUILD_MINE) {
                hoverAffordable = (currentAge >= AGE_BRONZE && wood >= MINE_WOOD_COST && stone >= MINE_STONE_COST);
            } else if (buildMode == BUILD_TAVERN) {
                hoverAffordable = (currentAge >= AGE_BRONZE && wood >= TAVERN_WOOD_COST && stone >= TAVERN_STONE_COST);
            } else if (buildMode == BUILD_SMELTER) {
                hoverAffordable = (currentAge >= AGE_BRONZE && wood >= SMELTER_WOOD_COST && stone >= SMELTER_STONE_COST);
            } else if (buildMode == BUILD_BARRACKS) {
                hoverAffordable = (currentAge >= AGE_MEDIEVAL && wood >= 8 && stone >= 4 && metal >= 2);
            } else if (buildMode == BUILD_WORKSHOP) {
                hoverAffordable = (currentAge >= AGE_IRON && wood >= WORKSHOP_WOOD_COST && stone >= WORKSHOP_STONE_COST && metal >= WORKSHOP_METAL_COST);
            } else if (buildMode == BUILD_MONUMENT) {
                hoverAffordable = (currentAge >= AGE_IRON && wood >= 50 && stone >= 50 && metal >= 10);
            } else {
                hoverAffordable = false;
            }
            hoverValid = (hoverRule == PLACE_OK) && hoverAffordable;

            if (huts[hoverGx][hoverGy]) {
                showTileTip = true;
                snprintf(tileTip, sizeof(tileTip), "Hut: houses 2 villagers");
            } else if (gatherers[hoverGx][hoverGy]) {
                showTileTip = true;
                snprintf(tileTip, sizeof(tileTip), "Gatherer Hut: +3 food per worker");
            } else if (campfires[hoverGx][hoverGy]) {
                showTileTip = true;
                snprintf(tileTip, sizeof(tileTip), "Campfire: +1 food/tick, +30 storage");
            } else if (roads[hoverGx][hoverGy]) {
                showTileTip = true;
                snprintf(tileTip, sizeof(tileTip), "Road: path tile");
            } else if (mines[hoverGx][hoverGy]) {
                showTileTip = true;
                snprintf(tileTip, sizeof(tileTip), "Mine: +2 metal/tick");
            } else if (taverns[hoverGx][hoverGy]) {
                showTileTip = true;
                snprintf(tileTip, sizeof(tileTip), "Tavern L%d: converts food to stability", tavernUpgradeLevel);
            } else if (smelters[hoverGx][hoverGy]) {
                showTileTip = true;
                snprintf(tileTip, sizeof(tileTip), "Smelter L%d: ore + wood -> metal", smelterUpgradeLevel);
            } else if (barracks[hoverGx][hoverGy]) {
                showTileTip = true;
                snprintf(tileTip, sizeof(tileTip), "Barracks L%d: trains militia over time", barracksUpgradeLevel);
            } else if (monuments[hoverGx][hoverGy]) {
                showTileTip = true;
                snprintf(tileTip, sizeof(tileTip), "Monument: progress Coronation with goods");
            } else if (workshops[hoverGx][hoverGy]) {
                showTileTip = true;
                snprintf(tileTip, sizeof(tileTip), "Workshop L%d: consumes metal into goods", workshopUpgradeLevel);
            } else if (territoryZones[hoverGx][hoverGy] == TERRITORY_ZONE_CORE) {
                showTileTip = true;
                snprintf(tileTip, sizeof(tileTip), "Territory Core: +10%% local production, stronger militia defense");
            } else if (territoryZones[hoverGx][hoverGy] == TERRITORY_ZONE_FRONTIER) {
                showTileTip = true;
                snprintf(tileTip, sizeof(tileTip), "Territory Frontier: +3%% local production");
            } else if (territoryZones[hoverGx][hoverGy] == TERRITORY_ZONE_OUTSIDE) {
                showTileTip = true;
                snprintf(tileTip, sizeof(tileTip), "Outside territory: -12%% local production until expanded");
            } else if (hoverRule == PLACE_BLOCKED_VILLAGER) {
                showTileTip = true;
                snprintf(tileTip, sizeof(tileTip), "Blocked: villager on tile");
            } else if (hoverRule == PLACE_CAMPFIRE_TOO_CLOSE) {
                showTileTip = true;
                snprintf(tileTip, sizeof(tileTip), "Blocked: campfire too close");
            } else if (!hoverAffordable) {
                showTileTip = true;
                if (buildMode == BUILD_HUT) {
                    snprintf(tileTip, sizeof(tileTip), "Need %d wood and %d stone", HUT_WOOD_COST, HUT_STONE_COST);
                } else if (buildMode == BUILD_GATHERER) {
                    snprintf(tileTip, sizeof(tileTip), "Need %d wood and %d stone", GATHERER_WOOD_COST, GATHERER_STONE_COST);
                } else if (buildMode == BUILD_CAMPFIRE) {
                    snprintf(tileTip, sizeof(tileTip), "Need %d wood and %d stone", CAMPFIRE_WOOD_COST, CAMPFIRE_STONE_COST);
                } else if (buildMode == BUILD_ROAD) {
                    snprintf(tileTip, sizeof(tileTip), "Need %d wood", ROAD_WOOD_COST);
                } else if (buildMode == BUILD_MINE) {
                    if (currentAge < AGE_BRONZE) {
                        snprintf(tileTip, sizeof(tileTip), "Requires Bronze Age");
                    } else {
                        snprintf(tileTip, sizeof(tileTip), "Need %d wood and %d stone", MINE_WOOD_COST, MINE_STONE_COST);
                    }
                } else if (buildMode == BUILD_TAVERN) {
                    if (currentAge < AGE_BRONZE) {
                        snprintf(tileTip, sizeof(tileTip), "Requires Bronze Age");
                    } else {
                        snprintf(tileTip, sizeof(tileTip), "Need %d wood and %d stone", TAVERN_WOOD_COST, TAVERN_STONE_COST);
                    }
                } else if (buildMode == BUILD_SMELTER) {
                    if (currentAge < AGE_BRONZE) {
                        snprintf(tileTip, sizeof(tileTip), "Requires Bronze Age");
                    } else {
                        snprintf(tileTip, sizeof(tileTip), "Need %d wood and %d stone", SMELTER_WOOD_COST, SMELTER_STONE_COST);
                    }
                } else if (buildMode == BUILD_WORKSHOP) {
                    if (currentAge < AGE_IRON) {
                        snprintf(tileTip, sizeof(tileTip), "Requires Iron Age");
                    } else {
                        snprintf(tileTip, sizeof(tileTip), "Need %d wood, %d stone, and %d metal", WORKSHOP_WOOD_COST, WORKSHOP_STONE_COST, WORKSHOP_METAL_COST);
                    }
                } else if (buildMode == BUILD_BARRACKS) {
                    if (currentAge < AGE_MEDIEVAL) {
                        snprintf(tileTip, sizeof(tileTip), "Requires Medieval Age");
                    } else {
                        snprintf(tileTip, sizeof(tileTip), "Need 8 wood, 4 stone, and 2 metal");
                    }
                } else if (buildMode == BUILD_MONUMENT) {
                    if (currentAge < AGE_IRON) {
                        snprintf(tileTip, sizeof(tileTip), "Requires Iron Age");
                    } else {
                        snprintf(tileTip, sizeof(tileTip), "Need 50 wood, 50 stone, and 10 metal");
                    }
                }
            }
        }

        // Old toolbar buttons removed - all building is now via dropdown menu
        
        if (inGameStarted && !showAgeUpScreen && !quickActionClicked && !commandClickConsumed && inBounds && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && currentMenu == MENU_NONE) {
            int gx = (int)hovered.x;
            int gy = (int)hovered.y;
            PlaceRuleResult placeRule = ValidatePlacement(buildMode, gx, gy, huts, gatherers, campfires, roads, mines, workshops, smelters, taverns, barracks, monuments, villagers);
            if (placeRule == PLACE_OK) {
                if (buildMode == BUILD_HUT) {
                    if (wood >= HUT_WOOD_COST && stone >= HUT_STONE_COST) {
                        huts[gx][gy] = true;
                        wood -= HUT_WOOD_COST;
                        stone -= HUT_STONE_COST;
                        PlayBuildSound();
                        RegisterPlacementAnim(&placementAnims, gx, gy);
                        EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Hut Built", (Color){140, 240, 140, 255}, (Color){140, 230, 150, 220}, 7, 0.9f);
                        EmitFloatingText(&floatingTexts, (float)gx, (float)gy, "-4 Wood", RED);
                        EmitFloatingText(&floatingTexts, (float)gx, (float)gy - 0.5f, "-2 Stone", (Color){200, 150, 100, 255});
                        snprintf(statusMessage, sizeof(statusMessage), "Built hut: -%d wood, -%d stone", HUT_WOOD_COST, HUT_STONE_COST);
                        statusTimer = 2.0f;
                    } else {
                        snprintf(statusMessage, sizeof(statusMessage), "Need %d wood and %d stone for a hut", HUT_WOOD_COST, HUT_STONE_COST);
                        statusTimer = 2.0f;
                    }
                } else if (buildMode == BUILD_GATHERER) {
                    if (wood >= GATHERER_WOOD_COST && stone >= GATHERER_STONE_COST) {
                        gatherers[gx][gy] = true;
                        wood -= GATHERER_WOOD_COST;
                        stone -= GATHERER_STONE_COST;
                        PlayBuildSound();
                        RegisterPlacementAnim(&placementAnims, gx, gy);
                        EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Gatherer Built", (Color){140, 240, 140, 255}, (Color){140, 220, 140, 220}, 7, 0.9f);
                        EmitFloatingText(&floatingTexts, (float)gx, (float)gy, "-4 Wood", RED);
                        EmitFloatingText(&floatingTexts, (float)gx, (float)gy - 0.5f, "-2 Stone", (Color){200, 150, 100, 255});
                        snprintf(statusMessage, sizeof(statusMessage), "Built gatherer hut: -%d wood, -%d stone", GATHERER_WOOD_COST, GATHERER_STONE_COST);
                        statusTimer = 2.0f;
                    } else {
                        snprintf(statusMessage, sizeof(statusMessage), "Need %d wood and %d stone for a gatherer hut", GATHERER_WOOD_COST, GATHERER_STONE_COST);
                        statusTimer = 2.0f;
                    }
                } else if (buildMode == BUILD_CAMPFIRE) {
                    if (wood >= CAMPFIRE_WOOD_COST && stone >= CAMPFIRE_STONE_COST) {
                        campfires[gx][gy] = true;
                        wood -= CAMPFIRE_WOOD_COST;
                        stone -= CAMPFIRE_STONE_COST;
                        PlayBuildSound();
                        RegisterPlacementAnim(&placementAnims, gx, gy);
                        EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Campfire Built", (Color){255, 220, 150, 255}, (Color){250, 160, 90, 220}, 8, 1.0f);
                        EmitFloatingText(&floatingTexts, (float)gx, (float)gy, "-3 Wood", RED);
                        EmitFloatingText(&floatingTexts, (float)gx, (float)gy - 0.5f, "-1 Stone", (Color){200, 150, 100, 255});
                        snprintf(statusMessage, sizeof(statusMessage), "Built campfire: -%d wood, -%d stone", CAMPFIRE_WOOD_COST, CAMPFIRE_STONE_COST);
                        statusTimer = 2.0f;
                    } else {
                        snprintf(statusMessage, sizeof(statusMessage), "Need %d wood and %d stone for a campfire", CAMPFIRE_WOOD_COST, CAMPFIRE_STONE_COST);
                        statusTimer = 2.0f;
                    }
                } else if (buildMode == BUILD_ROAD) {
                    if (wood >= ROAD_WOOD_COST) {
                        roads[gx][gy] = true;
                        wood -= ROAD_WOOD_COST;
                        PlayBuildSound();
                        RegisterPlacementAnim(&placementAnims, gx, gy);
                        EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Road Built", (Color){210, 220, 230, 255}, (Color){180, 190, 210, 190}, 4, 0.65f);
                        EmitFloatingText(&floatingTexts, (float)gx, (float)gy, "-1 Wood", RED);
                        snprintf(statusMessage, sizeof(statusMessage), "Built road: -%d wood", ROAD_WOOD_COST);
                        statusTimer = 1.7f;
                    } else {
                        snprintf(statusMessage, sizeof(statusMessage), "Need %d wood for a road", ROAD_WOOD_COST);
                        statusTimer = 1.7f;
                    }
                } else if (buildMode == BUILD_MINE) {
                    if (currentAge < AGE_BRONZE) {
                        snprintf(statusMessage, sizeof(statusMessage), "Mine requires Bronze Age");
                        statusTimer = 1.7f;
                    } else if (wood >= MINE_WOOD_COST && stone >= MINE_STONE_COST) {
                        mines[gx][gy] = true;
                        wood -= MINE_WOOD_COST;
                        stone -= MINE_STONE_COST;
                        PlayBuildSound();
                        RegisterPlacementAnim(&placementAnims, gx, gy);
                        EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Mine Built", (Color){180, 210, 255, 255}, (Color){160, 180, 235, 220}, 8, 1.0f);
                        EmitFloatingText(&floatingTexts, (float)gx, (float)gy, "-5 Wood", RED);
                        EmitFloatingText(&floatingTexts, (float)gx, (float)gy - 0.5f, "-3 Stone", (Color){200, 150, 100, 255});
                        snprintf(statusMessage, sizeof(statusMessage), "Built mine: -%d wood, -%d stone", MINE_WOOD_COST, MINE_STONE_COST);
                        statusTimer = 2.0f;
                    } else {
                        snprintf(statusMessage, sizeof(statusMessage), "Need %d wood and %d stone for a mine", MINE_WOOD_COST, MINE_STONE_COST);
                        statusTimer = 2.0f;
                    }
                } else if (buildMode == BUILD_WORKSHOP) {
                    if (currentAge < AGE_IRON) {
                        snprintf(statusMessage, sizeof(statusMessage), "Workshop requires Iron Age");
                        statusTimer = 1.7f;
                    } else if (wood >= WORKSHOP_WOOD_COST && stone >= WORKSHOP_STONE_COST && metal >= WORKSHOP_METAL_COST) {
                        workshops[gx][gy] = true;
                        wood -= WORKSHOP_WOOD_COST;
                        stone -= WORKSHOP_STONE_COST;
                        metal -= WORKSHOP_METAL_COST;
                        PlayBuildSound();
                        RegisterPlacementAnim(&placementAnims, gx, gy);
                        EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Workshop Built", (Color){230, 210, 140, 255}, (Color){230, 180, 90, 220}, 8, 1.0f);
                        EmitFloatingText(&floatingTexts, (float)gx, (float)gy, "-5 Wood", RED);
                        EmitFloatingText(&floatingTexts, (float)gx, (float)gy - 0.5f, "-3 Stone", (Color){200, 150, 100, 255});
                        EmitFloatingText(&floatingTexts, (float)gx, (float)gy - 1.0f, "-2 Metal", (Color){200, 200, 100, 255});
                        snprintf(statusMessage, sizeof(statusMessage), "Built workshop: -%d wood, -%d stone, -%d metal", WORKSHOP_WOOD_COST, WORKSHOP_STONE_COST, WORKSHOP_METAL_COST);
                        statusTimer = 2.0f;
                    } else {
                        snprintf(statusMessage, sizeof(statusMessage), "Need %d wood, %d stone, and %d metal for a workshop", WORKSHOP_WOOD_COST, WORKSHOP_STONE_COST, WORKSHOP_METAL_COST);
                        statusTimer = 2.0f;
                    }
                } else if (buildMode == BUILD_TAVERN) {
                    if (currentAge < AGE_BRONZE) {
                        snprintf(statusMessage, sizeof(statusMessage), "Tavern requires Bronze Age");
                        statusTimer = 1.7f;
                    } else if (wood >= TAVERN_WOOD_COST && stone >= TAVERN_STONE_COST) {
                        taverns[gx][gy] = true;
                        wood -= TAVERN_WOOD_COST;
                        stone -= TAVERN_STONE_COST;
                        PlayBuildSound();
                        RegisterPlacementAnim(&placementAnims, gx, gy);
                        EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Tavern Built", (Color){230, 190, 160, 255}, (Color){210, 130, 100, 220}, 8, 1.0f);
                        EmitFloatingText(&floatingTexts, (float)gx, (float)gy, "-5 Wood", RED);
                        EmitFloatingText(&floatingTexts, (float)gx, (float)gy - 0.5f, "-3 Stone", (Color){200, 150, 100, 255});
                        snprintf(statusMessage, sizeof(statusMessage), "Built tavern: boosts stability over time");
                        statusTimer = 2.0f;
                    } else {
                        snprintf(statusMessage, sizeof(statusMessage), "Need %d wood and %d stone for a tavern", TAVERN_WOOD_COST, TAVERN_STONE_COST);
                        statusTimer = 2.0f;
                    }
                } else if (buildMode == BUILD_SMELTER) {
                    if (currentAge < AGE_BRONZE) {
                        snprintf(statusMessage, sizeof(statusMessage), "Smelter requires Bronze Age");
                        statusTimer = 1.7f;
                    } else if (wood >= SMELTER_WOOD_COST && stone >= SMELTER_STONE_COST) {
                        smelters[gx][gy] = true;
                        wood -= SMELTER_WOOD_COST;
                        stone -= SMELTER_STONE_COST;
                        PlayBuildSound();
                        RegisterPlacementAnim(&placementAnims, gx, gy);
                        EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Smelter Built", (Color){255, 190, 130, 255}, (Color){255, 130, 70, 230}, 9, 1.05f);
                        EmitFloatingText(&floatingTexts, (float)gx, (float)gy, "-6 Wood", RED);
                        EmitFloatingText(&floatingTexts, (float)gx, (float)gy - 0.5f, "-6 Stone", (Color){200, 150, 100, 255});
                        snprintf(statusMessage, sizeof(statusMessage), "Built smelter: converts ore into metal");
                        statusTimer = 2.0f;
                    } else {
                        snprintf(statusMessage, sizeof(statusMessage), "Need %d wood and %d stone for a smelter", SMELTER_WOOD_COST, SMELTER_STONE_COST);
                        statusTimer = 2.0f;
                    }
                } else if (buildMode == BUILD_BARRACKS) {
                    if (currentAge < AGE_MEDIEVAL) {
                        snprintf(statusMessage, sizeof(statusMessage), "Barracks requires Medieval Age");
                        statusTimer = 1.7f;
                    } else if (wood >= 8 && stone >= 4 && metal >= 2) {
                        barracks[gx][gy] = true;
                        wood -= 8;
                        stone -= 4;
                        metal -= 2;
                        PlayBuildSound();
                        RegisterPlacementAnim(&placementAnims, gx, gy);
                        EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Barracks Built", (Color){230, 170, 170, 255}, (Color){220, 90, 90, 230}, 9, 1.05f);
                        EmitFloatingText(&floatingTexts, (float)gx, (float)gy, "-8 Wood", RED);
                        EmitFloatingText(&floatingTexts, (float)gx, (float)gy - 0.5f, "-4 Stone", (Color){200, 150, 100, 255});
                        EmitFloatingText(&floatingTexts, (float)gx, (float)gy - 1.0f, "-2 Metal", (Color){200, 200, 100, 255});
                        snprintf(statusMessage, sizeof(statusMessage), "Built barracks: -8 wood, -4 stone, -2 metal");
                        statusTimer = 2.0f;
                    } else {
                        snprintf(statusMessage, sizeof(statusMessage), "Need 8 wood, 4 stone, and 2 metal for barracks");
                        statusTimer = 2.0f;
                    }
                } else if (buildMode == BUILD_MONUMENT) {
                    if (currentAge < AGE_IRON) {
                        snprintf(statusMessage, sizeof(statusMessage), "Monument requires Iron Age");
                        statusTimer = 1.7f;
                    } else if (wood >= 50 && stone >= 50 && metal >= 10) {
                        monuments[gx][gy] = true;
                        wood -= 50;
                        stone -= 50;
                        metal -= 10;
                        PlayBuildSound();
                        RegisterPlacementAnim(&placementAnims, gx, gy);
                        EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Monument Raised!", (Color){255, 230, 140, 255}, (Color){255, 210, 100, 245}, 12, 1.2f);
                        EmitFloatingText(&floatingTexts, (float)gx, (float)gy, "-50 Wood", RED);
                        EmitFloatingText(&floatingTexts, (float)gx, (float)gy - 0.5f, "-50 Stone", (Color){200, 150, 100, 255});
                        EmitFloatingText(&floatingTexts, (float)gx, (float)gy - 1.0f, "-10 Metal", (Color){200, 200, 100, 255});
                        snprintf(statusMessage, sizeof(statusMessage), "LEGENDARY! Built a Monument: -50 wood, -50 stone, -10 metal");
                        statusTimer = 3.0f;
                        hasWon = true;
                    } else {
                        snprintf(statusMessage, sizeof(statusMessage), "Need 50 wood, 50 stone, and 10 metal for monument");
                        statusTimer = 2.0f;
                    }
                }
            } else if (placeRule == PLACE_BLOCKED_BUILDING) {
                snprintf(statusMessage, sizeof(statusMessage), "Cannot build here: tile already occupied");
                statusTimer = 1.7f;
                PlayErrorSound();
                EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Blocked", (Color){255, 140, 140, 255}, (Color){210, 90, 90, 210}, 5, 0.7f);
            } else if (placeRule == PLACE_BLOCKED_VILLAGER) {
                snprintf(statusMessage, sizeof(statusMessage), "Cannot build here: villager in the way");
                statusTimer = 1.7f;
                PlayErrorSound();
                EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Villager Blocking", (Color){255, 160, 140, 255}, (Color){220, 120, 100, 210}, 5, 0.7f);
            } else if (placeRule == PLACE_CAMPFIRE_TOO_CLOSE) {
                snprintf(statusMessage, sizeof(statusMessage), "Cannot build campfire: too close to another campfire");
                statusTimer = 1.7f;
                PlayErrorSound();
                EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Too Close", (Color){255, 170, 130, 255}, (Color){230, 120, 80, 210}, 5, 0.7f);
            }
        }
        if (!showAgeUpScreen && inBounds && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && currentMenu == MENU_NONE) {
            int gx = (int)hovered.x;
            int gy = (int)hovered.y;
            if (huts[gx][gy]) {
                huts[gx][gy] = false;
                PlayRemoveSound();
                EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Hut Removed", (Color){255, 180, 180, 255}, (Color){180, 180, 180, 200}, 6, 0.8f);
                snprintf(statusMessage, sizeof(statusMessage), "Removed hut");
                statusTimer = 2.0f;
            } else if (gatherers[gx][gy]) {
                gatherers[gx][gy] = false;
                PlayRemoveSound();
                EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Gatherer Removed", (Color){255, 180, 180, 255}, (Color){180, 180, 180, 200}, 6, 0.8f);
                snprintf(statusMessage, sizeof(statusMessage), "Removed gatherer hut");
                statusTimer = 2.0f;
            } else if (campfires[gx][gy]) {
                campfires[gx][gy] = false;
                PlayRemoveSound();
                EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Campfire Removed", (Color){255, 190, 160, 255}, (Color){190, 180, 180, 200}, 6, 0.8f);
                snprintf(statusMessage, sizeof(statusMessage), "Removed campfire");
                statusTimer = 2.0f;
            } else if (roads[gx][gy]) {
                roads[gx][gy] = false;
                PlayRemoveSound();
                EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Road Removed", (Color){240, 200, 200, 255}, (Color){185, 185, 185, 190}, 4, 0.7f);
                snprintf(statusMessage, sizeof(statusMessage), "Removed road");
                statusTimer = 1.7f;
            } else if (mines[gx][gy]) {
                mines[gx][gy] = false;
                PlayRemoveSound();
                EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Mine Removed", (Color){240, 200, 200, 255}, (Color){185, 185, 185, 190}, 5, 0.75f);
                snprintf(statusMessage, sizeof(statusMessage), "Removed mine");
                statusTimer = 1.7f;
            } else if (workshops[gx][gy]) {
                workshops[gx][gy] = false;
                PlayRemoveSound();
                EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Workshop Removed", (Color){240, 200, 200, 255}, (Color){185, 185, 185, 190}, 5, 0.75f);
                snprintf(statusMessage, sizeof(statusMessage), "Removed workshop");
                statusTimer = 1.7f;
            } else if (taverns[gx][gy]) {
                taverns[gx][gy] = false;
                PlayRemoveSound();
                EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Tavern Removed", (Color){240, 200, 200, 255}, (Color){185, 185, 185, 190}, 5, 0.75f);
                snprintf(statusMessage, sizeof(statusMessage), "Removed tavern");
                statusTimer = 1.7f;
            } else if (smelters[gx][gy]) {
                smelters[gx][gy] = false;
                PlayRemoveSound();
                EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Smelter Removed", (Color){240, 200, 200, 255}, (Color){185, 185, 185, 190}, 5, 0.75f);
                snprintf(statusMessage, sizeof(statusMessage), "Removed smelter");
                statusTimer = 1.7f;
            } else if (barracks[gx][gy]) {
                barracks[gx][gy] = false;
                PlayRemoveSound();
                EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Barracks Removed", (Color){240, 200, 200, 255}, (Color){185, 185, 185, 190}, 6, 0.8f);
                snprintf(statusMessage, sizeof(statusMessage), "Removed barracks");
                statusTimer = 1.7f;
            } else if (monuments[gx][gy]) {
                monuments[gx][gy] = false;
                PlayRemoveSound();
                hasWon = false;
                EmitTileFeedback(&floatingTexts, &particles, gx, gy, "Monument Removed", (Color){255, 170, 170, 255}, (Color){200, 170, 170, 210}, 7, 0.85f);
                snprintf(statusMessage, sizeof(statusMessage), "Removed monument");
                statusTimer = 1.7f;
            }
        }

        if (!showAgeUpScreen && currentMenu == MENU_NONE && canAdvance && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Rectangle advanceBtn = {SCREEN_WIDTH - 280, SCREEN_HEIGHT - 80, 260, 60};
            if (CheckCollisionPointRec(mouse, advanceBtn)) {
                if (currentAge == AGE_STONE) {
                    currentAge = AGE_BRONZE;
                    PlayAgeUpSound();
                    snprintf(ageUpTitle, sizeof(ageUpTitle), "Age Up Complete");
                    snprintf(ageUpSubtitle, sizeof(ageUpSubtitle), "Welcome to the Bronze Age");
                } else if (currentAge == AGE_BRONZE) {
                    currentAge = AGE_IRON;
                    PlayAgeUpSound();
                    snprintf(ageUpTitle, sizeof(ageUpTitle), "Age Up Complete");
                    snprintf(ageUpSubtitle, sizeof(ageUpSubtitle), "Welcome to the Iron Age");
                } else if (currentAge == AGE_IRON) {
                    currentAge = AGE_MEDIEVAL;
                    PlayAgeUpSound();
                    snprintf(ageUpTitle, sizeof(ageUpTitle), "Age Up Complete");
                    snprintf(ageUpSubtitle, sizeof(ageUpSubtitle), "Welcome to the Medieval Age");
                }
                canAdvance = false;
                showAgeUpScreen = true;
            }
        }

        if (showAgeUpScreen && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))) {
            showAgeUpScreen = false;
            if (currentAge == AGE_BRONZE) {
                snprintf(statusMessage, sizeof(statusMessage), "Bronze Age started: new unlocks coming soon.");
            } else if (currentAge == AGE_IRON) {
                snprintf(statusMessage, sizeof(statusMessage), "Iron Age started: industry now adds food/stability pressure.");
            } else {
                snprintf(statusMessage, sizeof(statusMessage), "Medieval Age started: armies add extra food overhead.");
            }
            statusTimer = 2.4f;
        }
        if (showAgeUpScreen && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, ageContinueButton)) {
            showAgeUpScreen = false;
            if (currentAge == AGE_BRONZE) {
                snprintf(statusMessage, sizeof(statusMessage), "Bronze Age started: new unlocks coming soon.");
            } else if (currentAge == AGE_IRON) {
                snprintf(statusMessage, sizeof(statusMessage), "Iron Age started: industry now adds food/stability pressure.");
            } else {
                snprintf(statusMessage, sizeof(statusMessage), "Medieval Age started: armies add extra food overhead.");
            }
            statusTimer = 2.4f;
        }

        if (currentAge >= AGE_BRONZE && !rewardedBronzeAge) {
            char lpMsg[96] = "";
            AddLegacyPoints(&metaProgress, 2, "Bronze Age reached", lpMsg, sizeof(lpMsg));
            rewardedBronzeAge = true;
            SaveMetaProgress(&metaProgress);
            snprintf(statusMessage, sizeof(statusMessage), "%s", lpMsg);
            statusTimer = 2.5f;
        }
        if (currentAge >= AGE_IRON && !rewardedIronAge) {
            char lpMsg[96] = "";
            AddLegacyPoints(&metaProgress, 3, "Iron Age reached", lpMsg, sizeof(lpMsg));
            rewardedIronAge = true;
            SaveMetaProgress(&metaProgress);
            snprintf(statusMessage, sizeof(statusMessage), "%s", lpMsg);
            statusTimer = 2.5f;
        }
        if (currentAge >= AGE_MEDIEVAL && !rewardedMedievalAge) {
            char lpMsg[96] = "";
            AddLegacyPoints(&metaProgress, 4, "Medieval Age reached", lpMsg, sizeof(lpMsg));
            rewardedMedievalAge = true;
            SaveMetaProgress(&metaProgress);
            snprintf(statusMessage, sizeof(statusMessage), "%s", lpMsg);
            statusTimer = 2.5f;
        }

        // Menu system: ESC key opens/closes menu
        if (!showAgeUpScreen && inGameStarted && IsKeyPressed(KEY_ESCAPE)) {
            if (currentMenu == MENU_NONE) {
                currentMenu = MENU_MAIN;
            } else if (currentMenu == MENU_MAIN) {
                currentMenu = MENU_NONE;
            } else {
                currentMenu = MENU_MAIN;
            }
        }
        if (!inGameStarted && currentMenu == MENU_NONE) {
            currentMenu = MENU_START;
        }
        
        // Handle menu navigation
        if (currentMenu != MENU_NONE) {
            MenuState nextMenu = HandleMenuInput(currentMenu);
            if (nextMenu != currentMenu) {
                currentMenu = nextMenu;
            }
        }
        
        if (currentMenu == MENU_MAIN && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !quickActionClicked) {
            Rectangle panelRect = GetMenuPanelRect(MENU_MAIN, SCREEN_WIDTH, SCREEN_HEIGHT);
            Rectangle closeRect = GetMenuCloseRect(MENU_MAIN, SCREEN_WIDTH, SCREEN_HEIGHT);
            int panelX = (int)panelRect.x;
            int panelY = (int)panelRect.y;
            int panelW = (int)panelRect.width;
            int optionY = panelY + 70;
            int optionSpacing = 60;
            Rectangle saveRect = {(float)(panelX + 22), (float)(optionY - 8), (float)(panelW - 64), 42.0f};
            Rectangle settingsRect = {(float)(panelX + 22), (float)(optionY + optionSpacing - 8), (float)(panelW - 64), 42.0f};
            Rectangle resumeRect = {(float)(panelX + 22), (float)(optionY + optionSpacing * 2 - 8), (float)(panelW - 64), 42.0f};
            if (!CheckCollisionPointRec(mouse, panelRect) || CheckCollisionPointRec(mouse, closeRect)) {
                currentMenu = MENU_NONE;
            } else if (CheckCollisionPointRec(mouse, saveRect)) {
                currentMenu = MENU_SAVE;
            } else if (CheckCollisionPointRec(mouse, settingsRect)) {
                currentMenu = MENU_SETTINGS;
            } else if (CheckCollisionPointRec(mouse, resumeRect)) {
                currentMenu = MENU_NONE;
            }
        }
        
        BuildingCounts counts = CountAllBuildings(
            huts, gatherers, campfires, roads, mines, workshops, smelters, taverns, barracks, monuments
        );
        int hutCount = counts.huts;
        int gathererCount = counts.gatherers;
        int campfireCount = counts.campfires;
        int roadCount = counts.roads;
        int mineCount = counts.mines;
        int workshopCount = counts.workshops;
        int smelterCount = counts.smelters;
        int tavernCount = counts.taverns;
        int barracksCount = counts.barracks;
        int monumentCount = counts.monuments;
        territoryCoreBuildings = 0;
        territoryFrontierBuildings = 0;
        territoryOutsideBuildings = 0;
        for (int by = 0; by < MAP_H; by++) {
            for (int bx = 0; bx < MAP_W; bx++) {
                if (!(huts[bx][by] || gatherers[bx][by] || mines[bx][by] || workshops[bx][by] || smelters[bx][by] || taverns[bx][by] || barracks[bx][by] || monuments[bx][by])) {
                    continue;
                }
                TerritoryZone zone = territoryZones[bx][by];
                if (zone == TERRITORY_ZONE_CORE) {
                    territoryCoreBuildings++;
                } else if (zone == TERRITORY_ZONE_FRONTIER) {
                    territoryFrontierBuildings++;
                } else {
                    territoryOutsideBuildings++;
                }
            }
        }
        
        int population = hutCount * 2;
        int storageCap = 40 + hutCount * 5 + campfireCount * 30;
        bool hasGatherer = (gathererCount > 0);
        bool hasMine = (mineCount > 0);
        bool hasWorkshop = (workshopCount > 0);
        bool hasBarracks = (barracksCount > 0);
        bool hasMilitia = (combat.militia_count > 0);
        int totalTerritoryProducers = territoryCoreBuildings + territoryFrontierBuildings + territoryOutsideBuildings;
        if (totalTerritoryProducers > 0) {
            float territoryWeighted = territoryCoreBuildings * 0.10f + territoryFrontierBuildings * 0.03f - territoryOutsideBuildings * 0.12f;
            territoryProductionBonusPct = (territoryWeighted / (float)totalTerritoryProducers) * 100.0f;
        } else {
            territoryProductionBonusPct = 0.0f;
        }
        int territoryInfluenceScore = territoryCoreBuildings * 3 + territoryFrontierBuildings;
        territoryDefenseBonusPct = territoryInfluenceScore * 0.25f;
        if (territoryDefenseBonusPct > 20.0f) {
            territoryDefenseBonusPct = 20.0f;
        }

        // Update combat system after territory data is up-to-date
        int total_resources = food + wood + stone + metal;
        UpdateCombat(&combat, currentAge, total_resources, difficultyModifier, territoryDefenseBonusPct * 0.01f, dt);

        // Handle research activation from RESEARCH menu (1-3 keys)
        if (currentMenu == MENU_RESEARCH) {
            if (IsKeyPressed(KEY_ONE) && currentAge >= AGE_BRONZE && advancedFarming == 0) {
                advancedFarming = 1;
                farmingMidNotified = false;
                currentMenu = MENU_NONE;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Advanced Farming research");
                statusTimer = 2.0f;
                EmitCenterFeedback(&floatingTexts, &particles, "Research: Advanced Farming", (Color){255, 220, 120, 255}, (Color){245, 190, 90, 220});
            }
            if (IsKeyPressed(KEY_TWO) && currentAge >= AGE_BRONZE && metalworking == 0) {
                metalworking = 1;
                metalMidNotified = false;
                currentMenu = MENU_NONE;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Metalworking research");
                statusTimer = 2.0f;
                EmitCenterFeedback(&floatingTexts, &particles, "Research: Metalworking", (Color){255, 220, 120, 255}, (Color){245, 190, 90, 220});
            }
            if (IsKeyPressed(KEY_THREE) && currentAge >= AGE_MEDIEVAL && defense == 0) {
                defense = 1;
                defenseMidNotified = false;
                currentMenu = MENU_NONE;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Defense research");
                statusTimer = 2.0f;
                EmitCenterFeedback(&floatingTexts, &particles, "Research: Defense", (Color){255, 220, 120, 255}, (Color){245, 190, 90, 220});
            }
            if (IsKeyPressed(KEY_FOUR) && currentAge >= AGE_IRON && logistics == 0) {
                logistics = 1;
                logisticsMidNotified = false;
                currentMenu = MENU_NONE;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Logistics research");
                statusTimer = 2.0f;
                EmitCenterFeedback(&floatingTexts, &particles, "Research: Logistics", (Color){255, 220, 120, 255}, (Color){245, 190, 90, 220});
            }
            if (IsKeyPressed(KEY_FIVE) && currentAge >= AGE_MEDIEVAL && commandDrills == 0) {
                commandDrills = 1;
                commandMidNotified = false;
                currentMenu = MENU_NONE;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Command Drills research");
                statusTimer = 2.0f;
                EmitCenterFeedback(&floatingTexts, &particles, "Research: Command Drills", (Color){255, 220, 120, 255}, (Color){245, 190, 90, 220});
            }
            if (IsKeyPressed(KEY_SIX) && currentAge >= AGE_MEDIEVAL && commandDrills == 2) {
                commandDrills = 3;
                commandMidNotified = false;
                currentMenu = MENU_NONE;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Elite Command research");
                statusTimer = 2.0f;
                EmitCenterFeedback(&floatingTexts, &particles, "Research: Elite Command", (Color){255, 220, 120, 255}, (Color){245, 190, 90, 220});
            }
            if (IsKeyPressed(KEY_SEVEN) && currentAge >= AGE_IRON && logistics == 2) {
                logistics = 3;
                logisticsMidNotified = false;
                currentMenu = MENU_NONE;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Trade Network research");
                statusTimer = 2.0f;
                EmitCenterFeedback(&floatingTexts, &particles, "Research: Trade Network", (Color){255, 220, 120, 255}, (Color){245, 190, 90, 220});
            }
            if (IsKeyPressed(KEY_EIGHT) && smelterCount > 0 && smelterUpgradeLevel < 3) {
                bool canUpgrade = (smelterUpgradeLevel == 1 && logistics == 2) || (smelterUpgradeLevel == 2 && logistics == 4);
                int metalCost = (smelterUpgradeLevel == 1) ? SMELTER_UPGRADE_T2_METAL_COST : SMELTER_UPGRADE_T3_METAL_COST;
                int goodsCost = (smelterUpgradeLevel == 1) ? SMELTER_UPGRADE_T2_GOODS_COST : SMELTER_UPGRADE_T3_GOODS_COST;
                if (!canUpgrade) {
                    snprintf(statusMessage, sizeof(statusMessage), "Smelter upgrade locked: complete Logistics/Trade Network first");
                    statusTimer = 2.0f;
                } else if (metal >= metalCost && goods >= goodsCost) {
                    metal -= metalCost;
                    goods -= goodsCost;
                    smelterUpgradeLevel++;
                    currentMenu = MENU_NONE;
                    snprintf(statusMessage, sizeof(statusMessage), "Smelter upgraded to Tier %d", smelterUpgradeLevel);
                    statusTimer = 2.2f;
                } else {
                    snprintf(statusMessage, sizeof(statusMessage), "Need %d metal and %d goods for Smelter upgrade", metalCost, goodsCost);
                    statusTimer = 2.0f;
                }
            }
            if (IsKeyPressed(KEY_NINE) && workshopCount > 0 && workshopUpgradeLevel < 3) {
                bool canUpgrade = (workshopUpgradeLevel == 1 && logistics == 2) || (workshopUpgradeLevel == 2 && logistics == 4);
                int metalCost = (workshopUpgradeLevel == 1) ? WORKSHOP_UPGRADE_T2_METAL_COST : WORKSHOP_UPGRADE_T3_METAL_COST;
                int goodsCost = (workshopUpgradeLevel == 1) ? WORKSHOP_UPGRADE_T2_GOODS_COST : WORKSHOP_UPGRADE_T3_GOODS_COST;
                if (!canUpgrade) {
                    snprintf(statusMessage, sizeof(statusMessage), "Workshop upgrade locked: complete Logistics/Trade Network first");
                    statusTimer = 2.0f;
                } else if (metal >= metalCost && goods >= goodsCost) {
                    metal -= metalCost;
                    goods -= goodsCost;
                    workshopUpgradeLevel++;
                    currentMenu = MENU_NONE;
                    snprintf(statusMessage, sizeof(statusMessage), "Workshop upgraded to Tier %d", workshopUpgradeLevel);
                    statusTimer = 2.2f;
                } else {
                    snprintf(statusMessage, sizeof(statusMessage), "Need %d metal and %d goods for Workshop upgrade", metalCost, goodsCost);
                    statusTimer = 2.0f;
                }
            }
            if (IsKeyPressed(KEY_J) && tavernCount > 0 && tavernUpgradeLevel < 2) {
                if (logistics < 2) {
                    snprintf(statusMessage, sizeof(statusMessage), "Tavern upgrade locked: complete Logistics first");
                    statusTimer = 2.0f;
                } else if (metal >= TAVERN_UPGRADE_T2_METAL_COST && goods >= TAVERN_UPGRADE_T2_GOODS_COST) {
                    metal -= TAVERN_UPGRADE_T2_METAL_COST;
                    goods -= TAVERN_UPGRADE_T2_GOODS_COST;
                    tavernUpgradeLevel = 2;
                    currentMenu = MENU_NONE;
                    snprintf(statusMessage, sizeof(statusMessage), "Tavern upgraded to Tier 2");
                    statusTimer = 2.2f;
                } else {
                    snprintf(statusMessage, sizeof(statusMessage), "Need %d metal and %d goods for Tavern upgrade", TAVERN_UPGRADE_T2_METAL_COST, TAVERN_UPGRADE_T2_GOODS_COST);
                    statusTimer = 2.0f;
                }
            }
            if (IsKeyPressed(KEY_G) && barracksCount > 0 && barracksUpgradeLevel < 2) {
                if (commandDrills < 2) {
                    snprintf(statusMessage, sizeof(statusMessage), "Barracks upgrade locked: complete Command Drills first");
                    statusTimer = 2.0f;
                } else if (metal >= BARRACKS_UPGRADE_T2_METAL_COST && goods >= BARRACKS_UPGRADE_T2_GOODS_COST) {
                    metal -= BARRACKS_UPGRADE_T2_METAL_COST;
                    goods -= BARRACKS_UPGRADE_T2_GOODS_COST;
                    barracksUpgradeLevel = 2;
                    currentMenu = MENU_NONE;
                    snprintf(statusMessage, sizeof(statusMessage), "Barracks upgraded to Tier 2");
                    statusTimer = 2.2f;
                } else {
                    snprintf(statusMessage, sizeof(statusMessage), "Need %d metal and %d goods for Barracks upgrade", BARRACKS_UPGRADE_T2_METAL_COST, BARRACKS_UPGRADE_T2_GOODS_COST);
                    statusTimer = 2.0f;
                }
            }
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !quickActionClicked) {
                Rectangle panelRect = GetMenuPanelRect(MENU_RESEARCH, SCREEN_WIDTH, SCREEN_HEIGHT);
                Rectangle closeRect = GetMenuCloseRect(MENU_RESEARCH, SCREEN_WIDTH, SCREEN_HEIGHT);
                if (!CheckCollisionPointRec(mouse, panelRect) || CheckCollisionPointRec(mouse, closeRect)) {
                    currentMenu = MENU_NONE;
                }
            }
        }
        
        // Save/load interactions handled as mouse clicks in menu draw pass.

        // Quit: Ctrl+Q only (don't use WindowShouldClose() as it also detects ESC)
        if (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_Q)) {
            shouldQuit = true;
        }
        
        // Quick Save: Ctrl+S (saves to slot 0 without opening menu)
        if (!showAgeUpScreen && currentMenu == MENU_NONE && IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_S)) {
            if (SaveGameToSlot(0, currentAge, food, wood, stone, metal, stability,
                               huts, gatherers, campfires, roads, mines, workshops, villagers)) {
                snprintf(statusMessage, sizeof(statusMessage), "⚡ Quick saved to slot 1");
            } else {
                snprintf(statusMessage, sizeof(statusMessage), "Quick save failed: %s", GetLastSlotError());
            }
            statusTimer = 1.5f;
        }

        // Audio controls
        if (!showAgeUpScreen && IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_M)) {
            ToggleMusic();
            snprintf(statusMessage, sizeof(statusMessage), "Music %s", gAudioCache.musicEnabled ? "ON" : "OFF");
            statusTimer = 1.5f;
        }
        if (!showAgeUpScreen && IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_N)) {
            ToggleSound();
            snprintf(statusMessage, sizeof(statusMessage), "Sound Effects %s", gAudioCache.soundEnabled ? "ON" : "OFF");
            statusTimer = 1.5f;
        }

        if (!showAgeUpScreen && IsKeyPressed(KEY_R)) {
            for (int y = 0; y < MAP_H; y++) {
                for (int x = 0; x < MAP_W; x++) {
                    huts[x][y] = false;
                    gatherers[x][y] = false;
                    campfires[x][y] = false;
                    roads[x][y] = false;
                    mines[x][y] = false;
                    workshops[x][y] = false;
                    smelters[x][y] = false;
                    taverns[x][y] = false;
                    barracks[x][y] = false;
                    monuments[x][y] = false;
                }
            }
            for (int i = 0; i < MAX_VILLAGERS; i++) {
                villagers[i] = (Villager){0};
            }
            food = 20;
            wood = 18;
            stone = 10;
            metal = 0;
            ore = 0;
            goods = 0;
            smelterOutput = 0;
            workshopOutput = 0;
            smelterBlocked = false;
            workshopBlocked = false;
            logisticsConnected = 0;
            logisticsStrained = 0;
            logisticsIsolated = 0;
            logisticsDroppedFood = 0;
            logisticsDroppedOre = 0;
            logisticsDroppedGoods = 0;
            tavernOutput = 0;
            barracksOutput = 0;
            tickCount = 0;
            tickAccumulator = 0.0f;
            elapsedSeconds = 0;
            seasonTimer = 0.0f;
            currentSeason = SEASON_SPRING;
            eventTimer = 0.0f;
            eventFoodMult = 1.0f;
            eventOreMult = 1.0f;
            eventStabilityDelta = 0.0f;
            eventEffectTimer = 0.0f;
            InitializeCombatSystem(&combat);
            logistics = 0;
            commandDrills = 0;
            smelterUpgradeLevel = 1;
            workshopUpgradeLevel = 1;
            tavernUpgradeLevel = 1;
            barracksUpgradeLevel = 1;
            logisticsResearch = 0.0f;
            commandResearch = 0.0f;
            objectiveChainIndex = 0;
            objectiveStepIndex = 0;
            objectiveStepComplete = false;
            objectiveChainFinished = false;
            frontierDoctrineUnlocked = false;
            eventObjectivePulse = 0;
            rewardedBronzeAge = false;
            rewardedIronAge = false;
            rewardedMedievalAge = false;
            rewardedVictory = false;
            activeScenarioIndex = 0;
            for (int i = 0; i < BALANCE_SCENARIO_COUNT; i++) {
                scenarioResults[i] = (BalanceScenarioResult){0};
            }
            monumentProgress = 0;
            hasCoronation = false;
            hasWon = false;
            currentAge = AGE_STONE;
            canAdvance = false;
            showAgeUpScreen = false;
            StartRunWithMeta(&metaProgress, &food, &wood, &stone, &metal, campfires, gameDifficulty == DIFFICULTY_EASY, statusMessage, sizeof(statusMessage));
            statusTimer = 2.0f;
        }

        // Save game: Ctrl+S
        if (!showAgeUpScreen && IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_S)) {
            if (SaveGame(currentAge, food, wood, stone, metal, stability, huts, gatherers, campfires, roads, mines, workshops, villagers)) {
                snprintf(statusMessage, sizeof(statusMessage), "Game saved successfully!");
                statusTimer = 2.0f;
            } else {
                snprintf(statusMessage, sizeof(statusMessage), "Failed to save game");
                statusTimer = 2.0f;
            }
        }

        // Load game: Ctrl+L
        if (!showAgeUpScreen && IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_L)) {
            if (LoadGame(&currentAge, &food, &wood, &stone, &metal, &stability, huts, gatherers, campfires, roads, mines, workshops, villagers)) {
                snprintf(statusMessage, sizeof(statusMessage), "Game loaded successfully!");
                statusTimer = 2.0f;
                tickCount = 0;
                tickAccumulator = 0.0f;
                elapsedSeconds = 0;
                seasonTimer = 0.0f;
                currentSeason = SEASON_SPRING;
                smelterUpgradeLevel = 1;
                workshopUpgradeLevel = 1;
                tavernUpgradeLevel = 1;
                barracksUpgradeLevel = 1;
                objectiveChainIndex = 0;
                objectiveStepIndex = 0;
                objectiveStepComplete = false;
                objectiveChainFinished = false;
                frontierDoctrineUnlocked = false;
                eventObjectivePulse = 0;
                rewardedBronzeAge = false;
                rewardedIronAge = false;
                rewardedMedievalAge = false;
                rewardedVictory = false;
                activeScenarioIndex = 0;
                for (int i = 0; i < BALANCE_SCENARIO_COUNT; i++) {
                    scenarioResults[i] = (BalanceScenarioResult){0};
                }
            } else {
                const char *err = GetLastSaveError();
                snprintf(statusMessage, sizeof(statusMessage), "Load failed: %s", (err && err[0]) ? err : "Unknown save error");
                statusTimer = 2.0f;
            }
        }

        // Research input: P for farming, M for metalworking, D for defense
        if (!showAgeUpScreen && currentMenu == MENU_NONE) {
            if (IsKeyPressed(KEY_F3)) {
                showBalanceDebug = !showBalanceDebug;
                snprintf(statusMessage, sizeof(statusMessage), "Balance checkpoints overlay: %s", showBalanceDebug ? "ON" : "OFF");
                statusTimer = 1.7f;
            }
            if (IsKeyPressed(KEY_P) && currentAge >= AGE_BRONZE && advancedFarming == 0) {
                advancedFarming = 1;
                farmingMidNotified = false;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Advanced Farming research");
                statusTimer = 2.0f;
                EmitCenterFeedback(&floatingTexts, &particles, "Research: Advanced Farming", (Color){255, 220, 120, 255}, (Color){245, 190, 90, 220});
            }
            if (IsKeyPressed(KEY_M) && currentAge >= AGE_BRONZE && metalworking == 0) {
                metalworking = 1;
                metalMidNotified = false;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Metalworking research");
                statusTimer = 2.0f;
                EmitCenterFeedback(&floatingTexts, &particles, "Research: Metalworking", (Color){255, 220, 120, 255}, (Color){245, 190, 90, 220});
            }
            if (IsKeyPressed(KEY_D) && currentAge >= AGE_MEDIEVAL && defense == 0) {
                defense = 1;
                defenseMidNotified = false;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Defense research");
                statusTimer = 2.0f;
                EmitCenterFeedback(&floatingTexts, &particles, "Research: Defense", (Color){255, 220, 120, 255}, (Color){245, 190, 90, 220});
            }
            if (IsKeyPressed(KEY_L) && currentAge >= AGE_IRON && logistics == 0) {
                logistics = 1;
                logisticsMidNotified = false;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Logistics research");
                statusTimer = 2.0f;
                EmitCenterFeedback(&floatingTexts, &particles, "Research: Logistics", (Color){255, 220, 120, 255}, (Color){245, 190, 90, 220});
            }
            if (IsKeyPressed(KEY_K) && currentAge >= AGE_MEDIEVAL && commandDrills == 0) {
                commandDrills = 1;
                commandMidNotified = false;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Command Drills research");
                statusTimer = 2.0f;
                EmitCenterFeedback(&floatingTexts, &particles, "Research: Command Drills", (Color){255, 220, 120, 255}, (Color){245, 190, 90, 220});
            }
            if (IsKeyPressed(KEY_U) && currentAge >= AGE_MEDIEVAL && commandDrills == 2) {
                commandDrills = 3;
                commandMidNotified = false;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Elite Command research");
                statusTimer = 2.0f;
                EmitCenterFeedback(&floatingTexts, &particles, "Research: Elite Command", (Color){255, 220, 120, 255}, (Color){245, 190, 90, 220});
            }
            if (IsKeyPressed(KEY_T) && currentAge >= AGE_IRON && logistics == 2) {
                logistics = 3;
                logisticsMidNotified = false;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Trade Network research");
                statusTimer = 2.0f;
                EmitCenterFeedback(&floatingTexts, &particles, "Research: Trade Network", (Color){255, 220, 120, 255}, (Color){245, 190, 90, 220});
            }
            if (IsKeyPressed(KEY_F)) {
                workPolicy = WORK_POLICY_FOOD;
                snprintf(statusMessage, sizeof(statusMessage), "Work policy set: FOOD priority");
                statusTimer = 1.7f;
            } else if (IsKeyPressed(KEY_I)) {
                workPolicy = WORK_POLICY_INDUSTRY;
                snprintf(statusMessage, sizeof(statusMessage), "Work policy set: INDUSTRY priority");
                statusTimer = 1.7f;
            } else if (IsKeyPressed(KEY_B)) {
                workPolicy = WORK_POLICY_BALANCED;
                snprintf(statusMessage, sizeof(statusMessage), "Work policy set: BALANCED");
                statusTimer = 1.7f;
            }
            if (IsKeyPressed(KEY_C)) {
                combat.rally_active = !combat.rally_active;
                snprintf(statusMessage, sizeof(statusMessage), "Rally mode: %s (Ctrl+click map to set)", combat.rally_active ? "ON" : "OFF");
                statusTimer = 1.7f;
                EmitCenterFeedback(&floatingTexts, &particles, combat.rally_active ? "Rally ON" : "Rally OFF",
                    combat.rally_active ? (Color){130, 220, 255, 255} : (Color){200, 200, 200, 255},
                    combat.rally_active ? (Color){110, 200, 245, 220} : (Color){150, 150, 150, 180});
            }
            if (IsKeyPressed(KEY_X)) {
                combat.defense_active = !combat.defense_active;
                snprintf(statusMessage, sizeof(statusMessage), "Defense zone: %s (Alt+click map to set)", combat.defense_active ? "ON" : "OFF");
                statusTimer = 1.7f;
                EmitCenterFeedback(&floatingTexts, &particles, combat.defense_active ? "Defense ON" : "Defense OFF",
                    combat.defense_active ? (Color){170, 255, 180, 255} : (Color){200, 200, 200, 255},
                    combat.defense_active ? (Color){130, 230, 140, 220} : (Color){150, 150, 150, 180});
            }
            if (IsKeyPressed(KEY_TAB)) {
                combat.target_priority = (combat.target_priority + 1) % 3;
                const char *prio = (combat.target_priority == 1) ? "Weakest" : (combat.target_priority == 2) ? "Strongest" : "Nearest";
                snprintf(statusMessage, sizeof(statusMessage), "Target priority: %s", prio);
                statusTimer = 1.7f;
                EmitCenterFeedback(&floatingTexts, &particles, TextFormat("Priority: %s", prio),
                    (Color){255, 220, 140, 255}, (Color){240, 190, 100, 220});
            }
            if (IsKeyPressed(KEY_O)) {
                const ObjectiveChainDefinition *activeChain = &kObjectiveChains[objectiveChainIndex];
                if (objectiveStepComplete && !objectiveChainFinished) {
                    objectiveStepIndex++;
                    if (objectiveStepIndex >= activeChain->stepCount) {
                        objectiveStepIndex = activeChain->stepCount - 1;
                        objectiveChainFinished = true;
                        objectiveStepComplete = false;
                        snprintf(statusMessage, sizeof(statusMessage), "%s chain complete! Press O to switch path.", activeChain->name);
                        PlayAgeUpSound();
                        EmitCenterFeedback(&floatingTexts, &particles, TextFormat("%s Complete!", activeChain->name), (Color){255, 235, 150, 255}, (Color){250, 205, 110, 235});
                    } else {
                        objectiveStepComplete = false;
                        snprintf(statusMessage, sizeof(statusMessage), "%s step %d/%d activated.", activeChain->name, objectiveStepIndex + 1, activeChain->stepCount);
                        PlayBuildSound();
                        EmitCenterFeedback(&floatingTexts, &particles, TextFormat("%s Step %d Active", activeChain->name, objectiveStepIndex + 1), (Color){220, 230, 255, 255}, (Color){170, 190, 235, 220});
                    }
                    statusTimer = 2.1f;
                } else {
                    objectiveChainIndex = (objectiveChainIndex + 1) % OBJECTIVE_CHAIN_COUNT;
                    objectiveStepIndex = 0;
                    objectiveStepComplete = false;
                    objectiveChainFinished = false;
                    activeChain = &kObjectiveChains[objectiveChainIndex];
                    snprintf(statusMessage, sizeof(statusMessage), "Objective path: %s (step 1/%d).", activeChain->name, activeChain->stepCount);
                    statusTimer = 1.8f;
                    PlayBuildSound();
                    EmitCenterFeedback(&floatingTexts, &particles, TextFormat("Objective: %s", activeChain->name), (Color){205, 220, 255, 255}, (Color){150, 170, 220, 220});
                }
            }
            if (IsKeyPressed(KEY_V) && frontierDoctrineUnlocked) {
                int localGuardSpecialists = 0;
                for (int i = 0; i < MAX_VILLAGERS; i++) {
                    if (villagers[i].active && villagers[i].specialization == VILLAGER_SPECIALIZATION_GUARD) {
                        localGuardSpecialists++;
                    }
                }
                bool frontierAccordActive = (objectiveChainIndex == 2);
                bool frontierAccordFinalStep = frontierAccordActive && (objectiveStepIndex == 2) && !objectiveChainFinished;
                int doctrineGoodsCost = FRONTIER_DOCTRINE_GOODS_COST_BASE + (logistics >= 4 ? 2 : 0);
                float doctrineStability = FRONTIER_DOCTRINE_STABILITY_BASE;
                if (logistics >= 2) doctrineStability += 0.6f;
                if (frontierAccordFinalStep) doctrineStability += 1.2f;
                doctrineStability += localGuardSpecialists * FRONTIER_DOCTRINE_GUARD_BONUS;
                if (territoryDefenseBonusPct >= 8.0f) doctrineStability += FRONTIER_DOCTRINE_TERRITORY_BONUS;

                if (goods < doctrineGoodsCost) {
                    snprintf(statusMessage, sizeof(statusMessage), "Frontier Doctrine needs %d goods", doctrineGoodsCost);
                    statusTimer = 2.0f;
                } else if (logisticsConnected <= 0 && territoryCoreTiles <= 0) {
                    snprintf(statusMessage, sizeof(statusMessage), "Frontier Doctrine needs connected logistics or core territory");
                    statusTimer = 2.2f;
                } else {
                    goods -= doctrineGoodsCost;
                    stability += doctrineStability;
                    if (stability > 100.0f) stability = 100.0f;

                    int spawnedSupport = 0;
                    if (barracksCount > 0 && (combat.wave_count > 0 || frontierAccordFinalStep)) {
                        for (int by = 0; by < MAP_H && spawnedSupport < 2; by++) {
                            for (int bx = 0; bx < MAP_W && spawnedSupport < 2; bx++) {
                                if (!barracks[bx][by]) continue;
                                SpawnMilitia(&combat, bx, by);
                                spawnedSupport++;
                                if (!(barracksUpgradeLevel >= 2 || commandDrills == 4)) {
                                    break;
                                }
                            }
                        }
                    }
                    eventObjectivePulse += 1;
                    snprintf(statusMessage, sizeof(statusMessage),
                             "Frontier Doctrine: -%d goods, +%.1f stability%s",
                             doctrineGoodsCost, doctrineStability,
                             spawnedSupport > 0 ? ", militia rallied" : "");
                    statusTimer = 2.8f;
                    EmitCenterFeedback(&floatingTexts, &particles, "Frontier Doctrine", (Color){165, 228, 255, 255}, (Color){118, 180, 228, 225});
                }
            }
        }
        
        if (!showAgeUpScreen && currentMenu == MENU_NONE && inBounds && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (IsKeyDown(KEY_LEFT_CONTROL) && combat.rally_active) {
                combat.rally_x = hovered.x;
                combat.rally_y = hovered.y;
                commandClickConsumed = true;
                snprintf(statusMessage, sizeof(statusMessage), "Rally point set (%.0f, %.0f)", hovered.x, hovered.y);
                statusTimer = 1.7f;
                EmitTileFeedback(&floatingTexts, &particles, (int)hovered.x, (int)hovered.y, "Rally Point", (Color){120, 220, 255, 255}, (Color){110, 195, 240, 220}, 8, 1.0f);
            } else if (IsKeyDown(KEY_LEFT_ALT) && combat.defense_active) {
                combat.defense_x = hovered.x;
                combat.defense_y = hovered.y;
                commandClickConsumed = true;
                snprintf(statusMessage, sizeof(statusMessage), "Defense zone center set (%.0f, %.0f)", hovered.x, hovered.y);
                statusTimer = 1.7f;
                EmitTileFeedback(&floatingTexts, &particles, (int)hovered.x, (int)hovered.y, "Defense Center", (Color){170, 245, 170, 255}, (Color){120, 225, 130, 220}, 8, 1.0f);
            }
        }

        if (guidedOnboardingActive) {
            if (guidedOnboardingStep == 0 && currentMenu == MENU_BUILD) guidedOnboardingStep = 1;
            if (guidedOnboardingStep == 1 && buildMode == BUILD_GATHERER) guidedOnboardingStep = 2;
            if (guidedOnboardingStep == 2 && hasGatherer) guidedOnboardingStep = 3;
            if (guidedOnboardingStep == 3 && hutCount > 0) guidedOnboardingStep = 4;
            if (guidedOnboardingStep == 4 && currentAge >= AGE_BRONZE) {
                guidedOnboardingStep = 5;
                guidedOnboardingActive = false;
                snprintf(statusMessage, sizeof(statusMessage), "Guide complete! Contextual hints remain active.");
                statusTimer = 2.0f;
            }
        }

        if (onboardingStep < 1 && hasGatherer) onboardingStep = 1;
        if (onboardingStep < 2 && currentAge >= AGE_BRONZE) onboardingStep = 2;
        if (onboardingStep < 3 && hasMine) onboardingStep = 3;
        if (onboardingStep < 4 && currentAge >= AGE_IRON) onboardingStep = 4;
        if (onboardingStep < 5 && hasWorkshop) onboardingStep = 5;
        if (onboardingStep < 6 && currentAge >= AGE_MEDIEVAL) onboardingStep = 6;
        if (onboardingStep < 7 && hasBarracks && hasMilitia) onboardingStep = 7;

        bool canShowOnboarding = (currentMenu == MENU_NONE && !showAgeUpScreen && !settings.showSettingsMenu && !hasWon);
        if (!onboardingSuppressed && canShowOnboarding) {
            if (guidedOnboardingActive && IsKeyPressed(KEY_J)) {
                guidedOnboardingActive = false;
                snprintf(statusMessage, sizeof(statusMessage), "Guide skipped. Contextual hints still enabled.");
                statusTimer = 1.8f;
            }
            if (IsKeyPressed(KEY_H)) {
                onboardingSuppressed = true;
                snprintf(statusMessage, sizeof(statusMessage), "Hints hidden for this session.");
                statusTimer = 1.8f;
            }
        }

        if (!showAgeUpScreen) {
            UpdateVillagers(villagers, dt, roads);
            UpdateResources(resources, dt);
            UpdateParticles(&particles, dt);
        }

        if (!showAgeUpScreen) {
            if (eventEffectTimer > 0.0f) {
                eventEffectTimer -= dt;
                if (eventEffectTimer <= 0.0f) {
                    eventFoodMult = 1.0f;
                    eventOreMult = 1.0f;
                    eventStabilityDelta = 0.0f;
                    eventEffectTimer = 0.0f;
                }
            }
            tickAccumulator += dt;
            seasonTimer += dt;
            if (seasonTimer >= SEASON_DURATION) {
                seasonTimer -= SEASON_DURATION;
                currentSeason = (currentSeason + 1) % 4;
                const char* seasonNames[] = {"Spring", "Summer", "Fall", "Winter"};
                snprintf(statusMessage, sizeof(statusMessage), "Season changed: %s begins!", seasonNames[currentSeason]);
                statusTimer = 3.0f;
            }
        }
        while (!showAgeUpScreen && tickAccumulator >= 1.0f) {
            tickAccumulator -= 1.0f;
            tickCount++;
            elapsedSeconds++;
            if (eventObjectivePulse > 0 && (tickCount % 2 == 0)) {
                eventObjectivePulse--;
            }
            smelterOutput = 0;
            workshopOutput = 0;
            smelterBlocked = false;
            workshopBlocked = false;
            logisticsConnected = 0;
            logisticsStrained = 0;
            logisticsIsolated = 0;
            logisticsDroppedFood = 0;
            logisticsDroppedOre = 0;
            logisticsDroppedGoods = 0;
            tavernOutput = 0;
            barracksOutput = 0;

            AssignGathererJobs(villagers, gatherers);

            int workingGatherers = CountWorkersAtGatherers(villagers);

            // Base resource generation (modified by difficulty)
            // Note: Difficulty modifier is already applied in production formulas, so skip base generation
            // food += (int)(1 * difficultyModifier);  // Don't apply here - it gets lost due to int casting
            wood += (int)(BASE_WOOD_GENERATION * difficultyModifier);
            if (currentAge >= AGE_BRONZE) {
                stone += (int)(BASE_STONE_GENERATION * difficultyModifier);
            }
            int foodProduction = workingGatherers * GATHERER_FOOD_PRODUCTION + campfireCount * CAMPFIRE_FOOD_BONUS;
            if (logistics == 2) {
                foodProduction = (int)(foodProduction * 1.15f);
            }
            int gatheredConnected = 0;
            int gatheredStrained = 0;
            int gatheredIsolated = 0;
            int gatherersCore = 0;
            int gatherersFrontier = 0;
            int gatherersOutside = 0;
            float gathererLogisticsFactor = ComputeBuildingLogisticsFactor(
                gatherers, campfires, roads, &gatheredConnected, &gatheredStrained, &gatheredIsolated
            );
            float gathererTerritoryFactor = ComputeTerritoryProductionFactor(
                gatherers, campfires, &gatherersCore, &gatherersFrontier, &gatherersOutside
            );
            logisticsConnected += gatheredConnected;
            logisticsStrained += gatheredStrained;
            logisticsIsolated += gatheredIsolated;
            int baselineFoodProduction = foodProduction;
            foodProduction = (int)(foodProduction * gathererLogisticsFactor * gathererTerritoryFactor);
            territoryCoreBuildings = gatherersCore;
            territoryFrontierBuildings = gatherersFrontier;
            territoryOutsideBuildings = gatherersOutside;
            if (baselineFoodProduction > foodProduction) {
                logisticsDroppedFood += (baselineFoodProduction - foodProduction);
            }
            
            // Check for forest bonus - count gatherers working in forest tiles
            float forestBonus = 1.0f;
            float fertileBonus = 1.0f;
            int gatherersInForest = 0;
            int gatherersInFertile = 0;
            for (int i = 0; i < MAX_VILLAGERS; i++) {
                if (villagers[i].active && villagers[i].hasJob) {
                    // Check if villager is near a gatherer building
                    if (gatherers[(int)villagers[i].jobX][(int)villagers[i].jobY]) {
                        // Check if that tile is in a forest
                        if (forests[(int)villagers[i].jobX][(int)villagers[i].jobY]) {
                            gatherersInForest++;
                        }
                        if (fertileLands[(int)villagers[i].jobX][(int)villagers[i].jobY]) {
                            gatherersInFertile++;
                        }
                    }
                }
            }
            if (gatherersInForest > 0) {
                // Apply forest bonus to all food production
                forestBonus = FOREST_FOOD_BONUS;
            }
            if (gatherersInFertile > 0) {
                fertileBonus = FERTILE_LAND_FOOD_BONUS;
            }
            
            if (currentSeason == SEASON_WINTER) {
                foodProduction = (int)(foodProduction * WINTER_FOOD_PENALTY);
            }
            
            // Calculate specialist bonuses
            int noneCount = 0, farmerCount = 0, minerCount = 0, smithCount = 0, guardCount = 0;
            for (int i = 0; i < MAX_VILLAGERS; i++) {
                if (villagers[i].active) {
                    if (villagers[i].specialization == VILLAGER_SPECIALIZATION_FARMER) farmerCount++;
                    else if (villagers[i].specialization == VILLAGER_SPECIALIZATION_MINER) minerCount++;
                    else if (villagers[i].specialization == VILLAGER_SPECIALIZATION_SMITH) smithCount++;
                    else if (villagers[i].specialization == VILLAGER_SPECIALIZATION_GUARD) guardCount++;
                    else noneCount++;
                }
            }
            
            // Farmer bonus: applies multiplier based on research
            if (farmerCount > 0) {
                float foodBonus = FARMER_BONUS_MULTIPLIER;
                if (advancedFarming == 2) foodBonus = FARMER_BONUS_WITH_RESEARCH;
                foodProduction = (int)(foodProduction * foodBonus);
            }
            
            // Apply forest bonus last
            foodProduction = (int)(foodProduction * forestBonus);
            foodProduction = (int)(foodProduction * fertileBonus);
            
            foodProduction = (int)(foodProduction * eventFoodMult);
            if (foodProduction < 0) foodProduction = 0;
            food += foodProduction;
            
            // Emit smoke from active campfires
            if (campfireCount > 0) {
                for (int cy = 0; cy < MAP_H; cy++) {
                    for (int cx = 0; cx < MAP_W; cx++) {
                        if (campfires[cx][cy]) {
                            float worldX = (cx - cy) * (TILE_W * 0.5f);
                            float worldY = (cx + cy) * (TILE_H * 0.5f);
                            EmitParticles(&particles, worldX, worldY, 2, (Color){200, 180, 160, 150}, 0.3f);
                        }
                    }
                }
            }
            
            // Miner bonus: +30% metal production (+40% if metalworking researched)
            int oreProduction = mineCount * 2;
            if (minerCount > 0) {
                float metalBonus = 1.3f;
                if (metalworking == 2) metalBonus = 1.4f;
                oreProduction = (int)(oreProduction * metalBonus);
            }
            oreProduction = (int)(oreProduction * eventOreMult);
            int minesOnOrePatches = 0;
            for (int my = 0; my < MAP_H; my++) {
                for (int mx = 0; mx < MAP_W; mx++) {
                    if (mines[mx][my] && orePatches[mx][my]) {
                        minesOnOrePatches++;
                    }
                }
            }
            oreProduction += minesOnOrePatches;
            int minedConnected = 0;
            int minedStrained = 0;
            int minedIsolated = 0;
            int minesCore = 0;
            int minesFrontier = 0;
            int minesOutside = 0;
            float mineLogisticsFactor = ComputeBuildingLogisticsFactor(
                mines, campfires, roads, &minedConnected, &minedStrained, &minedIsolated
            );
            float mineTerritoryFactor = ComputeTerritoryProductionFactor(
                mines, campfires, &minesCore, &minesFrontier, &minesOutside
            );
            logisticsConnected += minedConnected;
            logisticsStrained += minedStrained;
            logisticsIsolated += minedIsolated;
            int baselineOreProduction = oreProduction;
            oreProduction = (int)(oreProduction * mineLogisticsFactor * mineTerritoryFactor);
            territoryCoreBuildings += minesCore;
            territoryFrontierBuildings += minesFrontier;
            territoryOutsideBuildings += minesOutside;
            if (baselineOreProduction > oreProduction) {
                logisticsDroppedOre += (baselineOreProduction - oreProduction);
            }
            if (oreProduction < 0) oreProduction = 0;
            ore += oreProduction;

            // Smelter production: converts ore + wood into metal
            if (smelterCount > 0) {
                int smeltProduction = smelterCount * smelterUpgradeLevel;
                if (smithCount > 0) {
                    smeltProduction += smithCount / 3;
                }
                if (logistics == 2) {
                    smeltProduction += smelterCount / 2;
                }
                if (logistics == 4) {
                    smeltProduction += smelterCount / 2;
                }
                if (ore >= smeltProduction && wood >= smeltProduction) {
                    ore -= smeltProduction;
                    wood -= smeltProduction;
                    int metalPerBatch = 2 + smelterUpgradeLevel;
                    metal += smeltProduction * metalPerBatch;
                    smelterOutput = smeltProduction * metalPerBatch;
                    
                    // Emit sparks from active smelters
                    for (int sy = 0; sy < MAP_H; sy++) {
                        for (int sx = 0; sx < MAP_W; sx++) {
                            if (smelters[sx][sy]) {
                                float worldX = (sx - sy) * (TILE_W * 0.5f);
                                float worldY = (sx + sy) * (TILE_H * 0.5f);
                                EmitParticles(&particles, worldX, worldY, 3, (Color){255, 150, 50, 200}, 0.5f);
                            }
                        }
                    }
                } else {
                    smelterBlocked = true;
                }
            }

            // Workshop production: consumes metal to create goods
            if (currentAge >= AGE_IRON) {
                if (workshopCount > 0) {
                    int workshopCycles = workshopCount * workshopUpgradeLevel;
                    int workshopDemand = workshopCycles * 2;
                    if (metal >= workshopDemand) {
                        metal -= workshopDemand;
                        int producedGoods = workshopCycles;
                        if (smithCount > 0) producedGoods += smithCount / 4;
                        if (workshopUpgradeLevel >= 2) producedGoods += workshopCount / 2;
                        if (workshopUpgradeLevel >= 3) producedGoods += workshopCount;
                        if (logistics == 2) producedGoods += workshopCount / 2;
                        if (logistics == 4) producedGoods += workshopCount;
                        int workshopConnected = 0;
                        int workshopStrained = 0;
                        int workshopIsolated = 0;
                        int workshopsCore = 0;
                        int workshopsFrontier = 0;
                        int workshopsOutside = 0;
                        float workshopLogisticsFactor = ComputeBuildingLogisticsFactor(
                            workshops, campfires, roads, &workshopConnected, &workshopStrained, &workshopIsolated
                        );
                        float workshopTerritoryFactor = ComputeTerritoryProductionFactor(
                            workshops, campfires, &workshopsCore, &workshopsFrontier, &workshopsOutside
                        );
                        logisticsConnected += workshopConnected;
                        logisticsStrained += workshopStrained;
                        logisticsIsolated += workshopIsolated;
                        int baselineGoodsProduction = producedGoods;
                        producedGoods = (int)(producedGoods * workshopLogisticsFactor * workshopTerritoryFactor);
                        territoryCoreBuildings += workshopsCore;
                        territoryFrontierBuildings += workshopsFrontier;
                        territoryOutsideBuildings += workshopsOutside;
                        if (baselineGoodsProduction > producedGoods) {
                            logisticsDroppedGoods += (baselineGoodsProduction - producedGoods);
                        }
                        goods += producedGoods;
                        workshopOutput = producedGoods;
                    } else {
                        workshopBlocked = true;
                    }
                }
            }
            if (logisticsIsolated > 0 && tickCount % 8 == 0) {
                snprintf(statusMessage, sizeof(statusMessage), "Logistics strain: %d isolated routes. Build campfires/roads.", logisticsIsolated);
                statusTimer = 2.2f;
            } else if (logisticsStrained > 0 && tickCount % 12 == 0) {
                snprintf(statusMessage, sizeof(statusMessage), "Logistics slow: %d strained routes reducing throughput.", logisticsStrained);
                statusTimer = 1.8f;
            } else if (territoryOutsideBuildings > 0 && tickCount % 11 == 0) {
                snprintf(statusMessage, sizeof(statusMessage), "Territory thin: %d producers outside influence are less efficient.", territoryOutsideBuildings);
                statusTimer = 1.8f;
            }

            // Tavern service: consumes food to produce stability and small goods
            if (tavernCount > 0 && food >= tavernCount * TAVERN_SERVICE_FOOD_COST) {
                food -= tavernCount * TAVERN_SERVICE_FOOD_COST;
                tavernOutput = tavernCount;
                float tavernStabilityGain = (tavernUpgradeLevel >= 2) ? TAVERN_STABILITY_GAIN_T2 : TAVERN_STABILITY_GAIN_T1;
                stability += tavernCount * tavernStabilityGain;
                if (tickCount % 3 == 0) {
                    goods += tavernCount / 2;
                }
                if (tavernUpgradeLevel >= 2 && tickCount % 2 == 0) {
                    goods += tavernCount / 2;
                }
            }
              
            // Barracks militia training (Medieval Age or later, 1 militia per 5 ticks per barracks)
            if (currentAge >= AGE_MEDIEVAL && barracksCount > 0) {
                int barracksInterval = (barracksUpgradeLevel >= 2) ? 4 : 5;
                if (tickCount % barracksInterval == 0) {
                    for (int by = 0; by < MAP_H; by++) {
                        for (int bx = 0; bx < MAP_W; bx++) {
                            if (barracks[bx][by]) {
                                SpawnMilitia(&combat, bx, by);
                                barracksOutput++;
                                if (barracksUpgradeLevel >= 2 && tickCount % (barracksInterval * 2) == 0) {
                                    SpawnMilitia(&combat, bx, by);
                                    barracksOutput++;
                                }
                                if (commandDrills == 4) {
                                    SpawnMilitia(&combat, bx, by);
                                    barracksOutput++;
                                }
                            }
                        }
                    }
                }
            }
            // Research progress: costs metal per 10 seconds
            if (advancedFarming == 1) {
                farmingResearch += 10.0f;  // 10 points per tick = 100% in 10 seconds
                if (!farmingMidNotified && farmingResearch >= 50.0f) {
                    farmingMidNotified = true;
                    snprintf(statusMessage, sizeof(statusMessage), "Advanced Farming research 50%%");
                    statusTimer = 1.8f;
                    EmitCenterFeedback(&floatingTexts, &particles, "Farming 50%", (Color){255, 230, 150, 255}, (Color){230, 190, 110, 210});
                }
                if (farmingResearch >= 100.0f) {
                    advancedFarming = 2;
                    PlayAgeUpSound();
                    EmitCenterFeedback(&floatingTexts, &particles, "Research Complete: Farming", (Color){145, 245, 145, 255}, (Color){120, 220, 120, 230});
                    snprintf(statusMessage, sizeof(statusMessage), "Advanced Farming complete! +20% food prod");
                    statusTimer = 3.0f;
                }
            }
            if (metalworking == 1) {
                metalResearch += 10.0f;
                if (!metalMidNotified && metalResearch >= 50.0f) {
                    metalMidNotified = true;
                    snprintf(statusMessage, sizeof(statusMessage), "Metalworking research 50%%");
                    statusTimer = 1.8f;
                    EmitCenterFeedback(&floatingTexts, &particles, "Metalworking 50%", (Color){255, 230, 150, 255}, (Color){230, 190, 110, 210});
                }
                if (metalResearch >= 100.0f) {
                    metalworking = 2;
                    PlayAgeUpSound();
                    EmitCenterFeedback(&floatingTexts, &particles, "Research Complete: Metalworking", (Color){145, 245, 145, 255}, (Color){120, 220, 120, 230});
                    snprintf(statusMessage, sizeof(statusMessage), "Metalworking complete! +30% metal prod");
                    statusTimer = 3.0f;
                }
            }
            if (defense == 1) {
                defenseResearch += 10.0f;
                if (!defenseMidNotified && defenseResearch >= 50.0f) {
                    defenseMidNotified = true;
                    snprintf(statusMessage, sizeof(statusMessage), "Defense research 50%%");
                    statusTimer = 1.8f;
                    EmitCenterFeedback(&floatingTexts, &particles, "Defense 50%", (Color){255, 230, 150, 255}, (Color){230, 190, 110, 210});
                }
                if (defenseResearch >= 100.0f) {
                    defense = 2;
                    PlayAgeUpSound();
                    EmitCenterFeedback(&floatingTexts, &particles, "Research Complete: Defense", (Color){145, 245, 145, 255}, (Color){120, 220, 120, 230});
                    snprintf(statusMessage, sizeof(statusMessage), "Defense complete! Barracks stronger");
                    statusTimer = 3.0f;
                }
            }
            if (logistics == 1) {
                logisticsResearch += 10.0f;
                if (!logisticsMidNotified && logisticsResearch >= 50.0f) {
                    logisticsMidNotified = true;
                    snprintf(statusMessage, sizeof(statusMessage), "Logistics research 50%%");
                    statusTimer = 1.8f;
                    EmitCenterFeedback(&floatingTexts, &particles, "Logistics 50%", (Color){255, 230, 150, 255}, (Color){230, 190, 110, 210});
                }
                if (logisticsResearch >= 100.0f) {
                    logistics = 2;
                    logisticsResearch = 0.0f;
                    PlayAgeUpSound();
                    EmitCenterFeedback(&floatingTexts, &particles, "Research Complete: Logistics", (Color){145, 245, 145, 255}, (Color){120, 220, 120, 230});
                    snprintf(statusMessage, sizeof(statusMessage), "Logistics complete! +economy throughput");
                    statusTimer = 3.0f;
                }
            }
            if (logistics == 3) {
                logisticsResearch += 10.0f;
                if (!logisticsMidNotified && logisticsResearch >= 50.0f) {
                    logisticsMidNotified = true;
                    snprintf(statusMessage, sizeof(statusMessage), "Trade Network research 50%%");
                    statusTimer = 1.8f;
                    EmitCenterFeedback(&floatingTexts, &particles, "Trade Network 50%", (Color){255, 230, 150, 255}, (Color){230, 190, 110, 210});
                }
                if (logisticsResearch >= 100.0f) {
                    logistics = 4;
                    PlayAgeUpSound();
                    EmitCenterFeedback(&floatingTexts, &particles, "Research Complete: Trade Network", (Color){145, 245, 145, 255}, (Color){120, 220, 120, 230});
                    snprintf(statusMessage, sizeof(statusMessage), "Trade Network complete! +goods output");
                    statusTimer = 3.0f;
                }
            }
            if (commandDrills == 1) {
                commandResearch += 10.0f;
                if (!commandMidNotified && commandResearch >= 50.0f) {
                    commandMidNotified = true;
                    snprintf(statusMessage, sizeof(statusMessage), "Command Drills research 50%%");
                    statusTimer = 1.8f;
                    EmitCenterFeedback(&floatingTexts, &particles, "Command Drills 50%", (Color){255, 230, 150, 255}, (Color){230, 190, 110, 210});
                }
                if (commandResearch >= 100.0f) {
                    commandDrills = 2;
                    commandResearch = 0.0f;
                    PlayAgeUpSound();
                    EmitCenterFeedback(&floatingTexts, &particles, "Research Complete: Command Drills", (Color){145, 245, 145, 255}, (Color){120, 220, 120, 230});
                    snprintf(statusMessage, sizeof(statusMessage), "Command Drills complete! Better militia readiness");
                    statusTimer = 3.0f;
                }
            }
            if (commandDrills == 3) {
                commandResearch += 10.0f;
                if (!commandMidNotified && commandResearch >= 50.0f) {
                    commandMidNotified = true;
                    snprintf(statusMessage, sizeof(statusMessage), "Elite Command research 50%%");
                    statusTimer = 1.8f;
                    EmitCenterFeedback(&floatingTexts, &particles, "Elite Command 50%", (Color){255, 230, 150, 255}, (Color){230, 190, 110, 210});
                }
                if (commandResearch >= 100.0f) {
                    commandDrills = 4;
                    PlayAgeUpSound();
                    EmitCenterFeedback(&floatingTexts, &particles, "Research Complete: Elite Command", (Color){145, 245, 145, 255}, (Color){120, 220, 120, 230});
                    snprintf(statusMessage, sizeof(statusMessage), "Elite Command complete! Militia damage improved");
                    statusTimer = 3.0f;
                }
            }

            float ageFoodMult = GetAgeFoodConsumptionMultiplier(currentAge);
            float ageBuildingMult = GetAgeBuildingUpkeepMultiplier(currentAge);
            float baseBuildingUpkeep = (hutCount * BUILDING_UPKEEP_HUT + gathererCount * BUILDING_UPKEEP_GATHERER) * ageBuildingMult;
            float industryFoodOverhead = 0.0f;
            if (currentAge >= AGE_IRON) {
                industryFoodOverhead += smelterCount * SMELTER_FOOD_OVERHEAD;
                industryFoodOverhead += workshopCount * WORKSHOP_FOOD_OVERHEAD;
            }
            if (currentAge >= AGE_MEDIEVAL) {
                industryFoodOverhead += barracksCount * BARRACKS_FOOD_OVERHEAD;
            }
            float militiaFoodOverhead = 0.0f;
            if (currentAge >= AGE_MEDIEVAL && combat.militia_count > 0) {
                float militiaOverheadMult = 1.0f;
                if (commandDrills >= 2) militiaOverheadMult = MILITIA_FOOD_OVERHEAD_DRILLS;
                if (commandDrills >= 4) militiaOverheadMult = MILITIA_FOOD_OVERHEAD_ELITE;
                militiaFoodOverhead = combat.militia_count * MILITIA_FOOD_OVERHEAD * militiaOverheadMult;
            }
            int upkeep = (int)ceilf(baseBuildingUpkeep + industryFoodOverhead + militiaFoodOverhead);
            food -= upkeep;
            if (food < 0) food = 0;

            if (food > storageCap) food = storageCap;
            if (wood > storageCap) wood = storageCap;
            if (stone > storageCap) stone = storageCap;
            if (metal > storageCap) metal = storageCap;
            if (ore > storageCap) ore = storageCap;
            if (goods > storageCap) goods = storageCap;

            int villagerCount = 0;
            for (int i = 0; i < MAX_VILLAGERS; i++) {
                if (villagers[i].active) {
                    villagerCount++;
                }
            }

            emergencyFoodPolicy = (villagerCount > 0 && food < villagerCount);
            ApplyVillagerWorkPolicy(villagers, workPolicy, emergencyFoodPolicy);

            // Check for starvation: if food is less than population, we can't fully feed everyone
            if (villagerCount > 0 && food < villagerCount) {
                isStarving = true;
            } else {
                isStarving = false;
            }

            // Calculate settlement stability (happiness)
            float targetStability = 50.0f;
            
            // Food satisfaction: happy if we have at least 2 food per villager
            if (villagerCount > 0) {
                float foodPerVillager = (float)food / villagerCount;
                if (foodPerVillager >= FOOD_SATISFACTION_GOOD) {
                    targetStability += FOOD_SATISFACTION_GOOD_BONUS;
                } else if (foodPerVillager >= FOOD_SATISFACTION_OK) {
                    targetStability += FOOD_SATISFACTION_OK_BONUS;
                } else if (foodPerVillager > 0.0f) {
                    targetStability -= FOOD_SATISFACTION_LOW_PENALTY;
                } else {
                    targetStability -= FOOD_SATISFACTION_ZERO_PENALTY;
                }
            }
            
            // Housing efficiency: happy if not overcrowded
            if (hutCount > 0) {
                float crowding = (float)villagerCount / population;
                if (crowding < CROWDING_HAPPINESS_THRESHOLD) {
                    targetStability += CROWDING_BONUS;
                } else if (crowding >= 1.0f) {
                    targetStability -= CROWDING_OVERCAP_PENALTY;
                }
            }
            
            // Employment: happy if a reasonable % of villagers are working
            if (villagerCount > 0) {
                float employment = (float)workingGatherers / villagerCount;
                if (employment > EMPLOYMENT_GOOD_THRESHOLD) {
                    targetStability += EMPLOYMENT_GOOD_BONUS;
                }
            }

            if (workshopCount > 0 && currentAge >= AGE_IRON) {
                targetStability += workshopCount * WORKSHOP_STABILITY_BONUS;
            }
            
            // Tavern feasts: consume extra food for stronger stability gains
            if (tavernCount > 0 && food >= tavernCount * TAVERN_FEAST_FOOD_COST) {
                food -= tavernCount * TAVERN_FEAST_FOOD_COST;
                float feastBonus = (tavernUpgradeLevel >= 2) ? TAVERN_FEAST_STABILITY_T2 : TAVERN_FEAST_STABILITY_T1;
                targetStability += tavernCount * feastBonus;
            }
            
            // Guard bonus: +stability from dedicated defenders
            if (guardCount > 0) {
                targetStability += guardCount * GUARD_STABILITY_BONUS;
            }

            if (currentAge >= AGE_IRON) {
                float industryStabilityLoad = 0.0f;
                if (smelterCount > 0 || workshopCount > 0) {
                    float baseLoad = (currentAge >= AGE_MEDIEVAL) ? INDUSTRY_STABILITY_LOAD_MEDIEVAL : INDUSTRY_STABILITY_LOAD_IRON;
                    float loadMult = 1.0f;
                    if (logistics >= 2) loadMult = INDUSTRY_STABILITY_LOAD_LOGISTICS_I;
                    if (logistics >= 4) loadMult = INDUSTRY_STABILITY_LOAD_LOGISTICS_II;
                    industryStabilityLoad = (smelterCount + workshopCount) * baseLoad * loadMult;
                }
                targetStability -= industryStabilityLoad;
            }

            if (goods > 0 && monumentCount > 0 && currentAge >= AGE_IRON) {
                int ritualUse = monumentCount * 2;
                if (goods >= ritualUse) {
                    goods -= ritualUse;
                    monumentProgress += ritualUse;
                    if (monumentProgress >= 100 && !hasCoronation) {
                        hasCoronation = true;
                        hasWon = true;
                        snprintf(statusMessage, sizeof(statusMessage), "Coronation complete! Your kingdom enters a golden age.");
                        statusTimer = 4.0f;
                    }
                }
            }
            if (!objectiveChainFinished && !objectiveStepComplete) {
                const ObjectiveChainDefinition *activeChain = &kObjectiveChains[objectiveChainIndex];
                const ObjectiveChainStep *activeStep = &activeChain->steps[objectiveStepIndex];
                int progressValue = GetObjectiveMetricValue(activeStep->metric, goods, stability, metal, &combat);
                if (progressValue >= activeStep->target) {
                    objectiveStepComplete = true;
                    goods += activeStep->rewardGoods;
                    metal += activeStep->rewardMetal;
                    stability += activeStep->rewardStability;
                    snprintf(statusMessage, sizeof(statusMessage), "Step done! +%d goods +%d metal +%.0f stability (O)", activeStep->rewardGoods, activeStep->rewardMetal, activeStep->rewardStability);
                    statusTimer = 3.0f;
                    PlayBuildSound();
                    EmitCenterFeedback(&floatingTexts, &particles, "Objective Step Complete!", (Color){255, 230, 140, 255}, (Color){240, 200, 100, 230});
                    if (objectiveChainIndex == 2 && objectiveStepIndex == 0 && !frontierDoctrineUnlocked) {
                        frontierDoctrineUnlocked = true;
                        eventObjectivePulse += 2;
                        snprintf(statusMessage, sizeof(statusMessage), "Frontier Accord unlocked: [V] Frontier Doctrine now available.");
                        statusTimer = 3.0f;
                        EmitCenterFeedback(&floatingTexts, &particles, "Frontier Doctrine Ready", (Color){168, 226, 255, 255}, (Color){120, 178, 225, 225});
                    } else if (objectiveChainIndex == 2) {
                        eventObjectivePulse += 1;
                    }
                }
            }
            
            // Winter penalty: harder times when snow falls
            if (currentSeason == SEASON_WINTER) {
                targetStability -= WINTER_STABILITY_HIT;
            }
            targetStability += eventStabilityDelta;
            
            // Clamp to 0-100 and smooth transitions
            if (targetStability > 100.0f) targetStability = 100.0f;
            if (targetStability < 0.0f) targetStability = 0.0f;
            
            // Gradually move toward target (smooth transitions)
            float stabilityChange = (targetStability - stability) * STABILITY_SMOOTHING_RATE;
            stability += stabilityChange;

            // Check if we can advance to the next age based on tech requirements.
            int foodPerSecond = 1 + (workingGatherers * 3) + campfireCount;
            if (currentAge == AGE_STONE) {
                canAdvance = (villagerCount >= 15 && foodPerSecond >= 10);
            } else if (currentAge == AGE_BRONZE) {
                canAdvance = (villagerCount >= 24 && metal >= 30 && stability >= 65.0f);
            } else if (currentAge == AGE_IRON) {
                canAdvance = (villagerCount >= 36 && stability >= 80.0f && workshopCount >= 1);
            } else {
                canAdvance = false;
            }

            for (int i = 0; i < BALANCE_SCENARIO_COUNT; i++) {
                if (scenarioResults[i].evaluated) continue;
                const BalanceScenarioDef *scenario = &kBalanceScenarios[i];
                if (elapsedSeconds >= scenario->checkpointSec) {
                    int passedMetrics = CountScenarioMetricsMet(scenario, villagerCount, food, gathererCount, stability, currentAge);
                    int totalMetrics = 5;
                    scenarioResults[i].evaluated = true;
                    scenarioResults[i].passedMetrics = passedMetrics;
                    scenarioResults[i].totalMetrics = totalMetrics;
                    scenarioResults[i].passed = passedMetrics >= 4;
                    activeScenarioIndex = i;
                    snprintf(statusMessage, sizeof(statusMessage),
                             "Balance %s checkpoint: %s (%d/%d)",
                             scenario->name,
                             scenarioResults[i].passed ? "PASS" : "CHECK",
                             passedMetrics, totalMetrics);
                    statusTimer = 3.0f;
                }
            }

            // Check victory condition: reached Iron Age with thriving settlement
            if (!hasWon && currentAge == AGE_IRON && villagerCount >= 36 && stability >= 80.0f && workshopCount >= 1) {
                hasWon = true;
                snprintf(statusMessage, sizeof(statusMessage), "Your settlement has flourished into a grand civilization!");
                statusTimer = 5.0f;
            }
            
            // Check Medieval Age victory
            if (!hasWon && currentAge == AGE_MEDIEVAL && villagerCount >= 60 && stability >= 90.0f && barracksCount >= 2) {
                hasWon = true;
                snprintf(statusMessage, sizeof(statusMessage), "Your medieval empire stands supreme!");
                statusTimer = 5.0f;
            }
            if (hasWon && !rewardedVictory) {
                char lpMsg[96] = "";
                metaProgress.runsWon++;
                AddLegacyPoints(&metaProgress, 5, "Victory achieved", lpMsg, sizeof(lpMsg));
                rewardedVictory = true;
                SaveMetaProgress(&metaProgress);
                snprintf(statusMessage, sizeof(statusMessage), "%s", lpMsg);
                statusTimer = 3.5f;
            }

            if (food > 0 && villagerCount < population) {
                int hutIndex = FindAvailableHut(huts, villagers);
                if (hutIndex >= 0) {
                    int homeX = hutIndex % MAP_W;
                    int homeY = hutIndex / MAP_W;
                    SpawnVillager(villagers, homeX, homeY);
                    snprintf(statusMessage, sizeof(statusMessage), "A villager joined your settlement.");
                    statusTimer = 2.0f;
                }
            }

            for (int i = 0; i < MAX_VILLAGERS && food > 0; i++) {
                if (villagers[i].active) {
                    // Difficulty modifies consumption: easier = less, harder = more
                    food -= (int)((VILLAGER_FOOD_CONSUMPTION * ageFoodMult) / difficultyModifier);
                }
            }

            if (food <= 0) {
                food = 0;
            }

            // Stability penalties: when stability is very low, production suffers
            if (stability < LOW_STABILITY_CRITICAL) {
                wood = (int)(wood * LOW_STABILITY_WOOD_METAL_MULT);
                metal = (int)(metal * LOW_STABILITY_WOOD_METAL_MULT);
            } else if (stability < LOW_STABILITY_WARNING) {
                wood = (int)(wood * LOW_STABILITY_WOOD_MULT);
            }
            
            // Event processing: random events occur periodically
            eventTimer += dt;
            if (eventTimer >= EVENT_CHECK_INTERVAL && villagerCount > 0) {
                eventTimer = 0.0f;
                int eventRoll = GetRandomValue(0, 99);
                GameEvent event = EVENT_NONE;
                int foodPressure = 0;
                if (food < villagerCount * 3) {
                    foodPressure = 2;
                } else if (food < villagerCount * 6) {
                    foodPressure = 1;
                }
                int combatScore = combat.militia_count + barracksCount * 2 + (defense >= 2 ? 3 : (defense == 1 ? 1 : 0));
                if (territoryDefenseBonusPct >= 8.0f) {
                    combatScore += 2;
                }
                bool combatReady = combatScore >= 8;
                bool combatWeak = currentAge >= AGE_IRON && combatScore <= 3;
                bool logisticsStrong = logisticsConnected >= logisticsIsolated + 2;
                bool economyStable = stability >= 62.0f && food >= villagerCount * 4;
                bool objectiveMomentum = eventObjectivePulse > 0;
                
                if (eventRoll < 14) {
                    event = EVENT_TREASURE_FOUND;
                    int treasureResource = GetRandomValue(0, 3);
                    if (foodPressure >= 1) {
                        int relief = GetRandomValue(28, 44);
                        food += relief;
                        snprintf(statusMessage, sizeof(statusMessage), "Forager cache found: +%d food to ease shortages", relief);
                        EmitCenterFeedback(&floatingTexts, &particles, "Relief Supplies", (Color){150, 238, 150, 255}, (Color){120, 210, 120, 230});
                    } else if (treasureResource == 0) {
                        wood += 40;
                        stone += 20;
                        snprintf(statusMessage, sizeof(statusMessage), "Ruins salvaged: +40 wood, +20 stone");
                        EmitCenterFeedback(&floatingTexts, &particles, "Ruins Salvaged", (Color){255, 222, 140, 255}, (Color){230, 190, 110, 220});
                    } else if (treasureResource == 1) {
                        metal += 18;
                        stability -= 2.0f;
                        snprintf(statusMessage, sizeof(statusMessage), "Hazardous dig paid off: +18 metal, -2 stability");
                        EmitCenterFeedback(&floatingTexts, &particles, "Risky Excavation", (Color){255, 210, 120, 255}, (Color){235, 170, 90, 220});
                    } else if (treasureResource == 2) {
                        goods += 8;
                        food += 14;
                        snprintf(statusMessage, sizeof(statusMessage), "Merchant relic haul: +8 goods, +14 food");
                        EmitCenterFeedback(&floatingTexts, &particles, "Trade Windfall", (Color){150, 220, 255, 255}, (Color){120, 185, 230, 220});
                    } else {
                        int mixedGain = GetRandomValue(20, 30);
                        wood += mixedGain;
                        stone += mixedGain;
                        snprintf(statusMessage, sizeof(statusMessage), "Buried stores recovered: +%d wood, +%d stone", mixedGain, mixedGain);
                        EmitCenterFeedback(&floatingTexts, &particles, "Stockpile Recovered", (Color){210, 230, 170, 255}, (Color){170, 210, 130, 220});
                    }
                    statusTimer = 3.0f;
                } else if (eventRoll < 26 && currentSeason != SEASON_SPRING) {
                    event = EVENT_CROP_FAILURE;
                    if (goods >= 8 && currentAge >= AGE_IRON) {
                        goods -= 8;
                        eventFoodMult = 0.82f;
                        eventEffectTimer = 16.0f;
                        eventStabilityDelta = 1.5f;
                        snprintf(statusMessage, sizeof(statusMessage), "Blight hits crops: emergency imports (-8 goods), losses softened");
                        EmitCenterFeedback(&floatingTexts, &particles, "Emergency Imports", (Color){255, 216, 128, 255}, (Color){230, 175, 90, 220});
                    } else if (advancedFarming >= 2) {
                        eventFoodMult = 0.72f;
                        eventEffectTimer = 16.0f;
                        snprintf(statusMessage, sizeof(statusMessage), "Crop blight contained by agronomy: food reduced briefly");
                        EmitCenterFeedback(&floatingTexts, &particles, "Blight Contained", (Color){248, 194, 120, 255}, (Color){210, 155, 90, 220});
                    } else {
                        eventFoodMult = foodPressure >= 1 ? 0.62f : 0.55f;
                        eventEffectTimer = 20.0f;
                        eventStabilityDelta = -2.5f;
                        snprintf(statusMessage, sizeof(statusMessage), "Crop failure! Food output reduced this season");
                        EmitCenterFeedback(&floatingTexts, &particles, "Crop Failure", (Color){250, 170, 120, 255}, (Color){215, 125, 85, 220});
                    }
                    statusTimer = 3.0f;
                } else if (eventRoll < 38) {
                    event = EVENT_ABUNDANCE;
                    eventFoodMult = logisticsStrong ? 1.45f : 1.28f;
                    eventOreMult = logisticsStrong ? 1.32f : 1.18f;
                    eventEffectTimer = 20.0f;
                    if (logisticsStrong) {
                        eventStabilityDelta = 2.0f;
                        snprintf(statusMessage, sizeof(statusMessage), "Trade surge! Connected routes amplify output");
                        EmitCenterFeedback(&floatingTexts, &particles, "Trade Surge", (Color){145, 240, 170, 255}, (Color){105, 210, 140, 220});
                    } else {
                        snprintf(statusMessage, sizeof(statusMessage), "Season of abundance! Output boosted");
                        EmitCenterFeedback(&floatingTexts, &particles, "Abundance", (Color){165, 230, 150, 255}, (Color){130, 200, 120, 220});
                    }
                    statusTimer = 3.0f;
                } else if (eventRoll < 50 && villagerCount < population * 0.95f) {
                    event = EVENT_MIGRATION;
                    int arrivals = economyStable ? 3 : 2;
                    if (foodPressure >= 2 || stability < 45.0f) {
                        arrivals = 1;
                    }
                    int joined = 0;
                    for (int i = 0; i < arrivals && villagerCount < population; i++) {
                        int hutIndex = FindAvailableHut(huts, villagers);
                        if (hutIndex >= 0) {
                            int homeX = hutIndex % MAP_W;
                            int homeY = hutIndex / MAP_W;
                            SpawnVillager(villagers, homeX, homeY);
                            joined++;
                        }
                    }
                    if (joined > 0 && (foodPressure >= 2 || stability < 45.0f)) {
                        int supportCost = ComputeSafeLoss(food, 8, 16, 0.12f);
                        food -= supportCost;
                        stability -= 1.5f;
                        snprintf(statusMessage, sizeof(statusMessage), "Refugees sheltered: +%d villagers, -%d food support", joined, supportCost);
                        EmitCenterFeedback(&floatingTexts, &particles, "Shelter Strain", (Color){255, 205, 145, 255}, (Color){225, 165, 110, 220});
                    } else if (joined > 0) {
                        stability += 2.0f;
                        snprintf(statusMessage, sizeof(statusMessage), "Skilled migrants arrived! +%d villagers, +2 stability", joined);
                        EmitCenterFeedback(&floatingTexts, &particles, "New Settlers", (Color){170, 236, 175, 255}, (Color){125, 205, 135, 220});
                    } else {
                        snprintf(statusMessage, sizeof(statusMessage), "Migrants passed through: no spare housing available");
                    }
                    statusTimer = 3.0f;
                } else if (eventRoll < 62) {
                    event = EVENT_BANDIT_RAID;
                    if (combatReady) {
                        int recoveredWood = GetRandomValue(10, 18);
                        int recoveredMetal = GetRandomValue(4, 10);
                        wood += recoveredWood;
                        metal += recoveredMetal;
                        stability += 3.0f;
                        snprintf(statusMessage, sizeof(statusMessage), "Bandits repelled! +%d wood, +%d metal", recoveredWood, recoveredMetal);
                        EmitCenterFeedback(&floatingTexts, &particles, "Raid Repelled", (Color){150, 230, 255, 255}, (Color){110, 190, 220, 220});
                    } else {
                        int woodLoss = ComputeSafeLoss(wood, combatWeak ? 16 : 10, combatWeak ? 32 : 22, combatWeak ? 0.32f : 0.20f);
                        int metalLoss = ComputeSafeLoss(metal, combatWeak ? 7 : 4, combatWeak ? 16 : 10, combatWeak ? 0.35f : 0.22f);
                        wood -= woodLoss;
                        metal -= metalLoss;
                        stability -= combatWeak ? 7.0f : 4.5f;
                        snprintf(statusMessage, sizeof(statusMessage), "Bandit raid! -%d wood, -%d metal", woodLoss, metalLoss);
                        EmitCenterFeedback(&floatingTexts, &particles, "Raid Losses", (Color){255, 165, 155, 255}, (Color){220, 120, 120, 220});
                    }
                    statusTimer = 3.0f;
                } else if (eventRoll < 73) {
                    event = EVENT_PLAGUE;
                    if (economyStable && tavernCount > 0) {
                        eventFoodMult = 0.92f;
                        eventOreMult = 0.90f;
                        eventStabilityDelta = -2.0f;
                        eventEffectTimer = 12.0f;
                        snprintf(statusMessage, sizeof(statusMessage), "Illness contained by care networks. Minor slowdown");
                        EmitCenterFeedback(&floatingTexts, &particles, "Illness Contained", (Color){185, 220, 255, 255}, (Color){130, 170, 220, 220});
                    } else {
                        eventFoodMult = (stability < 45.0f) ? 0.78f : 0.85f;
                        eventOreMult = (stability < 45.0f) ? 0.74f : 0.80f;
                        eventStabilityDelta = (stability < 45.0f) ? -7.0f : -5.5f;
                        eventEffectTimer = 16.0f;
                        snprintf(statusMessage, sizeof(statusMessage), "Illness spreads! Workforce efficiency drops");
                        EmitCenterFeedback(&floatingTexts, &particles, "Workforce Sick", (Color){220, 190, 255, 255}, (Color){165, 135, 210, 220});
                    }
                    statusTimer = 3.0f;
                } else if (eventRoll < 84) {
                    event = EVENT_FIRE;
                    int fireType = GetRandomValue(0, 3);
                    bool handledFire = false;
                    if (fireType == 0 && workshopCount > 1) {
                        for (int y = 0; y < MAP_H; y++) {
                            for (int x = 0; x < MAP_W; x++) {
                                if (workshops[x][y]) {
                                    workshops[x][y] = false;
                                    snprintf(statusMessage, sizeof(statusMessage), "Workshop fire! One workshop destroyed");
                                    statusTimer = 3.0f;
                                    handledFire = true;
                                    y = MAP_H;
                                    break;
                                }
                            }
                        }
                    } else if (fireType == 1 && smelterCount > 1) {
                        for (int y = 0; y < MAP_H; y++) {
                            for (int x = 0; x < MAP_W; x++) {
                                if (smelters[x][y]) {
                                    smelters[x][y] = false;
                                    snprintf(statusMessage, sizeof(statusMessage), "Smelter fire! One smelter destroyed");
                                    statusTimer = 3.0f;
                                    handledFire = true;
                                    y = MAP_H;
                                    break;
                                }
                            }
                        }
                    }
                    if (!handledFire) {
                        int fireWoodLoss = ComputeSafeLoss(wood, 8, 18, logisticsStrong ? 0.12f : 0.20f);
                        wood -= fireWoodLoss;
                        if (logisticsStrong) {
                            stability += 1.0f;
                            snprintf(statusMessage, sizeof(statusMessage), "Fire contained quickly! -%d wood", fireWoodLoss);
                            EmitCenterFeedback(&floatingTexts, &particles, "Fire Contained", (Color){255, 220, 145, 255}, (Color){230, 180, 110, 220});
                        } else {
                            int stoneLoss = ComputeSafeLoss(stone, 4, 10, 0.15f);
                            stone -= stoneLoss;
                            snprintf(statusMessage, sizeof(statusMessage), "Accidental fire! -%d wood, -%d stone", fireWoodLoss, stoneLoss);
                            EmitCenterFeedback(&floatingTexts, &particles, "Fire Damage", (Color){255, 175, 145, 255}, (Color){220, 130, 95, 220});
                        }
                        statusTimer = 3.0f;
                    } else {
                        EmitCenterFeedback(&floatingTexts, &particles, "Major Fire", (Color){255, 165, 135, 255}, (Color){225, 120, 95, 220});
                    }
                } else if (eventRoll < 88 && logisticsIsolated >= 2 && logistics < 2) {
                    event = EVENT_LOGISTICS_STRIKE;
                    int struckGoods = ComputeSafeLoss(goods, 2, 6, 0.35f);
                    int struckFood = ComputeSafeLoss(food, 6, 14, 0.16f);
                    goods -= struckGoods;
                    food -= struckFood;
                    eventFoodMult = 0.90f;
                    eventEffectTimer = 10.0f;
                    eventStabilityDelta = -2.0f;
                    snprintf(statusMessage, sizeof(statusMessage),
                             "Supply strike hits isolated depots: -%d goods, -%d food", struckGoods, struckFood);
                    EmitCenterFeedback(&floatingTexts, &particles, "Supply Strike", (Color){255, 186, 150, 255}, (Color){220, 142, 108, 220});
                    statusTimer = 3.0f;
                } else if (eventRoll < 92 && frontierDoctrineUnlocked && objectiveMomentum) {
                    event = EVENT_WATCH_CAPTAIN;
                    int localGuards = 0;
                    for (int i = 0; i < MAX_VILLAGERS; i++) {
                        if (villagers[i].active && villagers[i].specialization == VILLAGER_SPECIALIZATION_GUARD) {
                            localGuards++;
                        }
                    }
                    float captainStability = 2.5f + localGuards * 0.25f;
                    int captainMetal = 2 + (combat.militia_count >= 10 ? 2 : 0);
                    stability += captainStability;
                    metal += captainMetal;
                    if (stability > 100.0f) stability = 100.0f;
                    if (combat.wave_count > 0 && barracksCount > 0) {
                        for (int by = 0; by < MAP_H; by++) {
                            bool spawned = false;
                            for (int bx = 0; bx < MAP_W; bx++) {
                                if (barracks[bx][by]) {
                                    SpawnMilitia(&combat, bx, by);
                                    spawned = true;
                                    break;
                                }
                            }
                            if (spawned) break;
                        }
                    }
                    snprintf(statusMessage, sizeof(statusMessage),
                             "Watch Captain drills defenders: +%.1f stability, +%d metal", captainStability, captainMetal);
                    EmitCenterFeedback(&floatingTexts, &particles, "Watch Captain", (Color){160, 226, 255, 255}, (Color){116, 186, 220, 220});
                    statusTimer = 3.0f;
                } else if (eventRoll < 95 && objectiveMomentum && logisticsConnected >= logisticsIsolated) {
                    event = EVENT_GUILD_INSPECTION;
                    int aidGoods = 4 + (logisticsStrong ? 3 : 1);
                    int aidMetal = logisticsStrong ? 6 : 3;
                    goods += aidGoods;
                    metal += aidMetal;
                    eventStabilityDelta = 1.5f;
                    eventEffectTimer = 10.0f;
                    snprintf(statusMessage, sizeof(statusMessage),
                             "Guild inspection rewards discipline: +%d goods, +%d metal", aidGoods, aidMetal);
                    EmitCenterFeedback(&floatingTexts, &particles, "Guild Inspection", (Color){176, 236, 186, 255}, (Color){132, 206, 146, 220});
                    statusTimer = 3.0f;
                } else if (eventRoll < 97) {
                    event = EVENT_TRADE_CARAVAN;
                    if (economyStable && (wood >= 20 || stone >= 20)) {
                        if (wood >= stone) {
                            wood -= 20;
                        } else {
                            stone -= 20;
                        }
                        int gainedMetal = GetRandomValue(10, 15);
                        int gainedGoods = GetRandomValue(4, 8);
                        metal += gainedMetal;
                        goods += gainedGoods;
                        stability += 2.0f;
                        snprintf(statusMessage, sizeof(statusMessage), "Caravan bargain: traded supplies for +%d metal, +%d goods", gainedMetal, gainedGoods);
                        EmitCenterFeedback(&floatingTexts, &particles, "Caravan Trade", (Color){155, 225, 255, 255}, (Color){115, 190, 230, 220});
                    } else if (foodPressure >= 1) {
                        int reliefFood = GetRandomValue(18, 30);
                        int paymentWood = ComputeSafeLoss(wood, 5, 12, 0.18f);
                        food += reliefFood;
                        wood -= paymentWood;
                        snprintf(statusMessage, sizeof(statusMessage), "Aid caravan: +%d food for %d wood payment", reliefFood, paymentWood);
                        EmitCenterFeedback(&floatingTexts, &particles, "Aid Caravan", (Color){180, 238, 170, 255}, (Color){135, 205, 125, 220});
                    } else {
                        int fee = ComputeSafeLoss(stone, 4, 10, 0.14f);
                        stone -= fee;
                        metal += 4;
                        snprintf(statusMessage, sizeof(statusMessage), "Passing caravan levy: -%d stone, +4 metal tools", fee);
                    }
                    statusTimer = 3.0f;
                } else {
                    event = EVENT_FRONTIER_SKIRMISH;
                    if (combatReady) {
                        int lootFood = GetRandomValue(12, 22);
                        int lootMetal = GetRandomValue(4, 8);
                        food += lootFood;
                        metal += lootMetal;
                        stability += 2.5f;
                        snprintf(statusMessage, sizeof(statusMessage), "Frontier skirmish won! +%d food, +%d metal", lootFood, lootMetal);
                        EmitCenterFeedback(&floatingTexts, &particles, "Frontier Victory", (Color){150, 225, 255, 255}, (Color){110, 185, 220, 220});
                    } else if (combatWeak) {
                        int lostFood = ComputeSafeLoss(food, 8, 18, 0.20f);
                        int lostWood = ComputeSafeLoss(wood, 6, 14, 0.18f);
                        food -= lostFood;
                        wood -= lostWood;
                        stability -= 5.0f;
                        snprintf(statusMessage, sizeof(statusMessage), "Frontier skirmish lost: -%d food, -%d wood", lostFood, lostWood);
                        EmitCenterFeedback(&floatingTexts, &particles, "Frontier Loss", (Color){255, 170, 160, 255}, (Color){220, 125, 115, 220});
                    } else {
                        int upkeepFood = ComputeSafeLoss(food, 4, 10, 0.12f);
                        food -= upkeepFood;
                        metal += 3;
                        snprintf(statusMessage, sizeof(statusMessage), "Border patrol skirmish: -%d food upkeep, +3 metal salvage", upkeepFood);
                    }
                    statusTimer = 3.0f;
                }
            }
        }

        BeginDrawing();
        ClearBackground((Color){239, 231, 214, 255});

        for (int y = 0; y < MAP_H; y++) {
            for (int x = 0; x < MAP_W; x++) {
                Vec2 p = GridToScreen(x, y, zoom, camOffset);
                float tw = TILE_W * zoom;
                float th = TILE_H * zoom;

                Color fill = TILE_BASE;
                Color border = TILE_BORDER;

                if ((int)hovered.x == x && (int)hovered.y == y && inBounds) {
                    fill = TILE_HOVER;
                }

                if (forests[x][y]) {
                    fill = TILE_FOREST;
                }
                if (fertileLands[x][y] && !forests[x][y]) {
                    fill = TILE_FERTILE;
                }
                if (orePatches[x][y] && !forests[x][y]) {
                    fill = TILE_ORE;
                }

                if (gatherers[x][y]) {
                    fill = TILE_BUILD_GATHERER;
                }

                if (workshops[x][y]) {
                    fill = TILE_BUILD_WORKSHOP;
                }
                if (smelters[x][y]) {
                    fill = TILE_BUILD_SMELTER;
                }
                if (taverns[x][y]) {
                    fill = TILE_BUILD_TAVERN;
                }
                if (barracks[x][y]) {
                    fill = TILE_BUILD_BARRACKS;
                }
                if (monuments[x][y]) {
                    fill = TILE_BUILD_MONUMENT;
                }

                if (campfires[x][y]) {
                    fill = TILE_BUILD_CAMPFIRE;
                }

                if (roads[x][y] && !huts[x][y] && !gatherers[x][y] && !campfires[x][y] && !mines[x][y] && !workshops[x][y]) {
                    fill = TILE_ROAD;
                }

                if (mines[x][y]) {
                    fill = TILE_BUILD_MINE;
                }

                DrawIsoTile(p.x, p.y, tw, th, fill, border);
                if (!huts[x][y] && !gatherers[x][y] && !campfires[x][y] && !roads[x][y] && !mines[x][y] && !workshops[x][y] && !smelters[x][y] && !taverns[x][y] && !barracks[x][y] && !monuments[x][y]) {
                    if (territoryZones[x][y] == TERRITORY_ZONE_CORE) {
                        DrawIsoTile(p.x, p.y, tw, th, TERRITORY_CORE_OVERLAY, (Color){90, 180, 132, 120});
                    } else if (territoryZones[x][y] == TERRITORY_ZONE_FRONTIER) {
                        DrawIsoTile(p.x, p.y, tw, th, TERRITORY_FRONTIER_OVERLAY, (Color){180, 150, 95, 105});
                    }
                }

                if (roads[x][y]) {
                    DrawSpriteAtGrid(&textures.road, x, y, zoom, camOffset, 0.92f);
                }

                if (huts[x][y]) {
                    float scale = GetPlacementAnimScale(&placementAnims, x, y);
                    DrawSpriteAtGrid(&textures.hut, x, y, zoom, camOffset, scale);
                } else if (gatherers[x][y]) {
                    float scale = GetPlacementAnimScale(&placementAnims, x, y);
                    DrawSpriteAtGrid(&textures.gatherer, x, y, zoom, camOffset, scale);
                } else if (campfires[x][y]) {
                    float scale = GetPlacementAnimScale(&placementAnims, x, y);
                    DrawSpriteAtGrid(&textures.campfire, x, y, zoom, camOffset, scale);
                } else if (mines[x][y]) {
                    float scale = GetPlacementAnimScale(&placementAnims, x, y);
                    DrawSpriteAtGrid(&textures.mine, x, y, zoom, camOffset, scale);
                } else if (workshops[x][y]) {
                    float scale = GetPlacementAnimScale(&placementAnims, x, y);
                    DrawSpriteAtGrid(&textures.workshop, x, y, zoom, camOffset, scale);
                } else if (smelters[x][y]) {
                    float scale = GetPlacementAnimScale(&placementAnims, x, y);
                    DrawSpriteAtGrid(&textures.smelter, x, y, zoom, camOffset, scale);
                } else if (taverns[x][y]) {
                    float scale = GetPlacementAnimScale(&placementAnims, x, y);
                    DrawSpriteAtGrid(&textures.tavern, x, y, zoom, camOffset, scale);
                } else if (barracks[x][y]) {
                    float scale = GetPlacementAnimScale(&placementAnims, x, y);
                    DrawSpriteAtGrid(&textures.barracks, x, y, zoom, camOffset, scale);
                } else if (monuments[x][y]) {
                    float scale = GetPlacementAnimScale(&placementAnims, x, y);
                    DrawSpriteAtGrid(&textures.monument, x, y, zoom, camOffset, scale * 1.5f);
                }
            }
        }

        // Draw harvestable resources
        for (int i = 0; i < MAX_HARVESTABLE; i++) {
            if (!resources[i].active || resources[i].amount == 0) continue;
            
            Vec2 p = GridToScreen(resources[i].x, resources[i].y, zoom, camOffset);
            float tw = TILE_W * zoom;
            float th = TILE_H * zoom;
            
            if (resources[i].type == RESOURCE_TREE) {
                DrawSpriteAtGrid(&textures.tree, resources[i].x, resources[i].y, zoom, camOffset, 1.0f);
            } else {
                DrawSpriteAtGrid(&textures.rock, resources[i].x, resources[i].y, zoom, camOffset, 1.0f);
            }
        }

        if (inBounds) {
            Vec2 p = GridToScreen(hoverGx, hoverGy, zoom, camOffset);
            float tw = TILE_W * zoom;
            float th = TILE_H * zoom;
            Color previewFill = hoverValid ? PREVIEW_VALID_FILL : PREVIEW_INVALID_FILL;
            Color previewBorder = hoverValid ? PREVIEW_VALID_BORDER : PREVIEW_INVALID_BORDER;
            if (!hoverAffordable && hoverRule == PLACE_OK) {
                previewFill = PREVIEW_WARNING_FILL;
                previewBorder = PREVIEW_WARNING_BORDER;
            }

            DrawIsoTile(p.x, p.y, tw, th, previewFill, previewBorder);

            if (buildMode == BUILD_HUT) {
                float hutW = tw * 0.32f;
                float hutH = th * 0.58f;
                Rectangle ghost = {p.x - hutW * 0.5f, p.y - hutH, hutW, hutH};
                DrawRectangleRounded(ghost, 0.2f, 4, (Color){178, 118, 76, 140});
                DrawRectangleLinesEx(ghost, 2.0f, (Color){104, 66, 38, 184});
            } else if (buildMode == BUILD_GATHERER) {
                float hutW = tw * 0.32f;
                float hutH = th * 0.58f;
                Rectangle ghost = {p.x - hutW * 0.5f, p.y - hutH, hutW, hutH};
                DrawRectangleRounded(ghost, 0.2f, 4, (Color){104, 148, 94, 140});
                DrawRectangleLinesEx(ghost, 2.0f, (Color){60, 94, 56, 184});
            } else if (buildMode == BUILD_CAMPFIRE) {
                Vector2 fireCenter = {p.x, p.y - th * 0.15f};
                DrawCircleV(fireCenter, tw * 0.12f, (Color){192, 102, 58, 140});
                DrawCircleLines((int)fireCenter.x, (int)fireCenter.y, tw * 0.12f, (Color){104, 52, 30, 184});
                DrawCircleV((Vector2){fireCenter.x, fireCenter.y - 4.0f * zoom}, tw * 0.05f, (Color){248, 208, 128, 150});
            } else if (buildMode == BUILD_ROAD) {
                DrawLineEx((Vector2){p.x - tw * 0.20f, p.y}, (Vector2){p.x + tw * 0.20f, p.y}, 3.0f * zoom, (Color){124, 108, 88, 210});
                DrawLineEx((Vector2){p.x, p.y - th * 0.20f}, (Vector2){p.x, p.y + th * 0.20f}, 3.0f * zoom, (Color){124, 108, 88, 210});
            } else if (buildMode == BUILD_MINE) {
                Rectangle mineGhost = {p.x - tw * 0.16f, p.y - th * 0.55f, tw * 0.32f, th * 0.50f};
                DrawRectangleRounded(mineGhost, 0.15f, 4, (Color){120, 126, 138, 150});
                DrawRectangleLinesEx(mineGhost, 2.0f, (Color){80, 86, 96, 184});
            } else if (buildMode == BUILD_WORKSHOP) {
                Rectangle workshopGhost = {p.x - tw * 0.17f, p.y - th * 0.58f, tw * 0.34f, th * 0.54f};
                DrawRectangleRounded(workshopGhost, 0.15f, 4, (Color){188, 164, 92, 150});
                DrawRectangleLinesEx(workshopGhost, 2.0f, (Color){116, 96, 50, 184});
            } else if (buildMode == BUILD_SMELTER) {
                Rectangle smelterGhost = {p.x - tw * 0.18f, p.y - th * 0.56f, tw * 0.36f, th * 0.52f};
                DrawRectangleRounded(smelterGhost, 0.15f, 4, (Color){176, 136, 98, 150});
                DrawRectangleLinesEx(smelterGhost, 2.0f, (Color){122, 86, 54, 184});
            } else if (buildMode == BUILD_TAVERN) {
                Rectangle tavernGhost = {p.x - tw * 0.18f, p.y - th * 0.56f, tw * 0.36f, th * 0.52f};
                DrawRectangleRounded(tavernGhost, 0.15f, 4, (Color){182, 120, 94, 150});
                DrawRectangleLinesEx(tavernGhost, 2.0f, (Color){130, 78, 58, 184});
            } else if (buildMode == BUILD_BARRACKS) {
                Rectangle barracksGhost = {p.x - tw * 0.19f, p.y - th * 0.58f, tw * 0.38f, th * 0.54f};
                DrawRectangleRounded(barracksGhost, 0.15f, 4, (Color){158, 98, 96, 150});
                DrawRectangleLinesEx(barracksGhost, 2.0f, (Color){100, 60, 58, 184});
            } else if (buildMode == BUILD_MONUMENT) {
                Rectangle monumentGhost = {p.x - tw * 0.25f, p.y - th * 0.70f, tw * 0.50f, th * 0.65f};
                DrawRectangleRounded(monumentGhost, 0.15f, 4, (Color){222, 188, 136, 150});
                DrawRectangleLinesEx(monumentGhost, 2.0f, (Color){158, 118, 72, 184});
            } else {
                Rectangle workshopGhost = {p.x - tw * 0.17f, p.y - th * 0.58f, tw * 0.34f, th * 0.54f};
                DrawRectangleRounded(workshopGhost, 0.15f, 4, (Color){188, 164, 92, 150});
                DrawRectangleLinesEx(workshopGhost, 2.0f, (Color){116, 96, 50, 184});
            }
        }

        for (int i = 0; i < MAX_VILLAGERS; i++) {
            if (!villagers[i].active) {
                continue;
            }

            float worldX = (villagers[i].x - villagers[i].y) * (TILE_W * 0.5f);
            float worldY = (villagers[i].x + villagers[i].y) * (TILE_H * 0.5f);
            float drawX = (worldX + camOffset.x) * zoom;
            float drawY = (worldY + camOffset.y) * zoom;
            drawX -= TILE_W * 0.12f * zoom;
            drawY -= TILE_H * 0.55f * zoom;

            float villagerScale = (villagers[i].hasJob && villagers[i].state == VILLAGER_WORK) ? 1.06f : 1.0f;
            DrawSpriteRaw(&textures.villager, drawX, drawY + (6.0f * zoom), TILE_W * zoom * 0.22f, TILE_H * zoom * 0.55f, villagerScale);
            
            // Draw hunger/energy status bars above villager
            float barWidth = 8.0f * zoom;
            float barHeight = 2.0f * zoom;
            float hungerPct = villagers[i].hunger / 100.0f;
            float energyPct = villagers[i].energy / 100.0f;
            
            if (hungerPct > 0.5f) {
                DrawRectangle((int)(drawX - barWidth * 0.5f), (int)(drawY - 10.0f * zoom), 
                             (int)(barWidth * hungerPct), (int)barHeight, (Color){220, 100, 60, 200});
            }
            if (energyPct < 0.5f) {
                DrawRectangle((int)(drawX - barWidth * 0.5f), (int)(drawY - 7.0f * zoom), 
                             (int)(barWidth * energyPct), (int)barHeight, (Color){100, 150, 200, 200});
            }
        }

        // Draw particles
        DrawParticles(&particles, zoom, camOffset);
        
        // Draw main UI panels (top resources panel hidden; bottom HUD is the single resources bar)
        
        // Draw quick action buttons (mouse-centric menu)
        if (inGameStarted && currentMenu == MENU_NONE) {
            DrawQuickActionButtons(quickButtons, mouse, SCREEN_WIDTH, SCREEN_HEIGHT);
        }
        if (inGameStarted && !showSettlementPanel) {
            Rectangle reopenRect = GetSettlementPanelReopenRect(SCREEN_WIDTH, SCREEN_HEIGHT);
            bool reopenHover = CheckCollisionPointRec(mouse, reopenRect);
            DrawRectangleRec(reopenRect, reopenHover ? (Color){82, 74, 62, 240} : (Color){60, 54, 46, 230});
            DrawRectangleLinesEx(reopenRect, 1.0f, (Color){160, 130, 95, 220});
            DrawText("Settlement", (int)reopenRect.x + 36, (int)reopenRect.y + 7, 12, (Color){232, 214, 188, 255});
        }
        if (inGameStarted && !showInfoPanel) {
            Rectangle infoReopenRect = GetInfoPanelReopenRect(SCREEN_WIDTH, SCREEN_HEIGHT);
            bool reopenHover = CheckCollisionPointRec(mouse, infoReopenRect);
            DrawRectangleRec(infoReopenRect, reopenHover ? (Color){82, 74, 62, 240} : (Color){60, 54, 46, 230});
            DrawRectangleLinesEx(infoReopenRect, 1.0f, (Color){160, 130, 95, 220});
            DrawText("Objectives", (int)infoReopenRect.x + 34, (int)infoReopenRect.y + 7, 12, (Color){232, 214, 188, 255});
        }
        
        // Draw menu tooltip
        DrawMenuTooltip(menuTipTitle, menuTipBody);
        
        // Count villagers and prepare settlement stats
        int villagerCount = 0;
        for (int i = 0; i < MAX_VILLAGERS; i++) {
            if (villagers[i].active) {
                villagerCount++;
            }
        }
        int workingGatherers = CountWorkersAtGatherers(villagers);
        int noneCount = 0, farmerCount = 0, minerCount = 0, smithCount = 0, guardCount = 0;
        for (int i = 0; i < MAX_VILLAGERS; i++) {
            if (!villagers[i].active) continue;
            if (villagers[i].specialization == VILLAGER_SPECIALIZATION_FARMER) farmerCount++;
            else if (villagers[i].specialization == VILLAGER_SPECIALIZATION_MINER) minerCount++;
            else if (villagers[i].specialization == VILLAGER_SPECIALIZATION_SMITH) smithCount++;
            else if (villagers[i].specialization == VILLAGER_SPECIALIZATION_GUARD) guardCount++;
            else noneCount++;
        }
        
        // Draw settlement stats panel
        SettlementStats stats = {
            hutCount, gathererCount, campfireCount, roadCount, mineCount, workshopCount,
            workingGatherers, villagerCount, population,
            noneCount, farmerCount, minerCount, smithCount, guardCount
        };
        if (showSettlementPanel) {
            DrawSettlementStatsPanel(stats, buildMode, SCREEN_WIDTH, SCREEN_HEIGHT);
        }
        const ObjectiveChainDefinition *activeChain = &kObjectiveChains[objectiveChainIndex];
        const ObjectiveChainStep *activeStep = &activeChain->steps[objectiveStepIndex];
        int objectiveProgressValue = GetObjectiveMetricValue(activeStep->metric, goods, stability, metal, &combat);
        bool frontierAccordActive = (objectiveChainIndex == 2);
        bool frontierAccordFinalStep = frontierAccordActive && (objectiveStepIndex == 2) && !objectiveChainFinished;
        bool frontierAccordNeedsProgress = frontierAccordActive && !objectiveStepComplete && !objectiveChainFinished;
        int frontierDoctrineGoodsCost = FRONTIER_DOCTRINE_GOODS_COST_BASE + (logistics >= 4 ? 2 : 0);
        float frontierDoctrineStabilityGain = FRONTIER_DOCTRINE_STABILITY_BASE;
        if (logistics >= 2) {
            frontierDoctrineStabilityGain += 0.6f;
        }
        if (frontierAccordFinalStep) {
            frontierDoctrineStabilityGain += 1.2f;
        }
        float frontierDoctrineBonusFromGuards = guardCount * FRONTIER_DOCTRINE_GUARD_BONUS;
        float frontierDoctrineBonusFromTerritory = (territoryDefenseBonusPct >= 8.0f) ? FRONTIER_DOCTRINE_TERRITORY_BONUS : 0.0f;
        frontierDoctrineStabilityGain += frontierDoctrineBonusFromGuards + frontierDoctrineBonusFromTerritory;
        bool canRunFrontierDoctrine = frontierDoctrineUnlocked && goods >= frontierDoctrineGoodsCost &&
                                      (logisticsConnected > 0 || territoryCoreTiles > 0);
        if (showInfoPanel) {
            char objectiveTitle[80] = {0};
            char objectiveProgress[96] = {0};
            snprintf(objectiveTitle, sizeof(objectiveTitle), "%s %d/%d: %s",
                     activeChain->name, objectiveStepIndex + 1, activeChain->stepCount, activeStep->title);
            if (objectiveChainFinished) {
                snprintf(objectiveProgress, sizeof(objectiveProgress), "Chain complete [O]=Switch path");
            } else if (objectiveStepComplete) {
                snprintf(objectiveProgress, sizeof(objectiveProgress), "Step complete [%d/%d] [O]=Advance",
                         objectiveProgressValue, activeStep->target);
            } else {
                snprintf(objectiveProgress, sizeof(objectiveProgress), "Progress %d/%d",
                         objectiveProgressValue, activeStep->target);
            }
            char objectiveProgressBase[96] = {0};
            snprintf(objectiveProgressBase, sizeof(objectiveProgressBase), "%s", objectiveProgress);
            if (frontierAccordNeedsProgress) {
                snprintf(objectiveProgress, sizeof(objectiveProgress), "%s | Doctrine %s [V] (%d goods)",
                         objectiveProgressBase,
                         canRunFrontierDoctrine ? "ready" : "charging",
                         frontierDoctrineGoodsCost);
            } else if (frontierDoctrineUnlocked && !objectiveChainFinished && !frontierAccordActive) {
                snprintf(objectiveProgress, sizeof(objectiveProgress), "%s | [V] Doctrine available (%d goods)",
                         objectiveProgressBase, frontierDoctrineGoodsCost);
            }
            const char *waveTypeTextInfo = GetWaveArchetypeName(combat.current_wave_archetype);
            int infoGuardCount = 0, infoSpearCount = 0, infoSkirmisherCount = 0;
            GetMilitiaRoleCounts(&combat, &infoGuardCount, &infoSpearCount, &infoSkirmisherCount);
            const char *counterplayHint = GetCombatCounterplayHint(&combat);
            DrawInfoPanel(objectiveTitle, objectiveProgress, objectiveStepComplete || objectiveChainFinished,
                          combat.militia_count, combat.barbarian_count, combat.wave_count, waveTypeTextInfo,
                          infoGuardCount, infoSpearCount, infoSkirmisherCount, counterplayHint,
                          SCREEN_WIDTH, SCREEN_HEIGHT);
        }
        
        // Draw status message
        DrawStatusMessage(statusMessage);

        if (showBalanceDebug) {
            const BalanceScenarioDef *scenario = &kBalanceScenarios[activeScenarioIndex];
            const BalanceScenarioResult *result = &scenarioResults[activeScenarioIndex];
            Color scenarioColor = (Color){220, 190, 90, 255};
            char scenarioTitle[128] = {0};
            char scenarioDetail[240] = {0};
            int secsRemaining = scenario->checkpointSec - elapsedSeconds;
            if (secsRemaining < 0) secsRemaining = 0;

            if (result->evaluated) {
                scenarioColor = result->passed ? (Color){100, 200, 120, 255} : (Color){230, 140, 90, 255};
                snprintf(scenarioTitle, sizeof(scenarioTitle), "Balance: %s (%s)", scenario->name, result->passed ? "PASS" : "CHECK");
                snprintf(scenarioDetail, sizeof(scenarioDetail),
                         "Need V:%d F:%d G:%d S:%.0f Age:%s | Current V:%d F:%d G:%d S:%.0f Age:%s",
                         scenario->minVillagers, scenario->minFood, scenario->minGatherers, scenario->minStability, GetAgeName(scenario->expectedAge),
                         villagerCount, food, gathererCount, stability, GetAgeName(currentAge));
            } else {
                int previewPassed = CountScenarioMetricsMet(scenario, villagerCount, food, gathererCount, stability, currentAge);
                snprintf(scenarioTitle, sizeof(scenarioTitle), "Balance: %s (T-%ds)", scenario->name, secsRemaining);
                snprintf(scenarioDetail, sizeof(scenarioDetail),
                         "Preview %d/5 | Targets V:%d F:%d G:%d S:%.0f Age:%s",
                         previewPassed, scenario->minVillagers, scenario->minFood, scenario->minGatherers, scenario->minStability, GetAgeName(scenario->expectedAge));
            }
            DrawBalanceScenarioPanel(scenarioTitle, scenarioDetail, scenarioColor,
                                     result->evaluated ? result->passedMetrics : CountScenarioMetricsMet(scenario, villagerCount, food, gathererCount, stability, currentAge),
                                     5, SCREEN_WIDTH, SCREEN_HEIGHT);
        }
        
        if (!onboardingSuppressed && currentMenu == MENU_NONE && !showAgeUpScreen && !settings.showSettingsMenu && !hasWon) {
            const char *hint = NULL;
            if (guidedOnboardingActive) {
                if (guidedOnboardingStep == 0) hint = "Guide 1/5: Open BUILD menu. [J]=Skip guide [H]=Hide hints";
                else if (guidedOnboardingStep == 1) hint = "Guide 2/5: Select Gatherer in BUILD. [J]=Skip [H]=Hide";
                else if (guidedOnboardingStep == 2) hint = "Guide 3/5: Place 1 Gatherer on the map. [J]=Skip [H]=Hide";
                else if (guidedOnboardingStep == 3) hint = "Guide 4/5: Place 1 Hut for housing. [J]=Skip [H]=Hide";
                else hint = "Guide 5/5: Advance to Bronze Age. [J]=Skip [H]=Hide";
            } else {
                if (onboardingStep == 0) hint = "Hint: Food first - build a Gatherer from BUILD. [H]=Hide hints";
                else if (onboardingStep == 1) hint = "Hint: Reach Bronze Age, then unlock Mine production. [H]=Hide hints";
                else if (onboardingStep == 2) hint = "Hint: Build a Mine to start ore income. [H]=Hide hints";
                else if (onboardingStep == 3) hint = "Hint: Reach Iron Age and add a Workshop. [H]=Hide hints";
                else if (onboardingStep == 4) hint = "Hint: Keep Metal + Food flowing; industry now adds pressure. [H]=Hide hints";
                else if (onboardingStep == 5) hint = "Hint: Reach Medieval Age and place a Barracks. [H]=Hide hints";
                else if (onboardingStep == 6) hint = "Hint: Train militia, then use C/X/TAB for combat control. [H]=Hide hints";
                else if (onboardingStep == 7) hint = "Hint: Build a Monument and push toward Coronation. [H]=Hide hints";
            }
            if (frontierDoctrineUnlocked && currentMenu == MENU_NONE) {
                hint = "Hint: Frontier Doctrine unlocked. Press [V] to convert goods into stability + militia support.";
            }
            DrawOnboardingHint(hint, SCREEN_WIDTH, SCREEN_HEIGHT);
        }
        if (currentMenu == MENU_NONE && !showAgeUpScreen) {
            DrawOnboardingHint("[O]=Objective chain action  [C/X/TAB]=Combat commands", SCREEN_WIDTH, SCREEN_HEIGHT - 34);
        }
        
        // Draw settings menu
        DrawSettingsMenu(&settings, SCREEN_WIDTH, SCREEN_HEIGHT);
        HandleSettingsInput(&settings, mouse, IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
        
        // Draw tile tooltip (hover info)
        DrawTileTooltip(showTileTip ? tileTip : NULL, mouse, SCREEN_WIDTH, SCREEN_HEIGHT);
        
        // Draw floating text effects
        DrawFloatingTexts(&floatingTexts, zoom, camOffset);
        
        // Draw combat units (militia and barbarians)
        DrawCombatUnits(&combat, zoom, camOffset);
        
        // Draw starvation warning
        DrawStarvationWarning(isStarving, food == 0, food, villagerCount, SCREEN_HEIGHT, SCREEN_WIDTH);
        
        // Draw age advance button
        DrawAgeAdvanceButton(currentAge, canAdvance, SCREEN_WIDTH, SCREEN_HEIGHT);
        
        // Draw age-up modal screen
        DrawAgeUpScreen(showAgeUpScreen, ageUpTitle, ageUpSubtitle, ageContinueButton, SCREEN_WIDTH, SCREEN_HEIGHT);
        
        // Draw AoE-style bottom HUD bar (consolidates research, combat status, and key info)
        const char *waveTypeText = GetWaveArchetypeName(combat.current_wave_archetype);
        int roleGuardCount = 0, roleSpearCount = 0, roleSkirmisherCount = 0;
        GetMilitiaRoleCounts(&combat, &roleGuardCount, &roleSpearCount, &roleSkirmisherCount);
        const char *counterplayHint = GetCombatCounterplayHint(&combat);
        DrawGameBottomBar(food, wood, stone, metal, storageCap, stability,
                         combat.militia_count, combat.barbarian_count, combat.wave_count,
                         waveTypeText,
                         advancedFarming, farmingResearch,
                         metalworking, metalResearch,
                         defense, defenseResearch,
                         ore, goods,
                         smelterOutput, workshopOutput,
                         smelterBlocked, workshopBlocked,
                         logisticsConnected, logisticsStrained, logisticsIsolated,
                         logisticsDroppedFood, logisticsDroppedOre, logisticsDroppedGoods,
                         smelterUpgradeLevel, workshopUpgradeLevel, tavernUpgradeLevel, barracksUpgradeLevel,
                         workPolicy, emergencyFoodPolicy,
                         combat.rally_active, combat.defense_active, combat.target_priority,
                         roleGuardCount, roleSpearCount, roleSkirmisherCount,
                         counterplayHint,
                         territoryCoreTiles, territoryFrontierTiles,
                         territoryProductionBonusPct, territoryDefenseBonusPct,
                         currentAge, SCREEN_WIDTH, SCREEN_HEIGHT);
        
        // Draw menu system
        if (currentMenu == MENU_START) {
            DrawStartupMenu(SCREEN_WIDTH, SCREEN_HEIGHT);
        } else if (currentMenu == MENU_DIFFICULTY) {
            char perkSummary[192] = {0};
            DescribeMetaStarterPerks(&metaProgress, perkSummary, sizeof(perkSummary));
            DrawDifficultyMenu(metaProgress.legacyPoints, perkSummary, SCREEN_WIDTH, SCREEN_HEIGHT);
        } else if (currentMenu == MENU_MAIN) {
            DrawMainMenu(SCREEN_WIDTH, SCREEN_HEIGHT);
        } else if (currentMenu == MENU_BUILD) {
            DrawBuildMenu(currentAge, buildMode, SCREEN_WIDTH, SCREEN_HEIGHT);
            
            // Handle mouse clicks on build menu items (but NOT on the same frame a button was clicked)
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !quickActionClicked) {
                Rectangle panelRect = GetMenuPanelRect(MENU_BUILD, SCREEN_WIDTH, SCREEN_HEIGHT);
                Rectangle closeRect = GetMenuCloseRect(MENU_BUILD, SCREEN_WIDTH, SCREEN_HEIGHT);
                int panelX = (int)panelRect.x;
                int itemX = panelX + 30;
                int itemY = (int)panelRect.y + 60;
                int itemSpacing = 36;

                // Close on outside click or close button.
                if (!CheckCollisionPointRec(mouse, panelRect) || CheckCollisionPointRec(mouse, closeRect)) {
                    currentMenu = MENU_NONE;
                } else {
                    // Check which building was clicked
                    for (int i = 0; i < 10; i++) {
                        Rectangle itemRect = {(float)itemX - 5, (float)(itemY - 5), 460.0f, 28.0f};
                        if (CheckCollisionPointRec(mouse, itemRect)) {
                            // Building order: Hut, Gatherer, Campfire, Road, Mine, Workshop, Tavern, Smelter, Barracks, Monument
                            BuildMode modes[] = {BUILD_HUT, BUILD_GATHERER, BUILD_CAMPFIRE, BUILD_ROAD, BUILD_MINE, BUILD_WORKSHOP, BUILD_TAVERN, BUILD_SMELTER, BUILD_BARRACKS, BUILD_MONUMENT};
                            buildMode = modes[i];
                            currentMenu = MENU_NONE;
                            const char *buildNames[] = {"Hut", "Gatherer", "Campfire", "Road", "Mine", "Tavern", "Workshop", "Smelter", "Barracks", "Monument"};
                            const char *selectedName = (buildMode >= 0 && buildMode <= BUILD_MONUMENT) ? buildNames[buildMode] : "Unknown";
                            snprintf(statusMessage, sizeof(statusMessage), "Selected: %s (click map to place, ESC to cancel). Upgrades: 8/9/J/G", selectedName);
                            statusTimer = 1.5f;
                            break;
                        }
                        itemY += itemSpacing;
                    }
                }
            }
        } else if (currentMenu == MENU_RESEARCH) {
            DrawResearchMenu(advancedFarming, metalworking, defense, logistics, commandDrills,
                            smelterUpgradeLevel, workshopUpgradeLevel, tavernUpgradeLevel, barracksUpgradeLevel,
                            currentAge, SCREEN_WIDTH, SCREEN_HEIGHT);
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !quickActionClicked) {
                Rectangle panelRect = GetMenuPanelRect(MENU_RESEARCH, SCREEN_WIDTH, SCREEN_HEIGHT);
                Rectangle closeRect = GetMenuCloseRect(MENU_RESEARCH, SCREEN_WIDTH, SCREEN_HEIGHT);
                if (!CheckCollisionPointRec(mouse, panelRect) || CheckCollisionPointRec(mouse, closeRect)) {
                    currentMenu = MENU_NONE;
                }
            }
        } else if (currentMenu == MENU_SETTINGS) {
            DrawMenuSettings(SCREEN_WIDTH, SCREEN_HEIGHT);
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !quickActionClicked) {
                Rectangle panelRect = GetMenuPanelRect(MENU_SETTINGS, SCREEN_WIDTH, SCREEN_HEIGHT);
                Rectangle closeRect = GetMenuCloseRect(MENU_SETTINGS, SCREEN_WIDTH, SCREEN_HEIGHT);
                if (HandleMenuSettingsClick(mouse, SCREEN_WIDTH, SCREEN_HEIGHT)) {
                    // Click consumed by settings controls
                } else if (!CheckCollisionPointRec(mouse, panelRect) || CheckCollisionPointRec(mouse, closeRect)) {
                    currentMenu = inGameStarted ? MENU_NONE : MENU_START;
                }
            }
        } else if (currentMenu == MENU_SAVE) {
            for (int i = 0; i < MAX_SAVE_SLOTS; i++) {
                GetSaveSlotMetadata(i, &saveSlotMeta[i]);
            }

            Rectangle panelRect = GetMenuPanelRect(MENU_SAVE, SCREEN_WIDTH, SCREEN_HEIGHT);
            int panelW = (int)panelRect.width;
            int panelX = (int)panelRect.x;
            int panelY = (int)panelRect.y;
            int colWidth = (panelW - 70) / 2;
            int col1X = panelX + 20;
            int col2X = panelX + 30 + colWidth;
            int contentY = panelY + 65;
            int slotY = contentY + 36;
            int slotSpacing = 58;
            saveMenuHoveredSlot = -1;
            saveMenuHoverIsSave = true;
            saveMenuActionHint[0] = '\0';
            for (int i = 0; i < MAX_SAVE_SLOTS; i++) {
                Rectangle saveSlot = {(float)col1X, (float)(slotY + i * slotSpacing), (float)colWidth, 48.0f};
                Rectangle loadSlot = {(float)col2X, (float)(slotY + i * slotSpacing), (float)colWidth, 48.0f};
                if (CheckCollisionPointRec(mouse, saveSlot)) {
                    saveMenuHoveredSlot = i;
                    saveMenuHoverIsSave = true;
                    snprintf(saveMenuActionHint, sizeof(saveMenuActionHint), saveSlotMeta[i].exists ? "Save Slot %d: overwrite existing save." : "Save Slot %d: create new save.", i + 1);
                    break;
                }
                if (CheckCollisionPointRec(mouse, loadSlot)) {
                    saveMenuHoveredSlot = i;
                    saveMenuHoverIsSave = false;
                    if (!saveSlotMeta[i].exists) {
                        snprintf(saveMenuActionHint, sizeof(saveMenuActionHint), "Load Slot %d: empty slot.", i + 1);
                    } else if (!saveSlotMeta[i].is_compatible) {
                        snprintf(saveMenuActionHint, sizeof(saveMenuActionHint), "Load Slot %d: incompatible/corrupt save.", i + 1);
                    } else {
                        snprintf(saveMenuActionHint, sizeof(saveMenuActionHint), "Load Slot %d: restore this settlement.", i + 1);
                    }
                    break;
                }
            }

            DrawSaveLoadMenu(SCREEN_WIDTH, SCREEN_HEIGHT, saveSlotMeta, saveMenuHoveredSlot, saveMenuHoverIsSave, saveMenuActionHint);
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !quickActionClicked) {
                Rectangle closeRect = GetMenuCloseRect(MENU_SAVE, SCREEN_WIDTH, SCREEN_HEIGHT);
                if (!CheckCollisionPointRec(mouse, panelRect) || CheckCollisionPointRec(mouse, closeRect)) {
                    currentMenu = inGameStarted ? MENU_NONE : MENU_START;
                } else {
                    for (int i = 0; i < 5; i++) {
                        Rectangle saveSlot = {(float)col1X, (float)(slotY + i * slotSpacing), (float)colWidth, 48.0f};
                        Rectangle loadSlot = {(float)col2X, (float)(slotY + i * slotSpacing), (float)colWidth, 48.0f};
                        if (CheckCollisionPointRec(mouse, saveSlot)) {
                            bool saved = SaveGameToSlot(i, currentAge, food, wood, stone, metal, stability,
                                                       huts, gatherers, campfires, roads, mines, workshops, villagers);
                            currentMenu = inGameStarted ? MENU_NONE : MENU_START;
                            if (saved) {
                                snprintf(statusMessage, sizeof(statusMessage), "Saved to slot %d successfully.", i + 1);
                            } else {
                                snprintf(statusMessage, sizeof(statusMessage), "Save failed (slot %d): %s", i + 1, GetLastSlotError());
                            }
                            statusTimer = 2.0f;
                            break;
                        }
                        if (CheckCollisionPointRec(mouse, loadSlot)) {
                            bool loaded = LoadGameFromSlot(i, &currentAge, &food, &wood, &stone, &metal, &stability,
                                                           huts, gatherers, campfires, roads, mines, workshops, villagers);
                            currentMenu = inGameStarted ? MENU_NONE : MENU_START;
                            if (loaded) {
                                snprintf(statusMessage, sizeof(statusMessage), "Loaded slot %d successfully.", i + 1);
                            } else {
                                snprintf(statusMessage, sizeof(statusMessage), "Load failed (slot %d): %s | %s", i + 1, GetLastSlotError(), GetLastSlotRecoveryHint());
                            }
                            statusTimer = 2.0f;
                            break;
                        }
                    }
                }
            }
        }
        
        // Draw victory screen
        DrawVictoryScreen(hasWon, stats, SCREEN_WIDTH, SCREEN_HEIGHT);

        EndDrawing();
    }

    UnloadTextureCache(&textures);
    UnloadAudioCache(&gAudioCache);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
