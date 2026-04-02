#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <stdbool.h>

#define SCREEN_WIDTH 1280
#define SCREEN_HEIGHT 720

#define MAP_W 30
#define MAP_H 30

#define TILE_W 64.0f
#define TILE_H 32.0f

#define HUT_WOOD_COST 4
#define HUT_STONE_COST 2
#define GATHERER_WOOD_COST 3
#define GATHERER_STONE_COST 1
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
    BUILD_GATHERER = 1
} BuildMode;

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

int main(void) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Kingdom Builder - raylib starter");
    SetTargetFPS(60);

    bool huts[MAP_W][MAP_H] = {0};
    bool gatherers[MAP_W][MAP_H] = {0};

    Vec2 camOffset = {
        .x = SCREEN_WIDTH * 0.5f,
        .y = 120.0f
    };
    float zoom = 1.0f;

    int food = 20;
    int wood = 15;
    int stone = 10;
    int tickCount = 0;
    float tickAccumulator = 0.0f;
    char statusMessage[96] = "Place huts to grow your settlement.";
    float statusTimer = 0.0f;
    Villager villagers[MAX_VILLAGERS] = {0};
    BuildMode buildMode = BUILD_HUT;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        float panSpeed = 500.0f * dt / zoom;
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) camOffset.x += panSpeed;
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) camOffset.x -= panSpeed;
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) camOffset.y += panSpeed;
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) camOffset.y -= panSpeed;

        if (IsKeyDown(KEY_E)) zoom += 1.2f * dt;
        if (IsKeyDown(KEY_Q)) zoom -= 1.2f * dt;
        if (zoom < 0.35f) zoom = 0.35f;
        if (zoom > 2.5f) zoom = 2.5f;

        if (IsKeyPressed(KEY_ONE)) {
            buildMode = BUILD_HUT;
            snprintf(statusMessage, sizeof(statusMessage), "Build mode: Hut");
            statusTimer = 1.5f;
        }
        if (IsKeyPressed(KEY_TWO)) {
            buildMode = BUILD_GATHERER;
            snprintf(statusMessage, sizeof(statusMessage), "Build mode: Gatherer Hut");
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

        bool inBounds = hovered.x >= 0 && hovered.y >= 0 && hovered.x < MAP_W && hovered.y < MAP_H;
        if (inBounds && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            int gx = (int)hovered.x;
            int gy = (int)hovered.y;
            if (!huts[gx][gy] && !gatherers[gx][gy]) {
                if (buildMode == BUILD_HUT) {
                    if (wood >= HUT_WOOD_COST && stone >= HUT_STONE_COST) {
                        huts[gx][gy] = true;
                        wood -= HUT_WOOD_COST;
                        stone -= HUT_STONE_COST;
                        snprintf(statusMessage, sizeof(statusMessage), "Built hut: -%d wood, -%d stone", HUT_WOOD_COST, HUT_STONE_COST);
                        statusTimer = 2.0f;
                    } else {
                        snprintf(statusMessage, sizeof(statusMessage), "Need %d wood and %d stone for a hut", HUT_WOOD_COST, HUT_STONE_COST);
                        statusTimer = 2.0f;
                    }
                } else {
                    if (wood >= GATHERER_WOOD_COST && stone >= GATHERER_STONE_COST) {
                        gatherers[gx][gy] = true;
                        wood -= GATHERER_WOOD_COST;
                        stone -= GATHERER_STONE_COST;
                        snprintf(statusMessage, sizeof(statusMessage), "Built gatherer hut: -%d wood, -%d stone", GATHERER_WOOD_COST, GATHERER_STONE_COST);
                        statusTimer = 2.0f;
                    } else {
                        snprintf(statusMessage, sizeof(statusMessage), "Need %d wood and %d stone for a gatherer hut", GATHERER_WOOD_COST, GATHERER_STONE_COST);
                        statusTimer = 2.0f;
                    }
                }
            }
        }
        if (inBounds && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
            int gx = (int)hovered.x;
            int gy = (int)hovered.y;
            if (huts[gx][gy]) {
                huts[gx][gy] = false;
                snprintf(statusMessage, sizeof(statusMessage), "Removed hut");
                statusTimer = 2.0f;
            } else if (gatherers[gx][gy]) {
                gatherers[gx][gy] = false;
                snprintf(statusMessage, sizeof(statusMessage), "Removed gatherer hut");
                statusTimer = 2.0f;
            }
        }

        if (IsKeyPressed(KEY_R)) {
            for (int y = 0; y < MAP_H; y++) {
                for (int x = 0; x < MAP_W; x++) {
                    huts[x][y] = false;
                    gatherers[x][y] = false;
                }
            }
            for (int i = 0; i < MAX_VILLAGERS; i++) {
                villagers[i] = (Villager){0};
            }
            food = 20;
            wood = 15;
            stone = 10;
            tickCount = 0;
            tickAccumulator = 0.0f;
        }

        int hutCount = CountHuts(huts);
        int gathererCount = CountGatherers(gatherers);
        int population = hutCount * 2;

        UpdateVillagers(villagers, dt);

        tickAccumulator += dt;
        while (tickAccumulator >= 1.0f) {
            tickAccumulator -= 1.0f;
            tickCount++;

            AssignGathererJobs(villagers, gatherers);

            int workingGatherers = CountWorkersAtGatherers(villagers);

            food += 2 + hutCount;
            wood += 1 + hutCount / 2;
            stone += 1 + hutCount / 3;

            food += workingGatherers * 4;

            int upkeep = hutCount;
            food -= upkeep;
            if (food < 0) food = 0;

            int villagerCount = 0;
            for (int i = 0; i < MAX_VILLAGERS; i++) {
                if (villagers[i].active) {
                    villagerCount++;
                }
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

                DrawIsoTile(p.x, p.y, tw, th, fill, border);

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
                }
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

        DrawRectangle(16, 16, 520, 156, (Color){255, 251, 242, 220});
        DrawRectangleLines(16, 16, 520, 156, (Color){125, 98, 72, 255});
        DrawText("Kingdom Builder - Starter", 28, 28, 22, (Color){67, 49, 35, 255});
        DrawText("1 Hut | 2 Gatherer Hut | LMB place | RMB remove | R reset", 28, 58, 18, (Color){82, 66, 51, 255});
        DrawText(TextFormat("Hover: (%d, %d)", (int)hovered.x, (int)hovered.y), 28, 84, 18, (Color){82, 66, 51, 255});
        DrawText(TextFormat("Food: %d   Wood: %d   Stone: %d", food, wood, stone), 28, 110, 20, (Color){82, 66, 51, 255});
        int villagerCount = 0;
        for (int i = 0; i < MAX_VILLAGERS; i++) {
            if (villagers[i].active) {
                villagerCount++;
            }
        }

        const char *modeName = (buildMode == BUILD_HUT) ? "Hut" : "Gatherer Hut";
        int workingGatherers = CountWorkersAtGatherers(villagers);
        DrawText(TextFormat("Huts: %d   Gatherers: %d   Working: %d   Population cap: %d   Villagers: %d   Mode: %s", hutCount, gathererCount, workingGatherers, population, villagerCount, modeName), 28, 136, 16, (Color){82, 66, 51, 255});

        if (statusMessage[0] != '\0') {
            DrawText(statusMessage, 560, 28, 20, (Color){67, 49, 35, 255});
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
