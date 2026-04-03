#include "sim.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

const char *SAVE_FILE = "kingdom_builder_save.dat";

// Building definitions table - single source of truth for all building properties
const BuildingDef BuildingDefs[7] = {
    [BUILD_HUT] = {
        .name = "Hut",
        .description = "Housing for up to 2 villagers",
        .woodCost = 4,
        .stoneCost = 2,
        .metalCost = 0,
        .requiredAge = AGE_STONE
    },
    [BUILD_GATHERER] = {
        .name = "Gatherer Hut",
        .description = "Produces food, employs 1 villager",
        .woodCost = 2,
        .stoneCost = 1,
        .metalCost = 0,
        .requiredAge = AGE_STONE
    },
    [BUILD_CAMPFIRE] = {
        .name = "Campfire",
        .description = "Central settlement point, stores resources",
        .woodCost = 6,
        .stoneCost = 3,
        .metalCost = 0,
        .requiredAge = AGE_STONE
    },
    [BUILD_ROAD] = {
        .name = "Road",
        .description = "Increases villager movement speed",
        .woodCost = 1,
        .stoneCost = 0,
        .metalCost = 0,
        .requiredAge = AGE_STONE
    },
    [BUILD_MINE] = {
        .name = "Mine",
        .description = "Produces metal ore, employs 1 villager",
        .woodCost = 4,
        .stoneCost = 4,
        .metalCost = 0,
        .requiredAge = AGE_BRONZE
    },
    [BUILD_TAVERN] = {
        .name = "Tavern",
        .description = "Increases settlement stability",
        .woodCost = 5,
        .stoneCost = 3,
        .metalCost = 0,
        .requiredAge = AGE_BRONZE
    },
    [BUILD_WORKSHOP] = {
        .name = "Workshop",
        .description = "Produces refined goods, employs 1 villager",
        .woodCost = 5,
        .stoneCost = 0,
        .metalCost = 4,
        .requiredAge = AGE_IRON
    }
};

int CountHuts(bool huts[MAP_W][MAP_H]) {
    int count = 0;
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (huts[x][y]) count++;
        }
    }
    return count;
}

int CountGatherers(bool gatherers[MAP_W][MAP_H]) {
    int count = 0;
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (gatherers[x][y]) count++;
        }
    }
    return count;
}

int CountCampfires(bool campfires[MAP_W][MAP_H]) {
    int count = 0;
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (campfires[x][y]) count++;
        }
    }
    return count;
}

int CountRoads(bool roads[MAP_W][MAP_H]) {
    int count = 0;
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (roads[x][y]) count++;
        }
    }
    return count;
}

int CountMines(bool mines[MAP_W][MAP_H]) {
    int count = 0;
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (mines[x][y]) count++;
        }
    }
    return count;
}

int CountWorkshops(bool workshops[MAP_W][MAP_H]) {
    int count = 0;
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (workshops[x][y]) count++;
        }
    }
    return count;
}

int CountVillagersAtHome(Villager villagers[MAX_VILLAGERS], int homeX, int homeY) {
    int count = 0;
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        if (villagers[i].active && villagers[i].homeX == homeX && villagers[i].homeY == homeY) {
            count++;
        }
    }
    return count;
}

int CountWorkersAtGatherers(Villager villagers[MAX_VILLAGERS]) {
    int count = 0;
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        if (villagers[i].active && villagers[i].hasJob && villagers[i].state == VILLAGER_WORK) {
            count++;
        }
    }
    return count;
}

bool IsVillagerOnTile(Villager villagers[MAX_VILLAGERS], int gx, int gy) {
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

PlaceRuleResult ValidatePlacement(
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

int FindAvailableHut(bool huts[MAP_W][MAP_H], Villager villagers[MAX_VILLAGERS]) {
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

void SpawnVillager(Villager villagers[MAX_VILLAGERS], int homeX, int homeY) {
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

void AssignGathererJobs(Villager villagers[MAX_VILLAGERS], bool gatherers[MAP_W][MAP_H]) {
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

void UpdateVillagers(Villager villagers[MAX_VILLAGERS], float dt) {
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

bool SaveGame(Age age, int food, int wood, int stone, int metal, float stability,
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

bool LoadGame(Age *age, int *food, int *wood, int *stone, int *metal, float *stability,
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
