#include "sim.h"
#include "config.h"
#include "balance.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *SAVE_FILE = "kingdom_builder_save.dat";
static const uint32_t SAVE_MAGIC = 0x4B425356; // KBSV
static const uint32_t SAVE_SCHEMA_VERSION = 3;
static char gLastSaveError[128] = "";

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t payload_size;
} SaveHeader;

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
} LegacyGameSaveDataV1;

const char *GetLastSaveError(void) {
    return gLastSaveError;
}

// Building definitions table - single source of truth for all building properties
const BuildingDef BuildingDefs[10] = {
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
    },
    [BUILD_SMELTER] = {
        .name = "Smelter",
        .description = "Refines ore to metal, employs 1 villager",
        .woodCost = 6,
        .stoneCost = 6,
        .metalCost = 0,
        .requiredAge = AGE_BRONZE
    },
    [BUILD_BARRACKS] = {
        .name = "Barracks",
        .description = "Trains militia defenders, employs 1 villager",
        .woodCost = 8,
        .stoneCost = 4,
        .metalCost = 2,
        .requiredAge = AGE_MEDIEVAL
    },
    [BUILD_MONUMENT] = {
        .name = "Monument",
        .description = "Epic landmark - build one to achieve legendary status",
        .woodCost = 50,
        .stoneCost = 50,
        .metalCost = 10,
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

BuildingCounts CountAllBuildings(
    bool huts[MAP_W][MAP_H],
    bool gatherers[MAP_W][MAP_H],
    bool campfires[MAP_W][MAP_H],
    bool roads[MAP_W][MAP_H],
    bool mines[MAP_W][MAP_H],
    bool workshops[MAP_W][MAP_H],
    bool smelters[MAP_W][MAP_H],
    bool taverns[MAP_W][MAP_H],
    bool barracks[MAP_W][MAP_H],
    bool monuments[MAP_W][MAP_H]
) {
    BuildingCounts counts = {0};
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (huts[x][y]) counts.huts++;
            if (gatherers[x][y]) counts.gatherers++;
            if (campfires[x][y]) counts.campfires++;
            if (roads[x][y]) counts.roads++;
            if (mines[x][y]) counts.mines++;
            if (workshops[x][y]) counts.workshops++;
            if (smelters[x][y]) counts.smelters++;
            if (taverns[x][y]) counts.taverns++;
            if (barracks[x][y]) counts.barracks++;
            if (monuments[x][y]) counts.monuments++;
        }
    }
    return counts;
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

float ComputeBuildingLogisticsFactor(
    bool producers[MAP_W][MAP_H],
    bool campfires[MAP_W][MAP_H],
    bool roads[MAP_W][MAP_H],
    int *outConnected,
    int *outStrained,
    int *outIsolated
) {
    int connected = 0;
    int strained = 0;
    int isolated = 0;
    float totalFactor = 0.0f;
    int producerCount = 0;

    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (!producers[x][y]) {
                continue;
            }

            producerCount++;
            int bestDist = MAP_W + MAP_H;
            bool nearestRoadLinked = false;

            for (int cy = 0; cy < MAP_H; cy++) {
                for (int cx = 0; cx < MAP_W; cx++) {
                    if (!campfires[cx][cy]) {
                        continue;
                    }
                    int dist = abs(x - cx) + abs(y - cy);
                    if (dist < bestDist) {
                        bestDist = dist;
                        nearestRoadLinked = roads[x][y] || roads[cx][cy];
                    } else if (dist == bestDist && (roads[x][y] || roads[cx][cy])) {
                        nearestRoadLinked = true;
                    }
                }
            }

            float factor = LOGISTICS_ISOLATED_FACTOR;
            if (bestDist <= 3) {
                factor = LOGISTICS_CONNECTED_FACTOR;
                connected++;
            } else if (bestDist <= 6) {
                factor = LOGISTICS_STRAINED_NEAR_FACTOR;
                strained++;
            } else if (bestDist <= 9) {
                factor = LOGISTICS_STRAINED_FAR_FACTOR;
                strained++;
            } else {
                isolated++;
            }

            if (nearestRoadLinked) {
                factor += LOGISTICS_ROAD_LINK_BONUS;
            }
            if (factor > LOGISTICS_MAX_FACTOR) {
                factor = LOGISTICS_MAX_FACTOR;
            }

            totalFactor += factor;
        }
    }

    if (outConnected != NULL) *outConnected = connected;
    if (outStrained != NULL) *outStrained = strained;
    if (outIsolated != NULL) *outIsolated = isolated;

    if (producerCount == 0) {
        return 1.0f;
    }
    return totalFactor / (float)producerCount;
}

TerritoryZone GetTerritoryZone(int gx, int gy, bool campfires[MAP_W][MAP_H]) {
    int bestDist = MAP_W + MAP_H;
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (!campfires[x][y]) {
                continue;
            }
            int dist = abs(gx - x) + abs(gy - y);
            if (dist < bestDist) {
                bestDist = dist;
            }
        }
    }

    if (bestDist <= 4) {
        return TERRITORY_ZONE_CORE;
    }
    if (bestDist <= 8) {
        return TERRITORY_ZONE_FRONTIER;
    }
    return TERRITORY_ZONE_OUTSIDE;
}

void BuildTerritoryMap(bool campfires[MAP_W][MAP_H], TerritoryZone outZones[MAP_W][MAP_H]) {
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            outZones[x][y] = GetTerritoryZone(x, y, campfires);
        }
    }
}

float ComputeTerritoryProductionFactor(
    bool producers[MAP_W][MAP_H],
    bool campfires[MAP_W][MAP_H],
    int *outCore,
    int *outFrontier,
    int *outOutside
) {
    int core = 0;
    int frontier = 0;
    int outside = 0;
    float totalFactor = 0.0f;
    int producerCount = 0;

    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (!producers[x][y]) {
                continue;
            }

            producerCount++;
            TerritoryZone zone = GetTerritoryZone(x, y, campfires);
            if (zone == TERRITORY_ZONE_CORE) {
                core++;
                totalFactor += TERRITORY_CORE_PRODUCTION_FACTOR;
            } else if (zone == TERRITORY_ZONE_FRONTIER) {
                frontier++;
                totalFactor += TERRITORY_FRONTIER_PRODUCTION_FACTOR;
            } else {
                outside++;
                totalFactor += TERRITORY_OUTSIDE_PRODUCTION_FACTOR;
            }
        }
    }

    if (outCore != NULL) *outCore = core;
    if (outFrontier != NULL) *outFrontier = frontier;
    if (outOutside != NULL) *outOutside = outside;
    if (producerCount == 0) {
        return 1.0f;
    }
    return totalFactor / (float)producerCount;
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

bool IsRoadTile(bool roads[MAP_W][MAP_H], float x, float y) {
    int tileX = (int)floorf(x);
    int tileY = (int)floorf(y);
    
    if (tileX < 0 || tileY < 0 || tileX >= MAP_W || tileY >= MAP_H) {
        return false;
    }
    
    return roads[tileX][tileY];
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
    bool smelters[MAP_W][MAP_H],
    bool taverns[MAP_W][MAP_H],
    bool barracks[MAP_W][MAP_H],
    bool monuments[MAP_W][MAP_H],
    Villager villagers[MAX_VILLAGERS]
) {
    if (huts[gx][gy] || gatherers[gx][gy] || campfires[gx][gy] || roads[gx][gy] || mines[gx][gy] || workshops[gx][gy] ||
        smelters[gx][gy] || taverns[gx][gy] || barracks[gx][gy] || monuments[gx][gy]) {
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

const char *GetVillagerSpecializationName(VillagerSpecialization specialization) {
    switch (specialization) {
        case VILLAGER_SPECIALIZATION_FARMER: return "Farmer";
        case VILLAGER_SPECIALIZATION_MINER: return "Miner";
        case VILLAGER_SPECIALIZATION_SMITH: return "Smith";
        case VILLAGER_SPECIALIZATION_GUARD: return "Guard";
        case VILLAGER_SPECIALIZATION_NONE:
        default:
            return "None";
    }
}

static int FindFreeVillager(Villager villagers[MAX_VILLAGERS]) {
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        if (villagers[i].active && !villagers[i].hasJob) {
            return i;
        }
    }

    return -1;
}

static bool IsVillagerSpecializationValid(VillagerSpecialization specialization) {
    return specialization >= VILLAGER_SPECIALIZATION_NONE &&
           specialization <= VILLAGER_SPECIALIZATION_GUARD;
}

static void NormalizeSpecializations(Villager villagers[MAX_VILLAGERS], bool mapScholarToGuard) {
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        if (mapScholarToGuard && villagers[i].specialization == (VillagerSpecialization)3) {
            villagers[i].specialization = VILLAGER_SPECIALIZATION_GUARD;
        }
        if (!IsVillagerSpecializationValid(villagers[i].specialization)) {
            villagers[i].specialization = VILLAGER_SPECIALIZATION_NONE;
        }
    }
}

static int FindFreeVillagerBySpecialization(Villager villagers[MAX_VILLAGERS], VillagerSpecialization preferred) {
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        if (!villagers[i].active || villagers[i].hasJob) {
            continue;
        }
        if (!IsVillagerSpecializationValid(villagers[i].specialization)) {
            villagers[i].specialization = VILLAGER_SPECIALIZATION_NONE;
        }
        if (villagers[i].specialization == preferred) {
            return i;
        }
    }
    return FindFreeVillager(villagers);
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
            villagers[i].animBobOffset = 0.0f;
            villagers[i].animBobTimer = 0.0f;
            villagers[i].lastEatTime = 0.0f;
            villagers[i].lastRestTime = 0.0f;
            villagers[i].hunger = 0.0f;
            villagers[i].energy = 100.0f;
            villagers[i].specialization = (VillagerSpecialization)GetRandomValue(0, 4);
            villagers[i].speed = 1.35f;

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

            int villagerIndex = FindFreeVillagerBySpecialization(villagers, VILLAGER_SPECIALIZATION_FARMER);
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

void UpdateVillagers(Villager villagers[MAX_VILLAGERS], float dt, bool roads[MAP_W][MAP_H]) {
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        if (!villagers[i].active) {
            continue;
        }

        // Update hunger and energy (tick-based accumulation)
        villagers[i].lastEatTime += dt;
        villagers[i].lastRestTime += dt;
        villagers[i].hunger += dt * VILLAGER_HUNGER_TICK_RATE;
        villagers[i].energy -= dt * VILLAGER_ENERGY_TICK_RATE;
        
        // Clamp to 0-100
        if (villagers[i].hunger > 100.0f) villagers[i].hunger = 100.0f;
        if (villagers[i].energy < 0.0f) villagers[i].energy = 0.0f;
        
        // If very hungry or exhausted, prioritize those needs
        // But allow work while moderately hungry to avoid starvation spiral
        if (villagers[i].hunger > 95.0f) {  // Only force eating when critically desperate
            // Need to eat - travel to campfire
            if (villagers[i].state != VILLAGER_TRAVEL_EAT && villagers[i].state != VILLAGER_EAT) {
                villagers[i].state = VILLAGER_TRAVEL_EAT;
                villagers[i].targetX = (float)villagers[i].homeX + 0.5f;
                villagers[i].targetY = (float)villagers[i].homeY + 0.5f;
                villagers[i].hasJob = false;
                villagers[i].timer = 0.0f;
            }
        }
        
        if (villagers[i].energy < VILLAGER_ENERGY_CRITICAL) {
            // Need rest - go to hut
            if (villagers[i].state != VILLAGER_TRAVEL_REST && villagers[i].state != VILLAGER_REST) {
                villagers[i].state = VILLAGER_TRAVEL_REST;
                villagers[i].targetX = (float)villagers[i].homeX + 0.5f;
                villagers[i].targetY = (float)villagers[i].homeY + 0.5f;
                villagers[i].hasJob = false;
                villagers[i].timer = 0.0f;
            }
        }

        float dx = villagers[i].targetX - villagers[i].x;
        float dy = villagers[i].targetY - villagers[i].y;
        float dist = sqrtf(dx * dx + dy * dy);
        if (dist > 0.001f) {
            float speed = villagers[i].speed;
            if (IsRoadTile(roads, villagers[i].x, villagers[i].y)) {
                speed *= ROAD_SPEED_MULTIPLIER;
            }
            float step = speed * dt;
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

        // Handle eating at campfire
        if (villagers[i].state == VILLAGER_TRAVEL_EAT) {
            float campDx = villagers[i].targetX - villagers[i].x;
            float campDy = villagers[i].targetY - villagers[i].y;
            if ((campDx * campDx + campDy * campDy) <= 0.01f) {
                villagers[i].state = VILLAGER_EAT;
                villagers[i].timer = 1.5f;
            }
        } else if (villagers[i].state == VILLAGER_EAT) {
            villagers[i].timer -= dt;
            if (villagers[i].timer <= 0.0f) {
                villagers[i].hunger = 0.0f;
                villagers[i].lastEatTime = 0.0f;
                villagers[i].state = VILLAGER_HOME;
                villagers[i].timer = 0.5f;
            }
        }
        
        // Handle resting at hut
        if (villagers[i].state == VILLAGER_TRAVEL_REST) {
            float hutDx = villagers[i].targetX - villagers[i].x;
            float hutDy = villagers[i].targetY - villagers[i].y;
            if ((hutDx * hutDx + hutDy * hutDy) <= 0.01f) {
                villagers[i].state = VILLAGER_REST;
                villagers[i].timer = 2.0f;
            }
        } else if (villagers[i].state == VILLAGER_REST) {
            villagers[i].timer -= dt;
            if (villagers[i].timer <= 0.0f) {
                villagers[i].energy = 100.0f;
                villagers[i].lastRestTime = 0.0f;
                villagers[i].state = VILLAGER_HOME;
                villagers[i].timer = 0.5f;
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
        
        // Simple bobbing animation when idle
        villagers[i].animBobTimer += dt;
        if (villagers[i].animBobTimer > 2.0f) {
            villagers[i].animBobTimer -= 2.0f;
        }
        villagers[i].animBobOffset = sinf(villagers[i].animBobTimer * 3.14159f) * 0.15f;
    }
}

void ApplyVillagerWorkPolicy(Villager villagers[MAX_VILLAGERS], VillagerWorkPolicy policy, bool forceFoodEmergency) {
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        if (!villagers[i].active) continue;

        if (forceFoodEmergency) {
            villagers[i].specialization = VILLAGER_SPECIALIZATION_FARMER;
            continue;
        }

        if (!IsVillagerSpecializationValid(villagers[i].specialization)) {
            villagers[i].specialization = VILLAGER_SPECIALIZATION_NONE;
        }

        if (policy == WORK_POLICY_FOOD) {
            if (villagers[i].specialization == VILLAGER_SPECIALIZATION_MINER ||
                villagers[i].specialization == VILLAGER_SPECIALIZATION_SMITH) {
                villagers[i].specialization = VILLAGER_SPECIALIZATION_FARMER;
            }
        } else if (policy == WORK_POLICY_INDUSTRY) {
            if (villagers[i].specialization == VILLAGER_SPECIALIZATION_FARMER) {
                villagers[i].specialization = VILLAGER_SPECIALIZATION_MINER;
            }
        }
    }
}

int AssignHarvestingJobs(Villager villagers[MAX_VILLAGERS], HarvestableResource resources[MAX_HARVESTABLE]) {
    int assignedCount = 0;
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        if (!villagers[i].active || villagers[i].hasJob) continue;

        if (!IsVillagerSpecializationValid(villagers[i].specialization)) {
            villagers[i].specialization = VILLAGER_SPECIALIZATION_NONE;
        }
        if (villagers[i].specialization != VILLAGER_SPECIALIZATION_MINER &&
            villagers[i].specialization != VILLAGER_SPECIALIZATION_NONE) {
            continue;
        }

        int resourceX, resourceY;
        if (FindNearestResource(villagers[i].x, villagers[i].y, resources, 15, &resourceX, &resourceY) >= 0) {
            villagers[i].hasJob = true;
            villagers[i].jobX = resourceX;
            villagers[i].jobY = resourceY;
            villagers[i].targetX = (float)resourceX;
            villagers[i].targetY = (float)resourceY;
            villagers[i].state = VILLAGER_TRAVEL_HARVEST;
            villagers[i].timer = 0.0f;
            villagers[i].isCarrying = false;
            assignedCount++;
        }
    }
    return assignedCount;
}

// A* Pathfinding implementation
static int Heuristic(int x, int y, int targetX, int targetY) {
    int dx = x - targetX;
    int dy = y - targetY;
    return (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
}

static bool IsWalkable(int x, int y, bool huts[MAP_W][MAP_H], bool gatherers[MAP_W][MAP_H],
                       bool campfires[MAP_W][MAP_H], bool mines[MAP_W][MAP_H],
                       bool workshops[MAP_W][MAP_H]) {
    if (x < 0 || y < 0 || x >= MAP_W || y >= MAP_H) return false;
    if (huts[x][y] || gatherers[x][y] || campfires[x][y] || mines[x][y] || workshops[x][y]) return false;
    return true;
}

Path FindPath(int startX, int startY, int endX, int endY,
              bool huts[MAP_W][MAP_H], bool gatherers[MAP_W][MAP_H],
              bool campfires[MAP_W][MAP_H], bool mines[MAP_W][MAP_H],
              bool workshops[MAP_W][MAP_H], bool roads[MAP_W][MAP_H]) {
    Path result = {0};
    
    if (startX == endX && startY == endY) {
        return result;
    }
    
    // A* pathfinding with proper parent tracking
    typedef struct {
        int x, y;
        float g, h, f;
    } AStarNode;
    
    #define ASTAR_MAX_NODES (MAP_W * MAP_H)
    AStarNode open[ASTAR_MAX_NODES];
    int parent[MAP_W * MAP_H];  // Flattened parent tracking
    float openG[ASTAR_MAX_NODES];
    bool inOpen[MAP_W][MAP_H] = {0};
    bool closed[MAP_W][MAP_H] = {0};
    int openCount = 0;
    
    // Initialize parent array
    for (int i = 0; i < MAP_W * MAP_H; i++) parent[i] = -1;
    
    // Add start
    open[0].x = startX;
    open[0].y = startY;
    open[0].g = 0;
    open[0].h = abs(endX - startX) + abs(endY - startY);
    open[0].f = open[0].h;
    inOpen[startY][startX] = true;
    openCount = 1;
    
    while (openCount > 0) {
        // Find lowest f in open set
        int current = 0;
        for (int i = 1; i < openCount; i++) {
            if (open[i].f < open[current].f) current = i;
        }
        
        AStarNode node = open[current];
        
        if (node.x == endX && node.y == endY) {
            // Reconstruct path backwards
            PathNode path[MAP_W * MAP_H];
            int pathLen = 0;
            int cx = endX, cy = endY;
            
            while (cx != -1 && cy != -1) {
                path[pathLen].x = cx;
                path[pathLen].y = cy;
                pathLen++;
                int idx = cy * MAP_W + cx;
                int p = parent[idx];
                if (p == -1) break;
                cx = p % MAP_W;
                cy = p / MAP_W;
            }
            
            // Reverse path
            result.length = pathLen;
            for (int i = 0; i < pathLen; i++) {
                result.path[i] = path[pathLen - 1 - i];
            }
            return result;
        }
        
        closed[node.y][node.x] = true;
        inOpen[node.y][node.x] = false;
        open[current] = open[--openCount];
        
        // Check neighbors
        int dx[] = {0, 1, 0, -1};
        int dy[] = {1, 0, -1, 0};
        
        for (int d = 0; d < 4; d++) {
            int nx = node.x + dx[d];
            int ny = node.y + dy[d];
            
            if (nx < 0 || nx >= MAP_W || ny < 0 || ny >= MAP_H) continue;
            if (closed[ny][nx]) continue;
            if (huts[nx][ny] || gatherers[nx][ny] || campfires[nx][ny] || 
                mines[nx][ny] || workshops[nx][ny]) continue;
            
            float cost = roads[nx][ny] ? 0.67f : 1.0f;
            float newG = node.g + cost;
            float h = abs(endX - nx) + abs(endY - ny);
            
            int nidx = ny * MAP_W + nx;
            if (inOpen[ny][nx]) {
                // Update if better
                for (int i = 0; i < openCount; i++) {
                    if (open[i].x == nx && open[i].y == ny && newG < open[i].g) {
                        open[i].g = newG;
                        open[i].f = newG + h;
                        parent[nidx] = node.y * MAP_W + node.x;
                        break;
                    }
                }
            } else if (openCount < ASTAR_MAX_NODES) {
                open[openCount].x = nx;
                open[openCount].y = ny;
                open[openCount].g = newG;
                open[openCount].h = h;
                open[openCount].f = newG + h;
                inOpen[ny][nx] = true;
                parent[nidx] = node.y * MAP_W + node.x;
                openCount++;
            }
        }
    }
    
    // Fallback to straight line if no path found
    int dx = (endX > startX) - (endX < startX);
    int dy = (endY > startY) - (endY < startY);
    
    int x = startX, y = startY;
    while ((x != endX || y != endY) && result.length < MAP_W * MAP_H) {
        result.path[result.length].x = x;
        result.path[result.length].y = y;
        result.length++;
        if (x != endX) x += dx;
        if (y != endY) y += dy;
    }
    
    if (result.length < MAP_W * MAP_H) {
        result.path[result.length].x = endX;
        result.path[result.length].y = endY;
        result.length++;
    }
    
    return result;
}

void InitializeResources(HarvestableResource resources[MAX_HARVESTABLE]) {
    for (int i = 0; i < MAX_HARVESTABLE; i++) {
        resources[i].active = false;
    }

    int treeCount = 0;
    int rockCount = 0;
    for (int y = 0; y < MAP_H && (treeCount < 18 || rockCount < 15); y++) {
        for (int x = 0; x < MAP_W && (treeCount < 18 || rockCount < 15); x++) {
            bool spawnTree = (treeCount < 18) && ((x * 3 + y * 5) % 13 == 0);
            bool spawnRock = (rockCount < 15) && ((x * 2 + y * 3) % 11 == 0);
            if (spawnTree || spawnRock) {
                for (int i = 0; i < MAX_HARVESTABLE; i++) {
                    if (!resources[i].active) {
                        resources[i].active = true;
                        resources[i].type = spawnTree ? RESOURCE_TREE : RESOURCE_ROCK;
                        resources[i].x = x;
                        resources[i].y = y;
                        resources[i].amount = spawnTree ? 3 : 5;
                        if (spawnTree) treeCount++;
                        else rockCount++;
                        break;
                    }
                }
            }
        }
    }
}

void UpdateResources(HarvestableResource resources[MAX_HARVESTABLE], float dt) {
    // Resources respawn slowly over time when fully harvested
    for (int i = 0; i < MAX_HARVESTABLE; i++) {
        if (resources[i].active && resources[i].amount == 0) {
            resources[i].amount = (resources[i].type == RESOURCE_TREE) ? 3 : 5;
        }
    }
}

int FindNearestResource(float villagerX, float villagerY, HarvestableResource resources[MAX_HARVESTABLE],
                        int maxDistance, int *outX, int *outY) {
    int nearest = -1;
    float nearestDist = maxDistance * maxDistance + 1;
    
    int vx = (int)villagerX;
    int vy = (int)villagerY;
    
    for (int i = 0; i < MAX_HARVESTABLE; i++) {
        if (!resources[i].active || resources[i].amount == 0) continue;
        
        int dx = resources[i].x - vx;
        int dy = resources[i].y - vy;
        float dist = dx * dx + dy * dy;
        
        if (dist < nearestDist) {
            nearestDist = dist;
            nearest = i;
        }
    }
    
    if (nearest >= 0) {
        *outX = resources[nearest].x;
        *outY = resources[nearest].y;
    }
    
    return nearest;
}

bool TryHarvestResource(HarvestableResource resources[MAX_HARVESTABLE], int x, int y, ResourceType type) {
    for (int i = 0; i < MAX_HARVESTABLE; i++) {
        if (resources[i].active && resources[i].x == x && resources[i].y == y && 
            resources[i].type == type && resources[i].amount > 0) {
            resources[i].amount--;
            return true;
        }
    }
    return false;
}

void InitializeDecorations(Decoration decorations[MAX_DECORATIONS]) {
    for (int i = 0; i < MAX_DECORATIONS; i++) {
        decorations[i].active = false;
    }
    
    // Scatter decorative elements across the map
    int decoCount = 0;
    for (int y = 0; y < MAP_H && decoCount < MAX_DECORATIONS - 1; y++) {
        for (int x = 0; x < MAP_W && decoCount < MAX_DECORATIONS - 1; x++) {
            int seed = (x * 73856093) ^ (y * 19349663);
            
            if ((seed % 100) < 8) {  // 8% chance of grass tuft
                decorations[decoCount].active = true;
                decorations[decoCount].type = DECO_GRASS_TUFT;
                decorations[decoCount].x = x;
                decorations[decoCount].y = y;
                decoCount++;
            }
            else if ((seed % 200) < 4) {  // 4% chance of flower
                decorations[decoCount].active = true;
                decorations[decoCount].type = DECO_FLOWER;
                decorations[decoCount].x = x;
                decorations[decoCount].y = y;
                decoCount++;
            }
        }
    }
}

DecoType GetDecorationType(Decoration decorations[MAX_DECORATIONS], int x, int y) {
    for (int i = 0; i < MAX_DECORATIONS; i++) {
        if (decorations[i].active && decorations[i].x == x && decorations[i].y == y) {
            return decorations[i].type;
        }
    }
    return -1;
}

void InitializeUndoStack(UndoStack *stack) {
    stack->count = 0;
    stack->currentIndex = -1;
}

void RecordAction(UndoStack *stack, BuildMode mode, int x, int y, bool isPlacement) {
    if (stack->count >= 50) {
        for (int i = 0; i < 49; i++) {
            stack->actions[i] = stack->actions[i + 1];
        }
        stack->count = 49;
    }
    
    stack->actions[stack->count].mode = mode;
    stack->actions[stack->count].x = x;
    stack->actions[stack->count].y = y;
    stack->actions[stack->count].isPlacement = isPlacement;
    stack->count++;
    stack->currentIndex = stack->count - 1;
}

bool CanUndo(UndoStack *stack) {
    return stack->count > 0;
}

BuildAction GetLastAction(UndoStack *stack) {
    return stack->actions[stack->count - 1];
}

void PopAction(UndoStack *stack) {
    if (stack->count > 0) {
        stack->count--;
        stack->currentIndex = stack->count - 1;
    }
}

bool SaveGame(Age age, int food, int wood, int stone, int metal, float stability,
             bool huts[MAP_W][MAP_H], bool gatherers[MAP_W][MAP_H],
             bool campfires[MAP_W][MAP_H], bool roads[MAP_W][MAP_H],
             bool mines[MAP_W][MAP_H], bool workshops[MAP_W][MAP_H], Villager villagers[MAX_VILLAGERS]) {
    FILE *file = fopen(SAVE_FILE, "wb");
    if (!file) {
        snprintf(gLastSaveError, sizeof(gLastSaveError), "Failed to open save file for writing");
        return false;
    }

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

    SaveHeader header = {0};
    header.magic = SAVE_MAGIC;
    header.version = SAVE_SCHEMA_VERSION;
    header.payload_size = (uint32_t)sizeof(GameSaveData);

    if (fwrite(&header, sizeof(SaveHeader), 1, file) != 1 ||
        fwrite(&data, sizeof(GameSaveData), 1, file) != 1) {
        fclose(file);
        snprintf(gLastSaveError, sizeof(gLastSaveError), "Failed to write save data");
        return false;
    }
    fclose(file);
    gLastSaveError[0] = '\0';
    return true;
}

bool LoadGame(Age *age, int *food, int *wood, int *stone, int *metal, float *stability,
             bool huts[MAP_W][MAP_H], bool gatherers[MAP_W][MAP_H],
             bool campfires[MAP_W][MAP_H], bool roads[MAP_W][MAP_H],
             bool mines[MAP_W][MAP_H], bool workshops[MAP_W][MAP_H], Villager villagers[MAX_VILLAGERS]) {
    FILE *file = fopen(SAVE_FILE, "rb");
    if (!file) {
        snprintf(gLastSaveError, sizeof(gLastSaveError), "No save file found");
        return false;
    }

    SaveHeader header = {0};
    size_t readHeader = fread(&header, sizeof(SaveHeader), 1, file);
    if (readHeader == 1 && header.magic == SAVE_MAGIC) {
        if (header.version < 2) {
            fclose(file);
            snprintf(gLastSaveError, sizeof(gLastSaveError), "Unsupported save version: %u", header.version);
            return false;
        }
        if (header.version > SAVE_SCHEMA_VERSION) {
            fclose(file);
            snprintf(gLastSaveError, sizeof(gLastSaveError), "Save is from newer build (v%u > v%u)", header.version, SAVE_SCHEMA_VERSION);
            return false;
        }
        if (header.payload_size < sizeof(GameSaveData)) {
            fclose(file);
            snprintf(gLastSaveError, sizeof(gLastSaveError), "Save payload mismatch");
            return false;
        }

        GameSaveData data = {0};
        size_t read = fread(&data, sizeof(GameSaveData), 1, file);
        fclose(file);
        if (read != 1) {
            snprintf(gLastSaveError, sizeof(gLastSaveError), "Save file is truncated or corrupted");
            return false;
        }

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
        NormalizeSpecializations(villagers, header.version == 2);
        gLastSaveError[0] = '\0';
        return true;
    }

    // Backward compatibility: legacy v1 save had no header (raw GameSaveData blob).
    rewind(file);
    LegacyGameSaveDataV1 legacy = {0};
    size_t readLegacy = fread(&legacy, sizeof(LegacyGameSaveDataV1), 1, file);
    fclose(file);
    if (readLegacy != 1) {
        snprintf(gLastSaveError, sizeof(gLastSaveError), "Legacy save corrupted");
        return false;
    }

    *age = legacy.currentAge;
    *food = legacy.food;
    *wood = legacy.wood;
    *stone = legacy.stone;
    *metal = legacy.metal;
    *stability = legacy.stability;
    memcpy(huts, legacy.huts, sizeof(legacy.huts));
    memcpy(gatherers, legacy.gatherers, sizeof(legacy.gatherers));
    memcpy(campfires, legacy.campfires, sizeof(legacy.campfires));
    memcpy(roads, legacy.roads, sizeof(legacy.roads));
    memcpy(mines, legacy.mines, sizeof(legacy.mines));
    memcpy(workshops, legacy.workshops, sizeof(legacy.workshops));
    memcpy(villagers, legacy.villagers, sizeof(legacy.villagers));
    NormalizeSpecializations(villagers, true);
    gLastSaveError[0] = '\0';

    return true;
}
