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
#define MAX_VILLAGERS 64

typedef enum {
    VILLAGER_HOME = 0,
    VILLAGER_WANDER = 1
} VillagerState;

typedef struct {
    bool active;
    int homeX;
    int homeY;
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

static int CountVillagersAtHome(Villager villagers[MAX_VILLAGERS], int homeX, int homeY) {
    int count = 0;
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        if (villagers[i].active && villagers[i].homeX == homeX && villagers[i].homeY == homeY) {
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

static void SpawnVillager(Villager villagers[MAX_VILLAGERS], int homeX, int homeY) {
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        if (!villagers[i].active) {
            villagers[i].active = true;
            villagers[i].homeX = homeX;
            villagers[i].homeY = homeY;
            villagers[i].x = (float)homeX + 0.5f;
            villagers[i].y = (float)homeY + 0.5f;
            villagers[i].targetX = villagers[i].x;
            villagers[i].targetY = villagers[i].y;
            villagers[i].speed = 1.35f;
            villagers[i].timer = 1.0f;
            villagers[i].state = VILLAGER_HOME;
            return;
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

        villagers[i].timer -= dt;
        if (villagers[i].timer <= 0.0f) {
            if (villagers[i].state == VILLAGER_HOME) {
                float offsetX = (float)GetRandomValue(-2, 2) * 0.25f;
                float offsetY = (float)GetRandomValue(-2, 2) * 0.25f;
                villagers[i].targetX = (float)villagers[i].homeX + 0.5f + offsetX;
                villagers[i].targetY = (float)villagers[i].homeY + 0.5f + offsetY;
                villagers[i].state = VILLAGER_WANDER;
                villagers[i].timer = 2.0f + (float)GetRandomValue(0, 2);
            } else {
                villagers[i].targetX = (float)villagers[i].homeX + 0.5f;
                villagers[i].targetY = (float)villagers[i].homeY + 0.5f;
                villagers[i].state = VILLAGER_HOME;
                villagers[i].timer = 1.0f + (float)GetRandomValue(0, 1);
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
            if (!huts[gx][gy]) {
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
            }
        }
        if (inBounds && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
            int gx = (int)hovered.x;
            int gy = (int)hovered.y;
            if (huts[gx][gy]) {
                huts[gx][gy] = false;
                snprintf(statusMessage, sizeof(statusMessage), "Removed hut");
                statusTimer = 2.0f;
            }
        }

        if (IsKeyPressed(KEY_R)) {
            for (int y = 0; y < MAP_H; y++) {
                for (int x = 0; x < MAP_W; x++) {
                    huts[x][y] = false;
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
        int population = hutCount * 2;

        UpdateVillagers(villagers, dt);

        tickAccumulator += dt;
        while (tickAccumulator >= 1.0f) {
            tickAccumulator -= 1.0f;
            tickCount++;

            food += 2 + hutCount;
            wood += 1 + hutCount / 2;
            stone += 1 + hutCount / 3;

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
                }
            }
        }

        for (int i = 0; i < MAX_VILLAGERS; i++) {
            if (!villagers[i].active) {
                continue;
            }

            Vec2 vp = GridToScreen((int)floorf(villagers[i].x), (int)floorf(villagers[i].y), zoom, camOffset);
            float offsetX = (villagers[i].x - floorf(villagers[i].x)) * TILE_W * 0.5f * zoom;
            float offsetY = (villagers[i].y - floorf(villagers[i].y)) * TILE_H * 0.5f * zoom;
            float drawX = vp.x + offsetX - (TILE_W * 0.12f * zoom);
            float drawY = vp.y + offsetY - (TILE_H * 0.55f * zoom);

            DrawCircleV((Vector2){drawX, drawY}, 5.0f * zoom, (Color){82, 66, 51, 255});
            DrawCircleV((Vector2){drawX, drawY - 1.0f * zoom}, 2.0f * zoom, (Color){255, 248, 242, 255});
        }

        DrawRectangle(16, 16, 520, 156, (Color){255, 251, 242, 220});
        DrawRectangleLines(16, 16, 520, 156, (Color){125, 98, 72, 255});
        DrawText("Kingdom Builder - Starter", 28, 28, 22, (Color){67, 49, 35, 255});
        DrawText("WASD/Arrows pan | Q/E zoom | LMB place | RMB remove | R reset", 28, 58, 18, (Color){82, 66, 51, 255});
        DrawText(TextFormat("Hover: (%d, %d)", (int)hovered.x, (int)hovered.y), 28, 84, 18, (Color){82, 66, 51, 255});
        DrawText(TextFormat("Food: %d   Wood: %d   Stone: %d", food, wood, stone), 28, 110, 20, (Color){82, 66, 51, 255});
        int villagerCount = 0;
        for (int i = 0; i < MAX_VILLAGERS; i++) {
            if (villagers[i].active) {
                villagerCount++;
            }
        }

        DrawText(TextFormat("Huts: %d   Population cap: %d   Villagers: %d   Ticks: %d", hutCount, population, villagerCount, tickCount), 28, 136, 20, (Color){82, 66, 51, 255});

        if (statusMessage[0] != '\0') {
            DrawText(statusMessage, 560, 28, 20, (Color){67, 49, 35, 255});
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
