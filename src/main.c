#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#define SCREEN_WIDTH 1280
#define SCREEN_HEIGHT 720

#define MAP_W 30
#define MAP_H 30

#define TILE_W 64.0f
#define TILE_H 32.0f

#define HUT_WOOD_COST 4
#define HUT_STONE_COST 2
#define GATHERER_WOOD_COST 2
#define GATHERER_STONE_COST 1
#define CAMPFIRE_WOOD_COST 6
#define CAMPFIRE_STONE_COST 3
#define ROAD_WOOD_COST 1
#define MINE_WOOD_COST 4
#define MINE_STONE_COST 4
#define TAVERN_WOOD_COST 5
#define TAVERN_STONE_COST 3
#define WORKSHOP_WOOD_COST 5
#define WORKSHOP_STONE_COST 3
#define WORKSHOP_METAL_COST 4
#define MAX_VILLAGERS 64

typedef enum {
    VILLAGER_HOME = 0,
    VILLAGER_WANDER = 1,
    VILLAGER_TRAVEL_WORK = 2,
    VILLAGER_WORK = 3,
    VILLAGER_RETURN_HOME = 4
} VillagerState;

typedef enum {
    BUILD_HUT = 0,
    BUILD_GATHERER = 1,
    BUILD_CAMPFIRE = 2,
    BUILD_ROAD = 3,
    BUILD_MINE = 4,
    BUILD_TAVERN = 5,
    BUILD_WORKSHOP = 6
} BuildMode;

typedef enum {
    AGE_STONE = 0,
    AGE_BRONZE = 1,
    AGE_IRON = 2
} Age;

typedef enum {
    PLACE_OK = 0,
    PLACE_BLOCKED_BUILDING = 1,
    PLACE_BLOCKED_VILLAGER = 2,
    PLACE_CAMPFIRE_TOO_CLOSE = 3
} PlaceRuleResult;

typedef struct {
    bool active;
    bool hasJob;
    int homeX;
    int homeY;
    int jobX;
    int jobY;
    float x;
    float y;
    float targetX;
    float targetY;
    float speed;
    float timer;
    VillagerState state;
} Villager;

static int CountHuts(bool huts[MAP_W][MAP_H]) {
    int count = 0;
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (huts[x][y]) count++;
        }
    }
    return count;
}

static int CountGatherers(bool gatherers[MAP_W][MAP_H]) {
    int count = 0;
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (gatherers[x][y]) count++;
        }
    }
    return count;
}

static int CountCampfires(bool campfires[MAP_W][MAP_H]) {
    int count = 0;
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (campfires[x][y]) count++;
        }
    }
    return count;
}

static int CountRoads(bool roads[MAP_W][MAP_H]) {
    int count = 0;
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (roads[x][y]) count++;
        }
    }
    return count;
}

static int CountMines(bool mines[MAP_W][MAP_H]) {
    int count = 0;
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (mines[x][y]) count++;
        }
    }
    return count;
}

static int CountWorkshops(bool workshops[MAP_W][MAP_H]) {
    int count = 0;
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (workshops[x][y]) count++;
        }
    }
    return count;
}

static int CountVillagersAtHome(Villager villagers[MAX_VILLAGERS], int homeX, int homeY) {
    int count = 0;
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        if (villagers[i].active && villagers[i].homeX == homeX && villagers[i].homeY == homeY) {
            count++;
        }
    }
    return count;
}

static int CountWorkersAtGatherers(Villager villagers[MAX_VILLAGERS]) {
    int count = 0;
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        if (villagers[i].active && villagers[i].hasJob && villagers[i].state == VILLAGER_WORK) {
            count++;
        }
    }
    return count;
}

static bool IsVillagerOnTile(Villager villagers[MAX_VILLAGERS], int gx, int gy) {
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        if (!villagers[i].active) {
            continue;
        }

        int villagerTileX = (int)floorf(villagers[i].x);
        int villagerTileY = (int)floorf(villagers[i].y);
        if (villagerTileX == gx && villagerTileY == gy) {
            return true;
        }
    }

    return false;
}

static PlaceRuleResult ValidatePlacement(
    BuildMode buildMode,
    int gx,
    int gy,
    bool huts[MAP_W][MAP_H],
    bool gatherers[MAP_W][MAP_H],
    bool campfires[MAP_W][MAP_H],
    bool roads[MAP_W][MAP_H],
    bool mines[MAP_W][MAP_H],
    bool workshops[MAP_W][MAP_H],
    Villager villagers[MAX_VILLAGERS]
) {
    if (huts[gx][gy] || gatherers[gx][gy] || campfires[gx][gy] || roads[gx][gy] || mines[gx][gy] || workshops[gx][gy]) {
        return PLACE_BLOCKED_BUILDING;
    }

    if (IsVillagerOnTile(villagers, gx, gy)) {
        return PLACE_BLOCKED_VILLAGER;
    }

    // Campfires reserve nearby space to prevent stacking visual/simulation overlap.
    if (buildMode == BUILD_CAMPFIRE) {
        for (int y = gy - 1; y <= gy + 1; y++) {
            for (int x = gx - 1; x <= gx + 1; x++) {
                if (x < 0 || y < 0 || x >= MAP_W || y >= MAP_H) {
                    continue;
                }
                if (campfires[x][y]) {
                    return PLACE_CAMPFIRE_TOO_CLOSE;
                }
            }
        }
    }

    return PLACE_OK;
}

static int FindAvailableHut(bool huts[MAP_W][MAP_H], Villager villagers[MAX_VILLAGERS]) {
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (huts[x][y] && CountVillagersAtHome(villagers, x, y) < 2) {
                return y * MAP_W + x;
            }
        }
    }

    return -1;
}

static int ClampInt(int value, int minValue, int maxValue) {
    if (value < minValue) {
        return minValue;
    }
    if (value > maxValue) {
        return maxValue;
    }
    return value;
}

static int FindFreeVillager(Villager villagers[MAX_VILLAGERS]) {
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        if (villagers[i].active && !villagers[i].hasJob) {
            return i;
        }
    }

    return -1;
}

static void PickWanderTarget(Villager *villager) {
    int offsetX = GetRandomValue(-4, 4);
    int offsetY = GetRandomValue(-4, 4);
    if (offsetX == 0 && offsetY == 0) {
        offsetX = 2;
    }

    int targetX = ClampInt(villager->homeX + offsetX, 0, MAP_W - 1);
    int targetY = ClampInt(villager->homeY + offsetY, 0, MAP_H - 1);

    villager->targetX = (float)targetX + 0.5f;
    villager->targetY = (float)targetY + 0.5f;
}

static void SpawnVillager(Villager villagers[MAX_VILLAGERS], int homeX, int homeY) {
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        if (!villagers[i].active) {
            villagers[i].active = true;
            villagers[i].hasJob = false;
            villagers[i].homeX = homeX;
            villagers[i].homeY = homeY;
            villagers[i].jobX = -1;
            villagers[i].jobY = -1;
            villagers[i].x = (float)homeX + 0.5f;
            villagers[i].y = (float)homeY + 0.5f;
            villagers[i].targetX = villagers[i].x;
            villagers[i].targetY = villagers[i].y;
            villagers[i].speed = 1.35f;
            villagers[i].timer = 0.6f;
            villagers[i].state = VILLAGER_HOME;
            return;
        }
    }
}

static void AssignGathererJobs(Villager villagers[MAX_VILLAGERS], bool gatherers[MAP_W][MAP_H]) {
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (!gatherers[x][y]) {
                continue;
            }

            bool occupied = false;
            for (int i = 0; i < MAX_VILLAGERS; i++) {
                if (villagers[i].active && villagers[i].hasJob && villagers[i].jobX == x && villagers[i].jobY == y) {
                    occupied = true;
                    break;
                }
            }

            if (occupied) {
                continue;
            }

            int villagerIndex = FindFreeVillager(villagers);
            if (villagerIndex >= 0) {
                villagers[villagerIndex].hasJob = true;
                villagers[villagerIndex].jobX = x;
                villagers[villagerIndex].jobY = y;
                villagers[villagerIndex].targetX = (float)x + 0.5f;
                villagers[villagerIndex].targetY = (float)y + 0.5f;
                villagers[villagerIndex].state = VILLAGER_TRAVEL_WORK;
                villagers[villagerIndex].timer = 0.0f;
            }
        }
    }
}

static void UpdateVillagers(Villager villagers[MAX_VILLAGERS], float dt) {
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        if (!villagers[i].active) {
            continue;
        }

        float dx = villagers[i].targetX - villagers[i].x;
        float dy = villagers[i].targetY - villagers[i].y;
        float dist = sqrtf(dx * dx + dy * dy);
        if (dist > 0.001f) {
            float step = villagers[i].speed * dt;
            if (step >= dist) {
                villagers[i].x = villagers[i].targetX;
                villagers[i].y = villagers[i].targetY;
            } else {
                float moveX = dx / dist * step;
                float moveY = dy / dist * step;
                villagers[i].x += moveX;
                villagers[i].y += moveY;
            }
        }

        if (villagers[i].hasJob) {
            if (villagers[i].state == VILLAGER_TRAVEL_WORK) {
                float jobDx = villagers[i].targetX - villagers[i].x;
                float jobDy = villagers[i].targetY - villagers[i].y;
                if ((jobDx * jobDx + jobDy * jobDy) <= 0.01f) {
                    villagers[i].state = VILLAGER_WORK;
                    villagers[i].timer = 2.5f + (float)GetRandomValue(0, 2) * 0.5f;
                    villagers[i].targetX = (float)villagers[i].jobX + 0.5f;
                    villagers[i].targetY = (float)villagers[i].jobY + 0.5f;
                }
            } else if (villagers[i].state == VILLAGER_WORK) {
                villagers[i].timer -= dt;
                if (villagers[i].timer <= 0.0f) {
                    villagers[i].state = VILLAGER_RETURN_HOME;
                    villagers[i].targetX = (float)villagers[i].homeX + 0.5f;
                    villagers[i].targetY = (float)villagers[i].homeY + 0.5f;
                    villagers[i].timer = 0.0f;
                }
            } else if (villagers[i].state == VILLAGER_RETURN_HOME) {
                float homeDx = villagers[i].targetX - villagers[i].x;
                float homeDy = villagers[i].targetY - villagers[i].y;
                if ((homeDx * homeDx + homeDy * homeDy) <= 0.01f) {
                    villagers[i].state = VILLAGER_HOME;
                    villagers[i].timer = 0.8f + (float)GetRandomValue(0, 2) * 0.4f;
                }
            } else if (villagers[i].state == VILLAGER_HOME) {
                villagers[i].timer -= dt;
                if (villagers[i].timer <= 0.0f) {
                    villagers[i].state = VILLAGER_TRAVEL_WORK;
                    villagers[i].targetX = (float)villagers[i].jobX + 0.5f;
                    villagers[i].targetY = (float)villagers[i].jobY + 0.5f;
                }
            }
        } else {
        villagers[i].timer -= dt;
        if (villagers[i].timer <= 0.0f) {
            if (villagers[i].state == VILLAGER_HOME) {
                PickWanderTarget(&villagers[i]);
                villagers[i].state = VILLAGER_WANDER;
                villagers[i].timer = 3.0f + (float)GetRandomValue(0, 3);
            } else {
                villagers[i].targetX = (float)villagers[i].homeX + 0.5f;
                villagers[i].targetY = (float)villagers[i].homeY + 0.5f;
                villagers[i].state = VILLAGER_HOME;
                villagers[i].timer = 0.8f + (float)GetRandomValue(0, 2) * 0.4f;
            }
        }
        }
    }
}

typedef struct {
    float x;
    float y;
} Vec2;

static Vec2 GridToScreen(int gx, int gy, float zoom, Vec2 camOffset) {
    Vec2 p = {0};
    float isoX = (gx - gy) * (TILE_W * 0.5f);
    float isoY = (gx + gy) * (TILE_H * 0.5f);
    p.x = (isoX + camOffset.x) * zoom;
    p.y = (isoY + camOffset.y) * zoom;
    return p;
}

static Vector2 ScreenToGrid(float sx, float sy, float zoom, Vec2 camOffset) {
    float wx = sx / zoom - camOffset.x;
    float wy = sy / zoom - camOffset.y;

    float gx = (wx / (TILE_W * 0.5f) + wy / (TILE_H * 0.5f)) * 0.5f;
    float gy = (wy / (TILE_H * 0.5f) - wx / (TILE_W * 0.5f)) * 0.5f;

    return (Vector2){floorf(gx), floorf(gy)};
}

static void DrawIsoTile(float cx, float cy, float w, float h, Color fill, Color border) {
    Vector2 top = {cx, cy - h * 0.5f};
    Vector2 right = {cx + w * 0.5f, cy};
    Vector2 bottom = {cx, cy + h * 0.5f};
    Vector2 left = {cx - w * 0.5f, cy};

    DrawTriangle(top, right, left, fill);
    DrawTriangle(bottom, right, left, fill);

    DrawLineV(top, right, border);
    DrawLineV(right, bottom, border);
    DrawLineV(bottom, left, border);
    DrawLineV(left, top, border);
}

// Sound effects using raylib audio (simplified version)
// Note: Full audio synthesis will require WAV file loading or more advanced setup
static void PlayBuildSound(void) {
    // Placeholder for build sound - future: load from WAV file
    // Would use: PlaySound(buildSound);
}

static void PlayRemoveSound(void) {
    // Placeholder for remove sound - future: load from WAV file
    // Would use: PlaySound(removeSound);
}

static void PlayAgeUpSound(void) {
    // Placeholder for age-up fanfare sound - future: load from WAV file
    // Would use: PlaySound(ageUpSound);
}

// Save/Load system
const char *SAVE_FILE = "kingdom_builder_save.dat";

typedef struct {
    Age currentAge;
    int food, wood, stone, metal;
    float stability;
    bool huts[MAP_W][MAP_H];
    bool gatherers[MAP_W][MAP_H];
    bool campfires[MAP_W][MAP_H];
    bool roads[MAP_W][MAP_H];
    bool mines[MAP_W][MAP_H];
    bool workshops[MAP_W][MAP_H];
    Villager villagers[MAX_VILLAGERS];
} GameSaveData;

static bool SaveGame(Age age, int food, int wood, int stone, int metal, float stability,
                     bool huts[MAP_W][MAP_H], bool gatherers[MAP_W][MAP_H],
                     bool campfires[MAP_W][MAP_H], bool roads[MAP_W][MAP_H],
                     bool mines[MAP_W][MAP_H], bool workshops[MAP_W][MAP_H], Villager villagers[MAX_VILLAGERS]) {
    FILE *file = fopen(SAVE_FILE, "wb");
    if (!file) return false;

    GameSaveData data = {0};
    data.currentAge = age;
    data.food = food;
    data.wood = wood;
    data.stone = stone;
    data.metal = metal;
    data.stability = stability;
    memcpy(data.huts, huts, sizeof(data.huts));
    memcpy(data.gatherers, gatherers, sizeof(data.gatherers));
    memcpy(data.campfires, campfires, sizeof(data.campfires));
    memcpy(data.roads, roads, sizeof(data.roads));
    memcpy(data.mines, mines, sizeof(data.mines));
    memcpy(data.workshops, workshops, sizeof(data.workshops));
    memcpy(data.villagers, villagers, sizeof(data.villagers));

    fwrite(&data, sizeof(GameSaveData), 1, file);
    fclose(file);
    return true;
}

static bool LoadGame(Age *age, int *food, int *wood, int *stone, int *metal, float *stability,
                     bool huts[MAP_W][MAP_H], bool gatherers[MAP_W][MAP_H],
                     bool campfires[MAP_W][MAP_H], bool roads[MAP_W][MAP_H],
                     bool mines[MAP_W][MAP_H], bool workshops[MAP_W][MAP_H], Villager villagers[MAX_VILLAGERS]) {
    FILE *file = fopen(SAVE_FILE, "rb");
    if (!file) return false;

    GameSaveData data;
    size_t read = fread(&data, sizeof(GameSaveData), 1, file);
    fclose(file);

    if (read != 1) return false;

    *age = data.currentAge;
    *food = data.food;
    *wood = data.wood;
    *stone = data.stone;
    *metal = data.metal;
    *stability = data.stability;
    memcpy(huts, data.huts, sizeof(data.huts));
    memcpy(gatherers, data.gatherers, sizeof(data.gatherers));
    memcpy(campfires, data.campfires, sizeof(data.campfires));
    memcpy(roads, data.roads, sizeof(data.roads));
    memcpy(mines, data.mines, sizeof(data.mines));
    memcpy(workshops, data.workshops, sizeof(data.workshops));
    memcpy(villagers, data.villagers, sizeof(data.villagers));

    return true;
}

int main(void) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Kingdom Builder - raylib starter");
    SetTargetFPS(60);

    bool huts[MAP_W][MAP_H] = {0};
    bool gatherers[MAP_W][MAP_H] = {0};
    bool campfires[MAP_W][MAP_H] = {0};
    bool roads[MAP_W][MAP_H] = {0};
    bool mines[MAP_W][MAP_H] = {0};
    bool workshops[MAP_W][MAP_H] = {0};

    Vec2 camOffset = {
        .x = SCREEN_WIDTH * 0.5f,
        .y = 120.0f
    };
    float zoom = 1.0f;

    int food = 20;
    int wood = 18;
    int stone = 10;
    int metal = 0;
    int tickCount = 0;
    float tickAccumulator = 0.0f;
    char statusMessage[96] = "Place huts to grow your settlement.";
    float statusTimer = 0.0f;
    bool isStarving = false;
    float stability = 50.0f;
    bool canAdvance = false;
    bool showAgeUpScreen = false;
    bool hasWon = false;
    Age currentAge = AGE_STONE;
    char ageUpTitle[64] = "Age Up Complete";
    char ageUpSubtitle[96] = "Welcome to the Bronze Age";
    Villager villagers[MAX_VILLAGERS] = {0};
    BuildMode buildMode = BUILD_HUT;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        float panSpeed = 500.0f * dt / zoom;
        if (!showAgeUpScreen && (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))) camOffset.x += panSpeed;
        if (!showAgeUpScreen && (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT))) camOffset.x -= panSpeed;
        if (!showAgeUpScreen && (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))) camOffset.y += panSpeed;
        if (!showAgeUpScreen && (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))) camOffset.y -= panSpeed;

        if (!showAgeUpScreen && IsKeyDown(KEY_E)) zoom += 1.2f * dt;
        if (!showAgeUpScreen && IsKeyDown(KEY_Q)) zoom -= 1.2f * dt;
        if (zoom < 0.35f) zoom = 0.35f;
        if (zoom > 2.5f) zoom = 2.5f;

        if (!showAgeUpScreen && IsKeyPressed(KEY_ONE)) {
            buildMode = BUILD_HUT;
            snprintf(statusMessage, sizeof(statusMessage), "Build mode: Hut");
            statusTimer = 1.5f;
        }
        if (!showAgeUpScreen && IsKeyPressed(KEY_TWO)) {
            buildMode = BUILD_GATHERER;
            snprintf(statusMessage, sizeof(statusMessage), "Build mode: Gatherer Hut");
            statusTimer = 1.5f;
        }
        if (!showAgeUpScreen && IsKeyPressed(KEY_THREE)) {
            buildMode = BUILD_CAMPFIRE;
            snprintf(statusMessage, sizeof(statusMessage), "Build mode: Campfire");
            statusTimer = 1.5f;
        }
        if (!showAgeUpScreen && IsKeyPressed(KEY_FOUR)) {
            buildMode = BUILD_ROAD;
            snprintf(statusMessage, sizeof(statusMessage), "Build mode: Road");
            statusTimer = 1.5f;
        }
        if (!showAgeUpScreen && IsKeyPressed(KEY_FIVE)) {
            buildMode = BUILD_MINE;
            snprintf(statusMessage, sizeof(statusMessage), "Build mode: Mine");
            statusTimer = 1.5f;
        }
        if (!showAgeUpScreen && IsKeyPressed(KEY_SIX)) {
            buildMode = BUILD_WORKSHOP;
            snprintf(statusMessage, sizeof(statusMessage), "Build mode: Workshop");
            statusTimer = 1.5f;
        }

        if (statusTimer > 0.0f) {
            statusTimer -= dt;
            if (statusTimer <= 0.0f) {
                statusMessage[0] = '\0';
            }
        }

        Vector2 mouse = GetMousePosition();
        Vector2 hovered = ScreenToGrid(mouse.x, mouse.y, zoom, camOffset);
        Rectangle hutButton = {28.0f, 150.0f, 96.0f, 28.0f};
        Rectangle gathererButton = {132.0f, 150.0f, 120.0f, 28.0f};
        Rectangle campfireButton = {260.0f, 150.0f, 106.0f, 28.0f};
        Rectangle roadButton = {374.0f, 150.0f, 88.0f, 28.0f};
        Rectangle mineButton = {470.0f, 150.0f, 76.0f, 28.0f};
        Rectangle workshopButton = {554.0f, 150.0f, 112.0f, 28.0f};
        Rectangle ageContinueButton = {SCREEN_WIDTH * 0.5f - 90.0f, SCREEN_HEIGHT * 0.5f + 66.0f, 180.0f, 40.0f};
        const char *menuTipTitle = NULL;
        const char *menuTipBody = NULL;
        bool clickedBuildMenu = false;
        bool inBounds = hovered.x >= 0 && hovered.y >= 0 && hovered.x < MAP_W && hovered.y < MAP_H;
        bool hoverAffordable = false;
        bool hoverValid = false;
        int hoverGx = (int)hovered.x;
        int hoverGy = (int)hovered.y;
        PlaceRuleResult hoverRule = PLACE_OK;
        bool showTileTip = false;
        char tileTip[128] = "";

        if (inBounds) {
            hoverRule = ValidatePlacement(buildMode, hoverGx, hoverGy, huts, gatherers, campfires, roads, mines, workshops, villagers);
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
            } else {
                hoverAffordable = (currentAge >= AGE_IRON && wood >= WORKSHOP_WOOD_COST && stone >= WORKSHOP_STONE_COST && metal >= WORKSHOP_METAL_COST);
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
                } else {
                    if (currentAge < AGE_IRON) {
                        snprintf(tileTip, sizeof(tileTip), "Requires Iron Age");
                    } else {
                        snprintf(tileTip, sizeof(tileTip), "Need %d wood, %d stone, and %d metal", WORKSHOP_WOOD_COST, WORKSHOP_STONE_COST, WORKSHOP_METAL_COST);
                    }
                }
            }
        }

        if (CheckCollisionPointRec(mouse, hutButton)) {
            menuTipTitle = "Hut";
            menuTipBody = "Cost: 4 wood, 2 stone | Houses 2 villagers";
        } else if (CheckCollisionPointRec(mouse, gathererButton)) {
            menuTipTitle = "Gatherer Hut";
            menuTipBody = "Cost: 3 wood, 1 stone | Produces food with workers";
        } else if (CheckCollisionPointRec(mouse, campfireButton)) {
            menuTipTitle = "Campfire";
            menuTipBody = "Cost: 6 wood, 3 stone | +1 food/tick and +30 storage";
        } else if (CheckCollisionPointRec(mouse, roadButton)) {
            menuTipTitle = "Road";
            menuTipBody = "Cost: 1 wood | Path tile for city planning";
        } else if (CheckCollisionPointRec(mouse, mineButton)) {
            menuTipTitle = "Mine";
            menuTipBody = "Bronze+ | Cost: 4 wood, 4 stone | Produces metal";
        } else if (CheckCollisionPointRec(mouse, workshopButton)) {
            menuTipTitle = "Workshop";
            menuTipBody = "Iron+ | Cost: 5 wood, 3 stone, 4 metal | Boosts stability";
        }

        if (!showAgeUpScreen && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (CheckCollisionPointRec(mouse, hutButton)) {
                buildMode = BUILD_HUT;
                snprintf(statusMessage, sizeof(statusMessage), "Build mode: Hut");
                statusTimer = 1.5f;
                clickedBuildMenu = true;
            } else if (CheckCollisionPointRec(mouse, gathererButton)) {
                buildMode = BUILD_GATHERER;
                snprintf(statusMessage, sizeof(statusMessage), "Build mode: Gatherer Hut");
                statusTimer = 1.5f;
                clickedBuildMenu = true;
            } else if (CheckCollisionPointRec(mouse, campfireButton)) {
                buildMode = BUILD_CAMPFIRE;
                snprintf(statusMessage, sizeof(statusMessage), "Build mode: Campfire");
                statusTimer = 1.5f;
                clickedBuildMenu = true;
            } else if (CheckCollisionPointRec(mouse, roadButton)) {
                buildMode = BUILD_ROAD;
                snprintf(statusMessage, sizeof(statusMessage), "Build mode: Road");
                statusTimer = 1.5f;
                clickedBuildMenu = true;
            } else if (CheckCollisionPointRec(mouse, mineButton)) {
                buildMode = BUILD_MINE;
                snprintf(statusMessage, sizeof(statusMessage), "Build mode: Mine");
                statusTimer = 1.5f;
                clickedBuildMenu = true;
            } else if (CheckCollisionPointRec(mouse, workshopButton)) {
                buildMode = BUILD_WORKSHOP;
                snprintf(statusMessage, sizeof(statusMessage), "Build mode: Workshop");
                statusTimer = 1.5f;
                clickedBuildMenu = true;
            }
        }

        if (!showAgeUpScreen && !clickedBuildMenu && inBounds && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            int gx = (int)hovered.x;
            int gy = (int)hovered.y;
            PlaceRuleResult placeRule = ValidatePlacement(buildMode, gx, gy, huts, gatherers, campfires, roads, mines, workshops, villagers);
            if (placeRule == PLACE_OK) {
                if (buildMode == BUILD_HUT) {
                    if (wood >= HUT_WOOD_COST && stone >= HUT_STONE_COST) {
                        huts[gx][gy] = true;
                        wood -= HUT_WOOD_COST;
                        stone -= HUT_STONE_COST;
                        PlayBuildSound();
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
                        snprintf(statusMessage, sizeof(statusMessage), "Built workshop: -%d wood, -%d stone, -%d metal", WORKSHOP_WOOD_COST, WORKSHOP_STONE_COST, WORKSHOP_METAL_COST);
                        statusTimer = 2.0f;
                    } else {
                        snprintf(statusMessage, sizeof(statusMessage), "Need %d wood, %d stone, and %d metal for a workshop", WORKSHOP_WOOD_COST, WORKSHOP_STONE_COST, WORKSHOP_METAL_COST);
                        statusTimer = 2.0f;
                    }
                }
            } else if (placeRule == PLACE_BLOCKED_BUILDING) {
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
        if (!showAgeUpScreen && inBounds && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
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
            } else {
                snprintf(statusMessage, sizeof(statusMessage), "No save file found");
                statusTimer = 2.0f;
            }
        }

        int hutCount = CountHuts(huts);
        int gathererCount = CountGatherers(gatherers);
        int campfireCount = CountCampfires(campfires);
        int roadCount = CountRoads(roads);
        int mineCount = CountMines(mines);
        int workshopCount = CountWorkshops(workshops);
        int population = hutCount * 2;
        int storageCap = 40 + hutCount * 5 + campfireCount * 30;

        if (!showAgeUpScreen) {
            UpdateVillagers(villagers, dt);
        }

        if (!showAgeUpScreen) {
            tickAccumulator += dt;
        }
        while (!showAgeUpScreen && tickAccumulator >= 1.0f) {
            tickAccumulator -= 1.0f;
            tickCount++;

            AssignGathererJobs(villagers, gatherers);

            int workingGatherers = CountWorkersAtGatherers(villagers);

            food += 1;
            wood += 1;
            if (currentAge >= AGE_BRONZE) {
                stone += 1;
            }

            food += workingGatherers * 3;
            food += campfireCount;
            metal += mineCount * 2;

            if (currentAge >= AGE_IRON) {
                metal -= workshopCount;
                if (metal < 0) {
                    metal = 0;
                }
            }

            int upkeep = hutCount / 2 + gathererCount;
            food -= upkeep;
            if (food < 0) food = 0;

            if (food > storageCap) food = storageCap;
            if (wood > storageCap) wood = storageCap;
            if (stone > storageCap) stone = storageCap;
            if (metal > storageCap) metal = storageCap;

            int villagerCount = 0;
            for (int i = 0; i < MAX_VILLAGERS; i++) {
                if (villagers[i].active) {
                    villagerCount++;
                }
            }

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
            } else {
                canAdvance = false;
            }

            // Check victory condition: reached Iron Age with thriving settlement
            if (!hasWon && currentAge == AGE_IRON && villagerCount >= 36 && stability >= 80.0f && workshopCount >= 1) {
                hasWon = true;
                snprintf(statusMessage, sizeof(statusMessage), "Your settlement has flourished into a grand civilization!");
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
                    food -= 1;
                }
            }

            if (food <= 0) {
                food = 0;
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

                if (gatherers[x][y]) {
                    fill = (Color){187, 214, 157, 255};
                }

                if (workshops[x][y]) {
                    fill = (Color){222, 198, 122, 255};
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
                    float hutW = tw * 0.35f;
                    float hutH = th * 0.65f;
                    Rectangle hut = {
                        p.x - hutW * 0.5f,
                        p.y - hutH,
                        hutW,
                        hutH
                    };
                    DrawRectangleRounded(hut, 0.2f, 4, (Color){181, 118, 72, 255});
                    DrawRectangleLinesEx(hut, 2.0f, (Color){96, 61, 33, 255});
                } else if (gatherers[x][y]) {
                    float hutW = tw * 0.35f;
                    float hutH = th * 0.65f;
                    Rectangle hut = {
                        p.x - hutW * 0.5f,
                        p.y - hutH,
                        hutW,
                        hutH
                    };
                    DrawRectangleRounded(hut, 0.2f, 4, (Color){91, 140, 83, 255});
                    DrawRectangleLinesEx(hut, 2.0f, (Color){56, 88, 52, 255});
                } else if (campfires[x][y]) {
                    Vector2 fireCenter = {p.x, p.y - th * 0.15f};
                    DrawCircleV(fireCenter, tw * 0.14f, (Color){194, 97, 53, 255});
                    DrawCircleLines((int)fireCenter.x, (int)fireCenter.y, tw * 0.14f, (Color){98, 47, 26, 255});
                    DrawCircleV((Vector2){fireCenter.x, fireCenter.y - 4.0f * zoom}, tw * 0.06f, (Color){255, 214, 120, 255});
                } else if (mines[x][y]) {
                    Rectangle mineBody = {p.x - tw * 0.16f, p.y - th * 0.60f, tw * 0.32f, th * 0.55f};
                    DrawRectangleRounded(mineBody, 0.15f, 4, (Color){115, 121, 133, 255});
                    DrawRectangleLinesEx(mineBody, 2.0f, (Color){78, 82, 92, 255});
                    DrawCircleV((Vector2){p.x - tw * 0.06f, p.y - th * 0.40f}, 3.0f * zoom, (Color){200, 214, 255, 255});
                    DrawCircleV((Vector2){p.x + tw * 0.05f, p.y - th * 0.48f}, 2.5f * zoom, (Color){165, 198, 255, 255});
                } else if (workshops[x][y]) {
                    Rectangle workshopBody = {p.x - tw * 0.17f, p.y - th * 0.62f, tw * 0.34f, th * 0.58f};
                    DrawRectangleRounded(workshopBody, 0.15f, 4, (Color){186, 161, 83, 255});
                    DrawRectangleLinesEx(workshopBody, 2.0f, (Color){112, 92, 46, 255});
                    DrawCircleV((Vector2){p.x - tw * 0.05f, p.y - th * 0.42f}, 3.0f * zoom, (Color){255, 241, 170, 255});
                    DrawCircleV((Vector2){p.x + tw * 0.05f, p.y - th * 0.50f}, 2.5f * zoom, (Color){214, 186, 92, 255});
                }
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
        }

        DrawRectangle(16, 16, 680, 232, (Color){255, 251, 242, 220});
        DrawRectangleLines(16, 16, 680, 232, (Color){125, 98, 72, 255});
        DrawText("Kingdom Builder - Starter", 28, 28, 22, (Color){67, 49, 35, 255});
        DrawText("1 Hut | 2 Gatherer Hut | 3 Campfire | 4 Road | 5 Mine | 6 Workshop | LMB place | RMB remove | R reset", 28, 58, 16, (Color){82, 66, 51, 255});
        DrawText(TextFormat("Food: %d/%d   Wood: %d/%d   Stone: %d/%d   Metal: %d/%d", food, storageCap, wood, storageCap, stone, storageCap, metal, storageCap), 28, 88, 16, (Color){82, 66, 51, 255});

        float stabilityBarWidth = 220.0f;
        float stabilityBarFill = (stability / 100.0f) * stabilityBarWidth;
        DrawRectangle(28, 118, (int)stabilityBarWidth, 12, (Color){200, 200, 200, 255});
        if (stability > 66.0f) {
            DrawRectangle(28, 118, (int)stabilityBarFill, 12, (Color){100, 180, 100, 255});
        } else if (stability > 33.0f) {
            DrawRectangle(28, 118, (int)stabilityBarFill, 12, (Color){200, 180, 80, 255});
        } else {
            DrawRectangle(28, 118, (int)stabilityBarFill, 12, (Color){200, 100, 80, 255});
        }
        DrawRectangleLines(28, 118, (int)stabilityBarWidth, 12, (Color){82, 66, 51, 255});
        DrawText(TextFormat("Stability: %.0f%%", stability), 258, 116, 14, (Color){82, 66, 51, 255});

        Color hutButtonFill = (buildMode == BUILD_HUT) ? (Color){181, 118, 72, 255} : (Color){220, 206, 184, 255};
        Color gathererButtonFill = (buildMode == BUILD_GATHERER) ? (Color){91, 140, 83, 255} : (Color){220, 206, 184, 255};
        Color campfireButtonFill = (buildMode == BUILD_CAMPFIRE) ? (Color){194, 97, 53, 255} : (Color){220, 206, 184, 255};
        Color roadButtonFill = (buildMode == BUILD_ROAD) ? (Color){142, 124, 102, 255} : (Color){220, 206, 184, 255};
        Color mineButtonFill = (buildMode == BUILD_MINE) ? (Color){115, 121, 133, 255} : (Color){220, 206, 184, 255};
        Color workshopButtonFill = (buildMode == BUILD_WORKSHOP) ? (Color){186, 161, 83, 255} : (Color){220, 206, 184, 255};

        DrawRectangleRounded(hutButton, 0.2f, 6, hutButtonFill);
        DrawRectangleRounded(gathererButton, 0.2f, 6, gathererButtonFill);
        DrawRectangleRounded(campfireButton, 0.2f, 6, campfireButtonFill);
        DrawRectangleRounded(roadButton, 0.2f, 6, roadButtonFill);
        DrawRectangleRounded(mineButton, 0.2f, 6, mineButtonFill);
        DrawRectangleRounded(workshopButton, 0.2f, 6, workshopButtonFill);
        DrawRectangleRoundedLines(hutButton, 0.2f, 6, (Color){96, 61, 33, 255});
        DrawRectangleRoundedLines(gathererButton, 0.2f, 6, (Color){56, 88, 52, 255});
        DrawRectangleRoundedLines(campfireButton, 0.2f, 6, (Color){98, 47, 26, 255});
        DrawRectangleRoundedLines(roadButton, 0.2f, 6, (Color){90, 74, 58, 255});
        DrawRectangleRoundedLines(mineButton, 0.2f, 6, (Color){78, 82, 92, 255});
        DrawRectangleRoundedLines(workshopButton, 0.2f, 6, (Color){120, 108, 62, 255});
        DrawText("1 Hut", 52, 155, 18, (Color){67, 49, 35, 255});
        DrawText("2 Gather", 148, 155, 18, (Color){67, 49, 35, 255});
        DrawText("3 Fire", 286, 155, 18, (Color){67, 49, 35, 255});
        DrawText("4 Road", 386, 155, 18, (Color){67, 49, 35, 255});
        DrawText("5 Mine", 480, 155, 18, (Color){67, 49, 35, 255});
        DrawText("6 Work", 576, 155, 18, (Color){67, 49, 35, 255});

        if (menuTipTitle != NULL && menuTipBody != NULL) {
            DrawRectangle(560, 56, 430, 58, (Color){255, 251, 242, 230});
            DrawRectangleLines(560, 56, 430, 58, (Color){125, 98, 72, 255});
            DrawText(menuTipTitle, 572, 64, 18, (Color){67, 49, 35, 255});
            DrawText(menuTipBody, 572, 86, 14, (Color){82, 66, 51, 255});
        }

        const char *ageName = (currentAge == AGE_STONE) ? "Stone Age" : ((currentAge == AGE_BRONZE) ? "Bronze Age" : "Iron Age");
        DrawText(TextFormat("Age: %s", ageName), 392, 116, 14, (Color){82, 66, 51, 255});
        int villagerCount = 0;
        for (int i = 0; i < MAX_VILLAGERS; i++) {
            if (villagers[i].active) {
                villagerCount++;
            }
        }

        const char *modeName = (buildMode == BUILD_HUT) ? "Hut" : ((buildMode == BUILD_GATHERER) ? "Gatherer Hut" : ((buildMode == BUILD_CAMPFIRE) ? "Campfire" : ((buildMode == BUILD_ROAD) ? "Road" : ((buildMode == BUILD_MINE) ? "Mine" : "Workshop"))));
        int workingGatherers = CountWorkersAtGatherers(villagers);

        // Draw right-side settlement stats panel for cleaner layout
        int statsPanelX = SCREEN_WIDTH - 260;
        int statsPanelY = 16;
        int statsPanelW = 244;
        int statsPanelH = 232;
        DrawRectangle(statsPanelX, statsPanelY, statsPanelW, statsPanelH, (Color){255, 251, 242, 220});
        DrawRectangleLines(statsPanelX, statsPanelY, statsPanelW, statsPanelH, (Color){125, 98, 72, 255});
        DrawText("Settlement", statsPanelX + 12, statsPanelY + 12, 18, (Color){67, 49, 35, 255});
        DrawText(TextFormat("Huts: %d", hutCount), statsPanelX + 12, statsPanelY + 42, 14, (Color){82, 66, 51, 255});
        DrawText(TextFormat("Gatherers: %d", gathererCount), statsPanelX + 12, statsPanelY + 62, 14, (Color){82, 66, 51, 255});
        DrawText(TextFormat("Campfires: %d", campfireCount), statsPanelX + 12, statsPanelY + 82, 14, (Color){82, 66, 51, 255});
        DrawText(TextFormat("Roads: %d", roadCount), statsPanelX + 12, statsPanelY + 102, 14, (Color){82, 66, 51, 255});
        DrawText(TextFormat("Mines: %d", mineCount), statsPanelX + 12, statsPanelY + 122, 14, (Color){82, 66, 51, 255});
        DrawText(TextFormat("Workshops: %d", workshopCount), statsPanelX + 12, statsPanelY + 142, 14, (Color){82, 66, 51, 255});
        DrawText(TextFormat("Working: %d", workingGatherers), statsPanelX + 12, statsPanelY + 162, 14, (Color){82, 66, 51, 255});
        DrawText(TextFormat("Pop: %d/%d", villagerCount, population), statsPanelX + 12, statsPanelY + 182, 14, (Color){82, 66, 51, 255});
        DrawText(TextFormat("Mode: %s", modeName), statsPanelX + 12, statsPanelY + 202, 12, (Color){82, 66, 51, 255});

        if (statusMessage[0] != '\0') {
            DrawText(statusMessage, 560, 28, 20, (Color){67, 49, 35, 255});
        }

        if (showTileTip && tileTip[0] != '\0') {
            int tipW = 270;
            int tipH = 34;
            int tipX = (int)mouse.x + 16;
            int tipY = (int)mouse.y + 14;
            if (tipX + tipW > SCREEN_WIDTH - 10) {
                tipX = SCREEN_WIDTH - tipW - 10;
            }
            if (tipY + tipH > SCREEN_HEIGHT - 10) {
                tipY = SCREEN_HEIGHT - tipH - 10;
            }
            DrawRectangle(tipX, tipY, tipW, tipH, (Color){255, 251, 242, 230});
            DrawRectangleLines(tipX, tipY, tipW, tipH, (Color){125, 98, 72, 255});
            DrawText(tileTip, tipX + 10, tipY + 9, 14, (Color){82, 66, 51, 255});
        }

        // Draw starvation warning if food is critically low
        if (isStarving && food == 0) {
            DrawRectangle(16, SCREEN_HEIGHT - 72, SCREEN_WIDTH - 32, 56, (Color){200, 50, 50, 220});
            DrawRectangleLines(16, SCREEN_HEIGHT - 72, SCREEN_WIDTH - 32, 56, (Color){140, 30, 30, 255});
            DrawText("WARNING: NO FOOD!", 32, SCREEN_HEIGHT - 56, 24, (Color){255, 255, 255, 255});
            DrawText("Your villagers are starving! Build gatherer huts to produce food.", 32, SCREEN_HEIGHT - 28, 16, (Color){255, 240, 240, 255});
        } else if (isStarving) {
            DrawRectangle(16, SCREEN_HEIGHT - 56, SCREEN_WIDTH - 32, 40, (Color){200, 120, 50, 220});
            DrawRectangleLines(16, SCREEN_HEIGHT - 56, SCREEN_WIDTH - 32, 40, (Color){140, 80, 30, 255});
            DrawText(TextFormat("CRITICAL: Low on food (%d villagers, %d food)! Increase production to survive.", villagerCount, food), 32, SCREEN_HEIGHT - 40, 16, (Color){255, 255, 200, 255});
        }

        if (canAdvance) {
            Rectangle advanceBtn = {SCREEN_WIDTH - 280.0f, SCREEN_HEIGHT - 80.0f, 260.0f, 60.0f};
            DrawRectangleRounded(advanceBtn, 0.1f, 8, (Color){120, 180, 120, 255});
            DrawRectangleLinesEx(advanceBtn, 2.0f, (Color){60, 120, 60, 255});
            if (currentAge == AGE_STONE) {
                DrawText("ADVANCE TO BRONZE AGE", SCREEN_WIDTH - 265, SCREEN_HEIGHT - 65, 18, (Color){255, 255, 255, 255});
                DrawText("Req: pop 15 and food/tick 10", SCREEN_WIDTH - 265, SCREEN_HEIGHT - 38, 14, (Color){200, 255, 200, 255});
            } else {
                DrawText("ADVANCE TO IRON AGE", SCREEN_WIDTH - 265, SCREEN_HEIGHT - 65, 18, (Color){255, 255, 255, 255});
                DrawText("Req: pop 24, metal 30, stability 65", SCREEN_WIDTH - 265, SCREEN_HEIGHT - 38, 14, (Color){200, 255, 200, 255});
            }
        }

        if (showAgeUpScreen) {
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){24, 18, 14, 170});
            Rectangle panel = {SCREEN_WIDTH * 0.5f - 280.0f, SCREEN_HEIGHT * 0.5f - 150.0f, 560.0f, 300.0f};
            DrawRectangleRounded(panel, 0.06f, 10, (Color){255, 248, 236, 250});
            DrawRectangleRoundedLines(panel, 0.06f, 10, (Color){125, 98, 72, 255});
            DrawText(ageUpTitle, (int)panel.x + 186, (int)panel.y + 26, 34, (Color){67, 49, 35, 255});
            DrawText(ageUpSubtitle, (int)panel.x + 156, (int)panel.y + 76, 24, (Color){104, 78, 54, 255});
            DrawText("Your settlement can now grow into more advanced systems.", (int)panel.x + 56, (int)panel.y + 126, 18, (Color){82, 66, 51, 255});
            DrawText("Next unlocks: metal, mines, workshops, and deeper progression.", (int)panel.x + 40, (int)panel.y + 154, 18, (Color){82, 66, 51, 255});

            DrawRectangleRounded(ageContinueButton, 0.2f, 8, (Color){120, 180, 120, 255});
            DrawRectangleLinesEx(ageContinueButton, 2.0f, (Color){60, 120, 60, 255});
            DrawText("Continue", (int)ageContinueButton.x + 47, (int)ageContinueButton.y + 10, 22, (Color){255, 255, 255, 255});
            DrawText("(Enter/Space also works)", (int)panel.x + 170, (int)panel.y + 250, 15, (Color){98, 82, 66, 255});
        }

        if (hasWon) {
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){20, 40, 20, 150});
            Rectangle victoryPanel = {SCREEN_WIDTH * 0.5f - 300.0f, SCREEN_HEIGHT * 0.5f - 120.0f, 600.0f, 240.0f};
            DrawRectangleRounded(victoryPanel, 0.08f, 10, (Color){255, 250, 200, 255});
            DrawRectangleRoundedLines(victoryPanel, 0.08f, 10, (Color){200, 180, 0, 255});
            DrawText("VICTORY ACHIEVED!", (int)victoryPanel.x + 100, (int)victoryPanel.y + 30, 40, (Color){200, 150, 0, 255});
            DrawText("Your settlement has flourished into a grand civilization!", (int)victoryPanel.x + 40, (int)victoryPanel.y + 90, 20, (Color){100, 80, 0, 255});
            DrawText(TextFormat("Population: %d  |  Stability: %.0f%%  |  Age: Iron", villagerCount, stability), (int)victoryPanel.x + 50, (int)victoryPanel.y + 130, 18, (Color){80, 60, 0, 255});
            DrawText("Press R to start a new game, or continue building.", (int)victoryPanel.x + 60, (int)victoryPanel.y + 180, 16, (Color){100, 80, 0, 255});
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
