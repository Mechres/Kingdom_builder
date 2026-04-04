#include "raylib.h"
#include "sim.h"
#include "render.h"
#include "ui.h"
#include "audio.h"
#include "save.h"
#include "combat.h"
#include "meta.h"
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

#define OBJECTIVE_CHAIN_COUNT 2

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
    int tavernOutput = 0;
    int barracksOutput = 0;
    int monumentProgress = 0;
    bool hasCoronation = false;
    int objectiveChainIndex = 0;
    int objectiveStepIndex = 0;
    bool objectiveStepComplete = false;
    bool objectiveChainFinished = false;
    bool rewardedBronzeAge = false;
    bool rewardedIronAge = false;
    bool rewardedMedievalAge = false;
    bool rewardedVictory = false;
    float eventFoodMult = 1.0f;
    float eventOreMult = 1.0f;
    float eventStabilityDelta = 0.0f;
    float eventEffectTimer = 0.0f;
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
    
    char statusMessage[96] = "Press ESC to open menu system. (Ctrl+Q to quit)";
    float statusTimer = 5.0f;
    bool isStarving = false;
    float stability = 50.0f;
    bool canAdvance = false;
    bool showAgeUpScreen = false;
    bool hasWon = false;
    bool shouldQuit = false;  // Custom quit flag instead of relying on WindowShouldClose() for ESC
    bool showSettlementPanel = true;
    
    // Menu system
    MenuState currentMenu = MENU_DIFFICULTY;  // Start with difficulty selection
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

        // Handle difficulty selection menu
        if (currentMenu == MENU_DIFFICULTY) {
            if (IsKeyPressed(KEY_ONE)) {
                gameDifficulty = DIFFICULTY_EASY;
                difficultyModifier = DIFFICULTY_EASY_MODIFIER;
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
         
        // Update combat system
        int total_resources = food + wood + stone + metal;
        UpdateCombat(&combat, currentAge, total_resources, difficultyModifier, dt);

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
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && currentMenu == MENU_NONE) {
            int result = HandleQuickActionClicks(quickButtons, mouse, true, &currentMenu, &settings.showSettingsMenu);
            if (result == 1) {
                quickActionClicked = true;
            }
        }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && currentMenu == MENU_NONE && showSettlementPanel) {
            Rectangle settlementCloseRect = GetSettlementPanelCloseRect(SCREEN_WIDTH, SCREEN_HEIGHT);
            if (CheckCollisionPointRec(mouse, settlementCloseRect)) {
                showSettlementPanel = false;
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
        
        if (!showAgeUpScreen && !quickActionClicked && !commandClickConsumed && inBounds && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && currentMenu == MENU_NONE) {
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
            } else {
                snprintf(statusMessage, sizeof(statusMessage), "Iron Age started: advanced systems are now available.");
            }
            statusTimer = 2.4f;
        }
        if (showAgeUpScreen && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, ageContinueButton)) {
            showAgeUpScreen = false;
            if (currentAge == AGE_BRONZE) {
                snprintf(statusMessage, sizeof(statusMessage), "Bronze Age started: new unlocks coming soon.");
            } else {
                snprintf(statusMessage, sizeof(statusMessage), "Iron Age started: advanced systems are now available.");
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
        if (!showAgeUpScreen && IsKeyPressed(KEY_ESCAPE)) {
            if (currentMenu == MENU_NONE) {
                currentMenu = MENU_MAIN;
            } else if (currentMenu == MENU_MAIN) {
                currentMenu = MENU_NONE;
            } else {
                currentMenu = MENU_MAIN;
            }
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
        
        int population = hutCount * 2;
        int storageCap = 40 + hutCount * 5 + campfireCount * 30;
        bool hasGatherer = (gathererCount > 0);
        bool hasMine = (mineCount > 0);
        bool hasWorkshop = (workshopCount > 0);
        bool hasBarracks = (barracksCount > 0);
        bool hasMilitia = (combat.militia_count > 0);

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
            SaveGameToSlot(0);
            snprintf(statusMessage, sizeof(statusMessage), "⚡ Quick saved to slot 1");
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
            smelterOutput = 0;
            workshopOutput = 0;
            smelterBlocked = false;
            workshopBlocked = false;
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
                fertileBonus = 1.25f;
            }
            
            if (currentSeason == SEASON_WINTER) {
                foodProduction = (int)(foodProduction * WINTER_FOOD_PENALTY);
            }
            
            // Calculate specialist bonuses
            int farmerCount = 0, minerCount = 0, scholarCount = 0;
            for (int i = 0; i < MAX_VILLAGERS; i++) {
                if (villagers[i].active) {
                    if (villagers[i].type == VILLAGER_TYPE_FARMER) farmerCount++;
                    else if (villagers[i].type == VILLAGER_TYPE_MINER) minerCount++;
                    else if (villagers[i].type == VILLAGER_TYPE_SCHOLAR) scholarCount++;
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
            if (oreProduction < 0) oreProduction = 0;
            ore += oreProduction;

            // Smelter production: converts ore + wood into metal
            if (smelterCount > 0) {
                int smeltProduction = smelterCount * smelterUpgradeLevel;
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
                        if (workshopUpgradeLevel >= 2) producedGoods += workshopCount / 2;
                        if (workshopUpgradeLevel >= 3) producedGoods += workshopCount;
                        if (logistics == 2) producedGoods += workshopCount / 2;
                        if (logistics == 4) producedGoods += workshopCount;
                        goods += producedGoods;
                        workshopOutput = producedGoods;
                    } else {
                        workshopBlocked = true;
                    }
                }
            }

            // Tavern service: consumes food to produce stability and small goods
            if (tavernCount > 0 && food >= tavernCount) {
                food -= tavernCount;
                tavernOutput = tavernCount;
                float tavernStabilityGain = (tavernUpgradeLevel >= 2) ? 1.2f : 0.8f;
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

            int upkeep = (int)(hutCount * BUILDING_UPKEEP_HUT + gathererCount * BUILDING_UPKEEP_GATHERER);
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
                if (foodPerVillager >= 2.0f) {
                    targetStability += 20.0f;
                } else if (foodPerVillager >= 1.0f) {
                    targetStability += 10.0f;
                } else if (foodPerVillager > 0.0f) {
                    targetStability -= 15.0f;
                } else {
                    targetStability -= 30.0f;
                }
            }
            
            // Housing efficiency: happy if not overcrowded
            if (hutCount > 0) {
                float crowding = (float)villagerCount / population;
                if (crowding < 0.8f) {
                    targetStability += 15.0f;
                } else if (crowding >= 1.0f) {
                    targetStability -= 10.0f;
                }
            }
            
            // Employment: happy if a reasonable % of villagers are working
            if (villagerCount > 0) {
                float employment = (float)workingGatherers / villagerCount;
                if (employment > 0.3f) {
                    targetStability += 10.0f;
                }
            }

            if (workshopCount > 0 && currentAge >= AGE_IRON) {
                targetStability += workshopCount * 4.0f;
            }
            
            // Tavern bonus: consumes food, provides massive stability boost
            if (tavernCount > 0 && food >= tavernCount * 2) {
                food -= tavernCount * 2;
                targetStability += tavernCount * 8.0f;
            }
            
            // Scholar bonus: +5% stability per scholar
            if (scholarCount > 0) {
                targetStability += scholarCount * 2.0f;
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
                }
            }
            
            // Winter penalty: harder times when snow falls
            if (currentSeason == SEASON_WINTER) {
                targetStability -= WINTER_STABILITY_PENALTY;
            }
            targetStability += eventStabilityDelta;
            
            // Clamp to 0-100 and smooth transitions
            if (targetStability > 100.0f) targetStability = 100.0f;
            if (targetStability < 0.0f) targetStability = 0.0f;
            
            // Gradually move toward target (smooth transitions)
            float stabilityChange = (targetStability - stability) * 0.15f;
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
                    food -= (int)(VILLAGER_FOOD_CONSUMPTION / difficultyModifier);
                }
            }

            if (food <= 0) {
                food = 0;
            }

            // Stability penalties: when stability is very low, production suffers
            if (stability < 20.0f) {
                wood = (int)(wood * 0.8f);
                metal = (int)(metal * 0.8f);
            } else if (stability < 40.0f) {
                wood = (int)(wood * 0.9f);
            }
            
            // Event processing: random events occur periodically
            eventTimer += dt;
            if (eventTimer >= EVENT_CHECK_INTERVAL && villagerCount > 0) {
                eventTimer = 0.0f;
                int eventRoll = GetRandomValue(0, 99);
                GameEvent event = EVENT_NONE;
                
                if (eventRoll < 18) {
                    event = EVENT_TREASURE_FOUND;
                    int treasureResource = GetRandomValue(0, 3);  // Random resource type
                    if (treasureResource == 0) {
                        food += 50;
                        snprintf(statusMessage, sizeof(statusMessage), "Treasure discovered! +50 food");
                    } else if (treasureResource == 1) {
                        wood += 50;
                        snprintf(statusMessage, sizeof(statusMessage), "Treasure discovered! +50 wood");
                    } else if (treasureResource == 2) {
                        stone += 50;
                        snprintf(statusMessage, sizeof(statusMessage), "Treasure discovered! +50 stone");
                    } else {
                        metal += 20;
                        snprintf(statusMessage, sizeof(statusMessage), "Treasure discovered! +20 metal");
                    }
                    statusTimer = 3.0f;
                } else if (eventRoll < 33 && currentSeason != SEASON_SPRING) {
                    event = EVENT_CROP_FAILURE;
                    eventFoodMult = 0.55f;
                    eventEffectTimer = 20.0f;
                    snprintf(statusMessage, sizeof(statusMessage), "Crop failure! Food output reduced for a season");
                    statusTimer = 3.0f;
                } else if (eventRoll < 46) {
                    event = EVENT_ABUNDANCE;
                    eventFoodMult = 1.35f;
                    eventOreMult = 1.25f;
                    eventEffectTimer = 20.0f;
                    snprintf(statusMessage, sizeof(statusMessage), "Season of abundance! Output boosted");
                    statusTimer = 3.0f;
                } else if (eventRoll < 58 && villagerCount < population * 0.9f) {
                    event = EVENT_MIGRATION;
                    for (int i = 0; i < 2 && villagerCount < population; i++) {
                        int hutIndex = FindAvailableHut(huts, villagers);
                        if (hutIndex >= 0) {
                            int homeX = hutIndex % MAP_W;
                            int homeY = hutIndex / MAP_W;
                            SpawnVillager(villagers, homeX, homeY);
                        }
                    }
                    snprintf(statusMessage, sizeof(statusMessage), "Refugees arrived! +2 villagers");
                    statusTimer = 3.0f;
                } else if (eventRoll < 70) {
                    event = EVENT_BANDIT_RAID;
                    int loot = GetRandomValue(10, 30);
                    wood -= loot;
                    metal -= GetRandomValue(5, 15);
                    if (wood < 0) wood = 0;
                    if (metal < 0) metal = 0;
                    stability -= 10.0f;
                    snprintf(statusMessage, sizeof(statusMessage), "Bandit raid! Resources stolen");
                    statusTimer = 3.0f;
                } else if (eventRoll < 82) {
                    event = EVENT_PLAGUE;
                    eventFoodMult = 0.85f;
                    eventOreMult = 0.80f;
                    eventStabilityDelta = -6.0f;
                    eventEffectTimer = 16.0f;
                    snprintf(statusMessage, sizeof(statusMessage), "Illness spreads! Workforce efficiency drops");
                    statusTimer = 3.0f;
                } else if (eventRoll < 92) {
                    event = EVENT_FIRE;
                    int fireType = GetRandomValue(0, 2);
                    if (fireType == 0 && workshopCount > 0) {
                        for (int y = 0; y < MAP_H; y++) {
                            for (int x = 0; x < MAP_W; x++) {
                                if (workshops[x][y]) {
                                    workshops[x][y] = false;
                                    snprintf(statusMessage, sizeof(statusMessage), "Workshop fire! One workshop destroyed");
                                    statusTimer = 3.0f;
                                    y = MAP_H;
                                    break;
                                }
                            }
                        }
                    } else if (fireType == 1 && smelterCount > 0) {
                        for (int y = 0; y < MAP_H; y++) {
                            for (int x = 0; x < MAP_W; x++) {
                                if (smelters[x][y]) {
                                    smelters[x][y] = false;
                                    snprintf(statusMessage, sizeof(statusMessage), "Smelter fire! One smelter destroyed");
                                    statusTimer = 3.0f;
                                    y = MAP_H;
                                    break;
                                }
                            }
                        }
                    } else {
                        int fireWoodLoss = wood / 4;
                        wood -= fireWoodLoss;
                        if (wood < 0) wood = 0;
                        snprintf(statusMessage, sizeof(statusMessage), "Accidental fire! Wood stockpile damaged");
                        statusTimer = 3.0f;
                    }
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

                if (roads[x][y]) {
                    DrawLineEx((Vector2){p.x - tw * 0.20f, p.y}, (Vector2){p.x + tw * 0.20f, p.y}, 3.0f * zoom, (Color){124, 108, 88, 255});
                    DrawLineEx((Vector2){p.x, p.y - th * 0.20f}, (Vector2){p.x, p.y + th * 0.20f}, 3.0f * zoom, (Color){124, 108, 88, 255});
                }

                if (huts[x][y]) {
                    float scale = GetPlacementAnimScale(&placementAnims, x, y);
                    DrawSpriteAtGrid(&textures, &textures.hut, x, y, zoom, camOffset, scale);
                } else if (gatherers[x][y]) {
                    float scale = GetPlacementAnimScale(&placementAnims, x, y);
                    DrawSpriteAtGrid(&textures, &textures.gatherer, x, y, zoom, camOffset, scale);
                } else if (campfires[x][y]) {
                    float scale = GetPlacementAnimScale(&placementAnims, x, y);
                    DrawSpriteAtGrid(&textures, &textures.campfire, x, y, zoom, camOffset, scale);
                } else if (mines[x][y]) {
                    float scale = GetPlacementAnimScale(&placementAnims, x, y);
                    DrawSpriteAtGrid(&textures, &textures.mine, x, y, zoom, camOffset, scale);
                } else if (workshops[x][y]) {
                    float scale = GetPlacementAnimScale(&placementAnims, x, y);
                    DrawSpriteAtGrid(&textures, &textures.workshop, x, y, zoom, camOffset, scale);
                } else if (smelters[x][y]) {
                    float scale = GetPlacementAnimScale(&placementAnims, x, y);
                    DrawSpriteAtGrid(&textures, &textures.smelter, x, y, zoom, camOffset, scale);
                } else if (taverns[x][y]) {
                    float scale = GetPlacementAnimScale(&placementAnims, x, y);
                    DrawSpriteAtGrid(&textures, &textures.tavern, x, y, zoom, camOffset, scale);
                } else if (barracks[x][y]) {
                    float scale = GetPlacementAnimScale(&placementAnims, x, y);
                    DrawSpriteAtGrid(&textures, &textures.workshop, x, y, zoom, camOffset, scale);
                } else if (monuments[x][y]) {
                    float scale = GetPlacementAnimScale(&placementAnims, x, y);
                    DrawSpriteAtGrid(&textures, &textures.monument, x, y, zoom, camOffset, scale * 1.5f);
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
                DrawSpriteAtGrid(&textures, &textures.tree, resources[i].x, resources[i].y, zoom, camOffset, 1.0f);
            } else {
                DrawSpriteAtGrid(&textures, &textures.rock, resources[i].x, resources[i].y, zoom, camOffset, 1.0f);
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

            Color villagerColor = (Color){82, 66, 51, 255};
            if (villagers[i].hasJob && villagers[i].state == VILLAGER_WORK) {
                villagerColor = (Color){78, 114, 74, 255};
            } else if (villagers[i].hasJob) {
                villagerColor = (Color){99, 88, 58, 255};
            }

            DrawCircleV((Vector2){drawX, drawY}, 5.0f * zoom, villagerColor);
            DrawCircleV((Vector2){drawX, drawY - 1.0f * zoom}, 2.0f * zoom, (Color){255, 248, 242, 255});
            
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
        DrawQuickActionButtons(quickButtons, mouse, SCREEN_WIDTH, SCREEN_HEIGHT);
        if (!showSettlementPanel) {
            Rectangle reopenRect = {SCREEN_WIDTH - 182.0f, 16.0f, 166.0f, 28.0f};
            bool reopenHover = CheckCollisionPointRec(mouse, reopenRect);
            DrawRectangleRec(reopenRect, reopenHover ? (Color){82, 74, 62, 240} : (Color){60, 54, 46, 230});
            DrawRectangleLinesEx(reopenRect, 1.0f, (Color){160, 130, 95, 220});
            DrawText("Settlement", (int)reopenRect.x + 36, (int)reopenRect.y + 7, 12, (Color){232, 214, 188, 255});
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !quickActionClicked && currentMenu == MENU_NONE && CheckCollisionPointRec(mouse, reopenRect)) {
                showSettlementPanel = true;
                quickActionClicked = true;
            }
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
        
        // Draw settlement stats panel
        SettlementStats stats = {
            hutCount, gathererCount, campfireCount, roadCount, mineCount, workshopCount,
            workingGatherers, villagerCount, population
        };
        if (showSettlementPanel) {
            DrawSettlementStatsPanel(stats, buildMode, SCREEN_WIDTH, SCREEN_HEIGHT);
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
                else if (onboardingStep == 4) hint = "Hint: Keep Metal flowing to feed Workshops. [H]=Hide hints";
                else if (onboardingStep == 5) hint = "Hint: Reach Medieval Age and place a Barracks. [H]=Hide hints";
                else if (onboardingStep == 6) hint = "Hint: Train militia, then use C/X/TAB for combat control. [H]=Hide hints";
                else if (onboardingStep == 7) hint = "Hint: Build a Monument and push toward Coronation. [H]=Hide hints";
            }
            DrawOnboardingHint(hint, SCREEN_WIDTH, SCREEN_HEIGHT);
        }
        if (currentMenu == MENU_NONE && !showAgeUpScreen) {
            const ObjectiveChainDefinition *activeChain = &kObjectiveChains[objectiveChainIndex];
            const ObjectiveChainStep *activeStep = &activeChain->steps[objectiveStepIndex];
            int progressValue = GetObjectiveMetricValue(activeStep->metric, goods, stability, metal, &combat);
            if (objectiveChainFinished) {
                DrawOnboardingHint(TextFormat("Objective Chain: %s complete [O]=Switch path", activeChain->name), SCREEN_WIDTH, SCREEN_HEIGHT - 34);
            } else {
                const char *stepState = objectiveStepComplete ? " *DONE* [O]=Advance" : " [O]=Switch path";
                DrawOnboardingHint(TextFormat("Objective Chain %s %d/%d: %s (%d/%d)%s", activeChain->name, objectiveStepIndex + 1, activeChain->stepCount, activeStep->title, progressValue, activeStep->target, stepState), SCREEN_WIDTH, SCREEN_HEIGHT - 34);
            }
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
        DrawGameBottomBar(food, wood, stone, metal, storageCap, stability,
                         combat.militia_count, combat.barbarian_count, combat.wave_count,
                         waveTypeText,
                         advancedFarming, farmingResearch,
                         metalworking, metalResearch,
                         defense, defenseResearch,
                         ore, goods,
                         smelterOutput, workshopOutput,
                         smelterBlocked, workshopBlocked,
                         smelterUpgradeLevel, workshopUpgradeLevel, tavernUpgradeLevel, barracksUpgradeLevel,
                         workPolicy, emergencyFoodPolicy,
                         combat.rally_active, combat.defense_active, combat.target_priority,
                         currentAge, SCREEN_WIDTH, SCREEN_HEIGHT);
        
        // Draw menu system
        if (currentMenu == MENU_DIFFICULTY) {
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
                if (!CheckCollisionPointRec(mouse, panelRect) || CheckCollisionPointRec(mouse, closeRect)) {
                    currentMenu = MENU_NONE;
                }
            }
        } else if (currentMenu == MENU_SAVE) {
            DrawSaveLoadMenu(SCREEN_WIDTH, SCREEN_HEIGHT);
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !quickActionClicked) {
                Rectangle panelRect = GetMenuPanelRect(MENU_SAVE, SCREEN_WIDTH, SCREEN_HEIGHT);
                Rectangle closeRect = GetMenuCloseRect(MENU_SAVE, SCREEN_WIDTH, SCREEN_HEIGHT);
                int panelW = (int)panelRect.width;
                int panelX = (int)panelRect.x;
                int panelY = (int)panelRect.y;
                if (!CheckCollisionPointRec(mouse, panelRect) || CheckCollisionPointRec(mouse, closeRect)) {
                    currentMenu = MENU_NONE;
                } else {
                    int colWidth = (panelW - 60) / 2;
                    int col1X = panelX + 20;
                    int col2X = panelX + 20 + colWidth + 20;
                    int contentY = panelY + 65;
                    int slotY = contentY + 40;
                    int slotSpacing = 50;
                    for (int i = 0; i < 5; i++) {
                        Rectangle saveSlot = {(float)col1X, (float)(slotY + i * slotSpacing), (float)colWidth, 40.0f};
                        Rectangle loadSlot = {(float)col2X, (float)(slotY + i * slotSpacing), (float)colWidth, 40.0f};
                        if (CheckCollisionPointRec(mouse, saveSlot)) {
                            SaveGameToSlot(i);
                            currentMenu = MENU_NONE;
                            snprintf(statusMessage, sizeof(statusMessage), "Game saved to slot %d", i + 1);
                            statusTimer = 2.0f;
                            break;
                        }
                        if (CheckCollisionPointRec(mouse, loadSlot)) {
                            LoadGameFromSlot(i);
                            currentMenu = MENU_NONE;
                            snprintf(statusMessage, sizeof(statusMessage), "Game loaded from slot %d", i + 1);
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
