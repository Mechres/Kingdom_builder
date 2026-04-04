#include "raylib.h"
#include "sim.h"
#include "render.h"
#include "ui.h"
#include "audio.h"
#include "save.h"
#include "combat.h"
#include "config.h"
#include "balance.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#define SCREEN_WIDTH 1280
#define SCREEN_HEIGHT 720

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
    int objectiveType = 0; // 0=goods, 1=stability, 2=militia
    int objectiveTarget = 30;
    int objectiveRewardGoods = 6;
    bool objectiveComplete = false;
    float eventFoodMult = 1.0f;
    float eventOreMult = 1.0f;
    float eventStabilityDelta = 0.0f;
    float eventEffectTimer = 0.0f;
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
    float farmingResearch = 0.0f;    // Progress 0-100
    float metalResearch = 0.0f;
    float defenseResearch = 0.0f;
    float logisticsResearch = 0.0f;
    float commandResearch = 0.0f;
    const float RESEARCH_COST = 500.0f;  // Metal cost for research per 10 seconds
    
    char statusMessage[96] = "Press ESC to open menu system. (Ctrl+Q to quit)";
    float statusTimer = 5.0f;
    bool isStarving = false;
    float stability = 50.0f;
    bool canAdvance = false;
    bool showAgeUpScreen = false;
    bool hasWon = false;
    bool shouldQuit = false;  // Custom quit flag instead of relying on WindowShouldClose() for ESC
    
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
    bool onboardingDismissed = false;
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
                snprintf(statusMessage, sizeof(statusMessage), "Difficulty: EASY - Game is more forgiving. Starting campfire provided!");
                statusTimer = 3.0f;
                // Easy mode: Place a starting campfire at center of map for comfort
                campfires[EASY_MODE_START_CAMPFIRE_X][EASY_MODE_START_CAMPFIRE_Y] = true;
            } else if (IsKeyPressed(KEY_TWO)) {
                gameDifficulty = DIFFICULTY_NORMAL;
                difficultyModifier = DIFFICULTY_NORMAL_MODIFIER;
                currentMenu = MENU_NONE;
                snprintf(statusMessage, sizeof(statusMessage), "Difficulty: NORMAL - Balanced challenge");
                statusTimer = 3.0f;
            } else if (IsKeyPressed(KEY_THREE)) {
                gameDifficulty = DIFFICULTY_HARD;
                difficultyModifier = DIFFICULTY_HARD_MODIFIER;
                currentMenu = MENU_NONE;
                snprintf(statusMessage, sizeof(statusMessage), "Difficulty: HARD - Intense challenge");
                statusTimer = 3.0f;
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
                    snprintf(statusMessage, sizeof(statusMessage), "Difficulty: EASY - Game is more forgiving. Starting campfire provided!");
                    statusTimer = 3.0f;
                    campfires[EASY_MODE_START_CAMPFIRE_X][EASY_MODE_START_CAMPFIRE_Y] = true;
                } else if (CheckCollisionPointRec(menuMouse, normalRect)) {
                    gameDifficulty = DIFFICULTY_NORMAL;
                    difficultyModifier = DIFFICULTY_NORMAL_MODIFIER;
                    currentMenu = MENU_NONE;
                    snprintf(statusMessage, sizeof(statusMessage), "Difficulty: NORMAL - Balanced challenge");
                    statusTimer = 3.0f;
                } else if (CheckCollisionPointRec(menuMouse, hardRect)) {
                    gameDifficulty = DIFFICULTY_HARD;
                    difficultyModifier = DIFFICULTY_HARD_MODIFIER;
                    currentMenu = MENU_NONE;
                    snprintf(statusMessage, sizeof(statusMessage), "Difficulty: HARD - Intense challenge");
                    statusTimer = 3.0f;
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
                snprintf(tileTip, sizeof(tileTip), "Tavern: converts food to stability");
            } else if (smelters[hoverGx][hoverGy]) {
                showTileTip = true;
                snprintf(tileTip, sizeof(tileTip), "Smelter: ore + wood -> metal");
            } else if (barracks[hoverGx][hoverGy]) {
                showTileTip = true;
                snprintf(tileTip, sizeof(tileTip), "Barracks: trains militia over time");
            } else if (monuments[hoverGx][hoverGy]) {
                showTileTip = true;
                snprintf(tileTip, sizeof(tileTip), "Monument: progress Coronation with goods");
            } else if (workshops[hoverGx][hoverGy]) {
                showTileTip = true;
                snprintf(tileTip, sizeof(tileTip), "Workshop: +stability, consumes metal");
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
                snprintf(statusMessage, sizeof(statusMessage), "Cannot build here: tile already occupied");
                statusTimer = 1.7f;
            } else if (placeRule == PLACE_BLOCKED_VILLAGER) {
                snprintf(statusMessage, sizeof(statusMessage), "Cannot build here: villager in the way");
                statusTimer = 1.7f;
            } else if (placeRule == PLACE_CAMPFIRE_TOO_CLOSE) {
                snprintf(statusMessage, sizeof(statusMessage), "Cannot build campfire: too close to another campfire");
                statusTimer = 1.7f;
            }
        }
        if (!showAgeUpScreen && inBounds && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && currentMenu == MENU_NONE) {
            int gx = (int)hovered.x;
            int gy = (int)hovered.y;
            if (huts[gx][gy]) {
                huts[gx][gy] = false;
                PlayRemoveSound();
                snprintf(statusMessage, sizeof(statusMessage), "Removed hut");
                statusTimer = 2.0f;
            } else if (gatherers[gx][gy]) {
                gatherers[gx][gy] = false;
                PlayRemoveSound();
                snprintf(statusMessage, sizeof(statusMessage), "Removed gatherer hut");
                statusTimer = 2.0f;
            } else if (campfires[gx][gy]) {
                campfires[gx][gy] = false;
                PlayRemoveSound();
                snprintf(statusMessage, sizeof(statusMessage), "Removed campfire");
                statusTimer = 2.0f;
            } else if (roads[gx][gy]) {
                roads[gx][gy] = false;
                PlayRemoveSound();
                snprintf(statusMessage, sizeof(statusMessage), "Removed road");
                statusTimer = 1.7f;
            } else if (mines[gx][gy]) {
                mines[gx][gy] = false;
                PlayRemoveSound();
                snprintf(statusMessage, sizeof(statusMessage), "Removed mine");
                statusTimer = 1.7f;
            } else if (workshops[gx][gy]) {
                workshops[gx][gy] = false;
                PlayRemoveSound();
                snprintf(statusMessage, sizeof(statusMessage), "Removed workshop");
                statusTimer = 1.7f;
            } else if (taverns[gx][gy]) {
                taverns[gx][gy] = false;
                PlayRemoveSound();
                snprintf(statusMessage, sizeof(statusMessage), "Removed tavern");
                statusTimer = 1.7f;
            } else if (smelters[gx][gy]) {
                smelters[gx][gy] = false;
                PlayRemoveSound();
                snprintf(statusMessage, sizeof(statusMessage), "Removed smelter");
                statusTimer = 1.7f;
            } else if (barracks[gx][gy]) {
                barracks[gx][gy] = false;
                PlayRemoveSound();
                snprintf(statusMessage, sizeof(statusMessage), "Removed barracks");
                statusTimer = 1.7f;
            } else if (monuments[gx][gy]) {
                monuments[gx][gy] = false;
                PlayRemoveSound();
                hasWon = false;
                snprintf(statusMessage, sizeof(statusMessage), "Removed monument");
                statusTimer = 1.7f;
            }
        }

        if (!showAgeUpScreen && canAdvance && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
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
            int panelW = 420;
            int panelH = 340;
            int panelX = (SCREEN_WIDTH - panelW) / 2;
            int panelY = (SCREEN_HEIGHT - panelH) / 2;
            Rectangle panelRect = {(float)panelX, (float)panelY, (float)panelW, (float)panelH};
            int optionY = panelY + 70;
            int optionSpacing = 60;
            Rectangle saveRect = {(float)(panelX + 20), (float)(optionY - 6), (float)(panelW - 40), 44.0f};
            Rectangle settingsRect = {(float)(panelX + 20), (float)(optionY + optionSpacing - 6), (float)(panelW - 40), 44.0f};
            Rectangle resumeRect = {(float)(panelX + 20), (float)(optionY + optionSpacing * 2 - 6), (float)(panelW - 40), 44.0f};
            if (!CheckCollisionPointRec(mouse, panelRect)) {
                currentMenu = MENU_NONE;
            } else if (CheckCollisionPointRec(mouse, saveRect)) {
                currentMenu = MENU_SAVE;
            } else if (CheckCollisionPointRec(mouse, settingsRect)) {
                currentMenu = MENU_SETTINGS;
            } else if (CheckCollisionPointRec(mouse, resumeRect)) {
                currentMenu = MENU_NONE;
            }
        }
        
        // Handle research activation from RESEARCH menu (1-3 keys)
        if (currentMenu == MENU_RESEARCH) {
            if (IsKeyPressed(KEY_ONE) && currentAge >= AGE_BRONZE && advancedFarming == 0) {
                advancedFarming = 1;
                currentMenu = MENU_NONE;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Advanced Farming research");
                statusTimer = 2.0f;
            }
            if (IsKeyPressed(KEY_TWO) && currentAge >= AGE_BRONZE && metalworking == 0) {
                metalworking = 1;
                currentMenu = MENU_NONE;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Metalworking research");
                statusTimer = 2.0f;
            }
            if (IsKeyPressed(KEY_THREE) && currentAge >= AGE_MEDIEVAL && defense == 0) {
                defense = 1;
                currentMenu = MENU_NONE;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Defense research");
                statusTimer = 2.0f;
            }
            if (IsKeyPressed(KEY_FOUR) && currentAge >= AGE_IRON && logistics == 0) {
                logistics = 1;
                currentMenu = MENU_NONE;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Logistics research");
                statusTimer = 2.0f;
            }
            if (IsKeyPressed(KEY_FIVE) && currentAge >= AGE_MEDIEVAL && commandDrills == 0) {
                commandDrills = 1;
                currentMenu = MENU_NONE;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Command Drills research");
                statusTimer = 2.0f;
            }
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !quickActionClicked) {
                int panelW = 450;
                int panelH = 410;
                int panelX = (SCREEN_WIDTH - panelW) / 2;
                int panelY = (SCREEN_HEIGHT - panelH) / 2;
                Rectangle panelRect = {(float)panelX, (float)panelY, (float)panelW, (float)panelH};
                Rectangle closeRect = {(float)(panelX + panelW - 38), (float)(panelY + 10), 24.0f, 24.0f};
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
                }
            }
            for (int i = 0; i < MAX_VILLAGERS; i++) {
                villagers[i] = (Villager){0};
            }
            food = 20;
            wood = 18;
            stone = 10;
            metal = 0;
            tickCount = 0;
            tickAccumulator = 0.0f;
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
            logisticsResearch = 0.0f;
            commandResearch = 0.0f;
            objectiveType = 0;
            objectiveTarget = 30;
            objectiveRewardGoods = 6;
            objectiveComplete = false;
            monumentProgress = 0;
            hasCoronation = false;
            currentAge = AGE_STONE;
            canAdvance = false;
            showAgeUpScreen = false;
            snprintf(statusMessage, sizeof(statusMessage), "Game reset!");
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
                seasonTimer = 0.0f;
                currentSeason = SEASON_SPRING;
            } else {
                const char *err = GetLastSaveError();
                snprintf(statusMessage, sizeof(statusMessage), "Load failed: %s", (err && err[0]) ? err : "Unknown save error");
                statusTimer = 2.0f;
            }
        }

        // Research input: P for farming, M for metalworking, D for defense
        if (!showAgeUpScreen && currentMenu == MENU_NONE) {
            if (IsKeyPressed(KEY_P) && currentAge >= AGE_BRONZE && advancedFarming == 0) {
                advancedFarming = 1;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Advanced Farming research");
                statusTimer = 2.0f;
            }
            if (IsKeyPressed(KEY_M) && currentAge >= AGE_BRONZE && metalworking == 0) {
                metalworking = 1;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Metalworking research");
                statusTimer = 2.0f;
            }
            if (IsKeyPressed(KEY_D) && currentAge >= AGE_MEDIEVAL && defense == 0) {
                defense = 1;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Defense research");
                statusTimer = 2.0f;
            }
            if (IsKeyPressed(KEY_L) && currentAge >= AGE_IRON && logistics == 0) {
                logistics = 1;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Logistics research");
                statusTimer = 2.0f;
            }
            if (IsKeyPressed(KEY_K) && currentAge >= AGE_MEDIEVAL && commandDrills == 0) {
                commandDrills = 1;
                snprintf(statusMessage, sizeof(statusMessage), "Started: Command Drills research");
                statusTimer = 2.0f;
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
            }
            if (IsKeyPressed(KEY_X)) {
                combat.defense_active = !combat.defense_active;
                snprintf(statusMessage, sizeof(statusMessage), "Defense zone: %s (Alt+click map to set)", combat.defense_active ? "ON" : "OFF");
                statusTimer = 1.7f;
            }
            if (IsKeyPressed(KEY_TAB)) {
                combat.target_priority = (combat.target_priority + 1) % 3;
                const char *prio = (combat.target_priority == 1) ? "Weakest" : (combat.target_priority == 2) ? "Strongest" : "Nearest";
                snprintf(statusMessage, sizeof(statusMessage), "Target priority: %s", prio);
                statusTimer = 1.7f;
            }
            if (IsKeyPressed(KEY_O)) {
                if (objectiveComplete) {
                    objectiveType = (objectiveType + 1) % 3;
                    if (objectiveType == 0) {
                        objectiveTarget = 40;
                        objectiveRewardGoods = 8;
                    } else if (objectiveType == 1) {
                        objectiveTarget = 80;
                        objectiveRewardGoods = 10;
                    } else {
                        objectiveTarget = 18;
                        objectiveRewardGoods = 12;
                    }
                    objectiveComplete = false;
                    snprintf(statusMessage, sizeof(statusMessage), "New objective activated.");
                    statusTimer = 1.8f;
                } else {
                    snprintf(statusMessage, sizeof(statusMessage), "Current objective still active.");
                    statusTimer = 1.6f;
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
            } else if (IsKeyDown(KEY_LEFT_ALT) && combat.defense_active) {
                combat.defense_x = hovered.x;
                combat.defense_y = hovered.y;
                commandClickConsumed = true;
                snprintf(statusMessage, sizeof(statusMessage), "Defense zone center set (%.0f, %.0f)", hovered.x, hovered.y);
                statusTimer = 1.7f;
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

        if (!onboardingDismissed) {
            if (onboardingStep < 1 && hasGatherer) onboardingStep = 1;
            if (onboardingStep < 2 && currentAge >= AGE_BRONZE) onboardingStep = 2;
            if (onboardingStep < 3 && hasMine) onboardingStep = 3;
            if (onboardingStep < 4 && currentAge >= AGE_IRON) onboardingStep = 4;
            if (onboardingStep < 5 && hasWorkshop) onboardingStep = 5;
            if (onboardingStep < 6 && currentAge >= AGE_MEDIEVAL) onboardingStep = 6;
            if (onboardingStep < 7 && hasBarracks && hasMilitia) onboardingStep = 7;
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
            int gatherersInForest = 0;
            for (int i = 0; i < MAX_VILLAGERS; i++) {
                if (villagers[i].active && villagers[i].hasJob) {
                    // Check if villager is near a gatherer building
                    if (gatherers[(int)villagers[i].jobX][(int)villagers[i].jobY]) {
                        // Check if that tile is in a forest
                        if (forests[(int)villagers[i].jobX][(int)villagers[i].jobY]) {
                            gatherersInForest++;
                        }
                    }
                }
            }
            if (gatherersInForest > 0) {
                // Apply forest bonus to all food production
                forestBonus = FOREST_FOOD_BONUS;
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
            if (oreProduction < 0) oreProduction = 0;
            ore += oreProduction;

            // Smelter production: converts ore + wood into metal
            if (smelterCount > 0) {
                int smeltProduction = smelterCount;
                if (logistics == 2) {
                    smeltProduction += smelterCount / 2;
                }
                if (ore >= smeltProduction && wood >= smeltProduction) {
                    ore -= smeltProduction;
                    wood -= smeltProduction;
                    metal += smeltProduction * 3;
                    smelterOutput = smeltProduction * 3;
                    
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
                    int workshopDemand = workshopCount * 2;
                    if (metal >= workshopDemand) {
                        metal -= workshopDemand;
                        goods += workshopCount;
                        if (logistics == 2) goods += workshopCount / 2;
                        workshopOutput = workshopCount;
                    } else {
                        workshopBlocked = true;
                    }
                }
            }

            // Tavern service: consumes food to produce stability and small goods
            if (tavernCount > 0 && food >= tavernCount) {
                food -= tavernCount;
                tavernOutput = tavernCount;
                stability += tavernCount * 0.8f;
                if (tickCount % 3 == 0) {
                    goods += tavernCount / 2;
                }
            }
             
            // Barracks militia training (Medieval Age or later, 1 militia per 5 ticks per barracks)
            if (currentAge >= AGE_MEDIEVAL && barracksCount > 0) {
                if (tickCount % 5 == 0) {
                    for (int by = 0; by < MAP_H; by++) {
                        for (int bx = 0; bx < MAP_W; bx++) {
                            if (barracks[bx][by]) {
                                SpawnMilitia(&combat, bx, by);
                                barracksOutput++;
                            }
                        }
                    }
                }
            }
            // Research progress: costs metal per 10 seconds
            if (advancedFarming == 1) {
                farmingResearch += 10.0f;  // 10 points per tick = 100% in 10 seconds
                if (farmingResearch >= 100.0f) {
                    advancedFarming = 2;
                    snprintf(statusMessage, sizeof(statusMessage), "Advanced Farming complete! +20% food prod");
                    statusTimer = 3.0f;
                }
            }
            if (metalworking == 1) {
                metalResearch += 10.0f;
                if (metalResearch >= 100.0f) {
                    metalworking = 2;
                    snprintf(statusMessage, sizeof(statusMessage), "Metalworking complete! +30% metal prod");
                    statusTimer = 3.0f;
                }
            }
            if (defense == 1) {
                defenseResearch += 10.0f;
                if (defenseResearch >= 100.0f) {
                    defense = 2;
                    snprintf(statusMessage, sizeof(statusMessage), "Defense complete! Barracks stronger");
                    statusTimer = 3.0f;
                }
            }
            if (logistics == 1) {
                logisticsResearch += 10.0f;
                if (logisticsResearch >= 100.0f) {
                    logistics = 2;
                    snprintf(statusMessage, sizeof(statusMessage), "Logistics complete! +economy throughput");
                    statusTimer = 3.0f;
                }
            }
            if (commandDrills == 1) {
                commandResearch += 10.0f;
                if (commandResearch >= 100.0f) {
                    commandDrills = 2;
                    snprintf(statusMessage, sizeof(statusMessage), "Command Drills complete! Better militia readiness");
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
            if (!objectiveComplete) {
                int progressValue = 0;
                if (objectiveType == 0) progressValue = goods;
                else if (objectiveType == 1) progressValue = stability >= 0.0f ? (int)stability : 0;
                else if (objectiveType == 2) progressValue = combat.militia_count;
                if (progressValue >= objectiveTarget) {
                    objectiveComplete = true;
                    goods += objectiveRewardGoods;
                    snprintf(statusMessage, sizeof(statusMessage), "Objective complete! +%d goods (Press O)", objectiveRewardGoods);
                    statusTimer = 3.0f;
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
        ClearBackground((Color){241, 233, 214, 255});

        for (int y = 0; y < MAP_H; y++) {
            for (int x = 0; x < MAP_W; x++) {
                Vec2 p = GridToScreen(x, y, zoom, camOffset);
                float tw = TILE_W * zoom;
                float th = TILE_H * zoom;

                Color fill = (Color){206, 189, 160, 255};
                Color border = (Color){146, 122, 92, 255};

                if ((int)hovered.x == x && (int)hovered.y == y && inBounds) {
                    fill = (Color){229, 208, 170, 255};
                }

                // Forest tiles - darker green background
                if (forests[x][y]) {
                    fill = (Color){134, 156, 102, 255};  // Muted forest green
                }

                if (gatherers[x][y]) {
                    fill = (Color){187, 214, 157, 255};
                }

                if (workshops[x][y]) {
                    fill = (Color){222, 198, 122, 255};
                }
                if (smelters[x][y]) {
                    fill = (Color){174, 133, 93, 255};
                }
                if (taverns[x][y]) {
                    fill = (Color){183, 116, 88, 255};
                }
                if (barracks[x][y]) {
                    fill = (Color){160, 95, 95, 255};
                }
                if (monuments[x][y]) {
                    fill = (Color){227, 198, 140, 255};
                }

                if (campfires[x][y]) {
                    fill = (Color){221, 176, 120, 255};
                }

                if (roads[x][y] && !huts[x][y] && !gatherers[x][y] && !campfires[x][y] && !mines[x][y] && !workshops[x][y]) {
                    fill = (Color){196, 180, 156, 255};
                }

                if (mines[x][y]) {
                    fill = (Color){169, 168, 180, 255};
                }

                DrawIsoTile(p.x, p.y, tw, th, fill, border);

                if (roads[x][y]) {
                    DrawLineEx((Vector2){p.x - tw * 0.20f, p.y}, (Vector2){p.x + tw * 0.20f, p.y}, 3.0f * zoom, (Color){130, 112, 90, 255});
                    DrawLineEx((Vector2){p.x, p.y - th * 0.20f}, (Vector2){p.x, p.y + th * 0.20f}, 3.0f * zoom, (Color){130, 112, 90, 255});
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
            Color previewFill = hoverValid ? (Color){120, 180, 120, 90} : (Color){200, 90, 90, 90};
            Color previewBorder = hoverValid ? (Color){60, 120, 60, 200} : (Color){140, 40, 40, 200};
            if (!hoverAffordable && hoverRule == PLACE_OK) {
                previewFill = (Color){210, 160, 90, 90};
                previewBorder = (Color){150, 95, 30, 200};
            }

            DrawIsoTile(p.x, p.y, tw, th, previewFill, previewBorder);

            if (buildMode == BUILD_HUT) {
                float hutW = tw * 0.32f;
                float hutH = th * 0.58f;
                Rectangle ghost = {p.x - hutW * 0.5f, p.y - hutH, hutW, hutH};
                DrawRectangleRounded(ghost, 0.2f, 4, (Color){181, 118, 72, 140});
                DrawRectangleLinesEx(ghost, 2.0f, (Color){96, 61, 33, 180});
            } else if (buildMode == BUILD_GATHERER) {
                float hutW = tw * 0.32f;
                float hutH = th * 0.58f;
                Rectangle ghost = {p.x - hutW * 0.5f, p.y - hutH, hutW, hutH};
                DrawRectangleRounded(ghost, 0.2f, 4, (Color){91, 140, 83, 140});
                DrawRectangleLinesEx(ghost, 2.0f, (Color){56, 88, 52, 180});
            } else if (buildMode == BUILD_CAMPFIRE) {
                Vector2 fireCenter = {p.x, p.y - th * 0.15f};
                DrawCircleV(fireCenter, tw * 0.12f, (Color){194, 97, 53, 140});
                DrawCircleLines((int)fireCenter.x, (int)fireCenter.y, tw * 0.12f, (Color){98, 47, 26, 180});
                DrawCircleV((Vector2){fireCenter.x, fireCenter.y - 4.0f * zoom}, tw * 0.05f, (Color){255, 214, 120, 150});
            } else if (buildMode == BUILD_ROAD) {
                DrawLineEx((Vector2){p.x - tw * 0.20f, p.y}, (Vector2){p.x + tw * 0.20f, p.y}, 3.0f * zoom, (Color){130, 112, 90, 210});
                DrawLineEx((Vector2){p.x, p.y - th * 0.20f}, (Vector2){p.x, p.y + th * 0.20f}, 3.0f * zoom, (Color){130, 112, 90, 210});
            } else if (buildMode == BUILD_MINE) {
                Rectangle mineGhost = {p.x - tw * 0.16f, p.y - th * 0.55f, tw * 0.32f, th * 0.50f};
                DrawRectangleRounded(mineGhost, 0.15f, 4, (Color){115, 121, 133, 150});
                DrawRectangleLinesEx(mineGhost, 2.0f, (Color){78, 82, 92, 180});
            } else if (buildMode == BUILD_WORKSHOP) {
                Rectangle workshopGhost = {p.x - tw * 0.17f, p.y - th * 0.58f, tw * 0.34f, th * 0.54f};
                DrawRectangleRounded(workshopGhost, 0.15f, 4, (Color){186, 161, 83, 150});
                DrawRectangleLinesEx(workshopGhost, 2.0f, (Color){112, 92, 46, 180});
            } else if (buildMode == BUILD_SMELTER) {
                Rectangle smelterGhost = {p.x - tw * 0.18f, p.y - th * 0.56f, tw * 0.36f, th * 0.52f};
                DrawRectangleRounded(smelterGhost, 0.15f, 4, (Color){174, 133, 93, 150});
                DrawRectangleLinesEx(smelterGhost, 2.0f, (Color){120, 82, 50, 180});
            } else if (buildMode == BUILD_TAVERN) {
                Rectangle tavernGhost = {p.x - tw * 0.18f, p.y - th * 0.56f, tw * 0.36f, th * 0.52f};
                DrawRectangleRounded(tavernGhost, 0.15f, 4, (Color){183, 116, 88, 150});
                DrawRectangleLinesEx(tavernGhost, 2.0f, (Color){130, 75, 55, 180});
            } else if (buildMode == BUILD_BARRACKS) {
                Rectangle barracksGhost = {p.x - tw * 0.19f, p.y - th * 0.58f, tw * 0.38f, th * 0.54f};
                DrawRectangleRounded(barracksGhost, 0.15f, 4, (Color){156, 91, 76, 150});
                DrawRectangleLinesEx(barracksGhost, 2.0f, (Color){96, 56, 46, 180});
            } else if (buildMode == BUILD_MONUMENT) {
                Rectangle monumentGhost = {p.x - tw * 0.25f, p.y - th * 0.70f, tw * 0.50f, th * 0.65f};
                DrawRectangleRounded(monumentGhost, 0.15f, 4, (Color){220, 180, 130, 150});
                DrawRectangleLinesEx(monumentGhost, 2.0f, (Color){160, 120, 70, 180});
            } else {
                Rectangle workshopGhost = {p.x - tw * 0.17f, p.y - th * 0.58f, tw * 0.34f, th * 0.54f};
                DrawRectangleRounded(workshopGhost, 0.15f, 4, (Color){186, 161, 83, 150});
                DrawRectangleLinesEx(workshopGhost, 2.0f, (Color){112, 92, 46, 180});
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
        
        // Draw main UI panels
        DrawResourcesPanel(food, wood, stone, metal, storageCap, stability, currentAge, currentSeason, SCREEN_WIDTH);
        
        // Draw quick action buttons (mouse-centric menu)
        DrawQuickActionButtons(quickButtons, mouse, SCREEN_WIDTH, SCREEN_HEIGHT);
        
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
        DrawSettlementStatsPanel(stats, buildMode, SCREEN_WIDTH, SCREEN_HEIGHT);
        
        // Draw status message
        DrawStatusMessage(statusMessage);
        
        if (!onboardingDismissed && currentMenu == MENU_NONE && !showAgeUpScreen) {
            const char *hint = NULL;
            if (onboardingStep == 0) hint = "Onboarding: Open BUILD and place a Gatherer to secure food income.";
            else if (onboardingStep == 1) hint = "Onboarding: Reach Bronze Age, then build a Mine for ore production.";
            else if (onboardingStep == 2) hint = "Onboarding: Build your first Mine to start industry.";
            else if (onboardingStep == 3) hint = "Onboarding: Reach Iron Age and add a Workshop for goods.";
            else if (onboardingStep == 4) hint = "Onboarding: Build a Workshop and keep Metal flowing.";
            else if (onboardingStep == 5) hint = "Onboarding: Reach Medieval Age and place a Barracks.";
            else if (onboardingStep == 6) hint = "Onboarding: Train militia, then use C/X/TAB for combat commands.";
            else if (onboardingStep == 7) hint = "Onboarding complete: Build Monument and reach Coronation with goods.";
            DrawOnboardingHint(hint, SCREEN_WIDTH, SCREEN_HEIGHT);
            if (IsKeyPressed(KEY_H)) {
                onboardingDismissed = true;
                snprintf(statusMessage, sizeof(statusMessage), "Onboarding hints hidden (press H to keep hidden this session).");
                statusTimer = 1.6f;
            }
        }
        if (currentMenu == MENU_NONE && !showAgeUpScreen) {
            const char *objName = "Goods Stockpile";
            int objValue = goods;
            if (objectiveType == 1) {
                objName = "High Stability";
                objValue = (int)stability;
            } else if (objectiveType == 2) {
                objName = "Militia Force";
                objValue = combat.militia_count;
            }
            DrawOnboardingHint(TextFormat("Objective: %s (%d/%d)%s [O]=Next", objName, objValue, objectiveTarget, objectiveComplete ? " *DONE*" : ""), SCREEN_WIDTH, SCREEN_HEIGHT - 34);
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
        DrawGameBottomBar(food, wood, stone, metal, storageCap, stability,
                         combat.militia_count, combat.barbarian_count, combat.wave_count,
                         advancedFarming, farmingResearch,
                         metalworking, metalResearch,
                         defense, defenseResearch,
                         ore, goods,
                         smelterOutput, workshopOutput,
                         smelterBlocked, workshopBlocked,
                         workPolicy, emergencyFoodPolicy,
                         combat.rally_active, combat.defense_active, combat.target_priority,
                         currentAge, SCREEN_WIDTH, SCREEN_HEIGHT);
        
        // Draw menu system
        if (currentMenu == MENU_DIFFICULTY) {
            DrawDifficultyMenu(SCREEN_WIDTH, SCREEN_HEIGHT);
        } else if (currentMenu == MENU_MAIN) {
            DrawMainMenu(SCREEN_WIDTH, SCREEN_HEIGHT);
        } else if (currentMenu == MENU_BUILD) {
            DrawBuildMenu(currentAge, buildMode, SCREEN_WIDTH, SCREEN_HEIGHT);
            
            // Handle mouse clicks on build menu items (but NOT on the same frame a button was clicked)
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !quickActionClicked) {
                int panelW = 520;
                int panelH = 450;
                int panelX = (SCREEN_WIDTH - panelW) / 2;
                int panelY = (SCREEN_HEIGHT - panelH) / 2;
                Rectangle panelRect = {(float)panelX, (float)panelY, (float)panelW, (float)panelH};
                Rectangle closeRect = {(float)(panelX + panelW - 38), (float)(panelY + 10), 24.0f, 24.0f};
                int itemX = panelX + 30;
                int itemY = panelY + 60;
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
                            snprintf(statusMessage, sizeof(statusMessage), "Selected: %s (click map to place, ESC to cancel)", selectedName);
                            statusTimer = 1.5f;
                            break;
                        }
                        itemY += itemSpacing;
                    }
                }
            }
        } else if (currentMenu == MENU_RESEARCH) {
            DrawResearchMenu(advancedFarming, metalworking, defense, logistics, commandDrills, currentAge, SCREEN_WIDTH, SCREEN_HEIGHT);
        } else if (currentMenu == MENU_SETTINGS) {
            DrawMenuSettings(SCREEN_WIDTH, SCREEN_HEIGHT);
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !quickActionClicked) {
                int panelW = 400;
                int panelH = 350;
                int panelX = (SCREEN_WIDTH - panelW) / 2;
                int panelY = (SCREEN_HEIGHT - panelH) / 2;
                Rectangle panelRect = {(float)panelX, (float)panelY, (float)panelW, (float)panelH};
                Rectangle closeRect = {(float)(panelX + panelW - 38), (float)(panelY + 10), 24.0f, 24.0f};
                if (!CheckCollisionPointRec(mouse, panelRect) || CheckCollisionPointRec(mouse, closeRect)) {
                    currentMenu = MENU_NONE;
                }
            }
        } else if (currentMenu == MENU_SAVE) {
            DrawSaveLoadMenu(SCREEN_WIDTH, SCREEN_HEIGHT);
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !quickActionClicked) {
                int panelW = 500;
                int panelH = 400;
                int panelX = (SCREEN_WIDTH - panelW) / 2;
                int panelY = (SCREEN_HEIGHT - panelH) / 2;
                Rectangle panelRect = {(float)panelX, (float)panelY, (float)panelW, (float)panelH};
                Rectangle closeRect = {(float)(panelX + panelW - 38), (float)(panelY + 10), 24.0f, 24.0f};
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
