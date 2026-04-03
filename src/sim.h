#ifndef SIM_H
#define SIM_H

#include <stdbool.h>

#define MAP_W 30
#define MAP_H 30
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

// Building definition structure for data-driven design
typedef struct {
    const char *name;
    const char *description;
    int woodCost;
    int stoneCost;
    int metalCost;
    Age requiredAge;
} BuildingDef;

// Building definitions table
extern const BuildingDef BuildingDefs[7];

// Building costs (kept for compatibility)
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

// Building counters
int CountHuts(bool huts[MAP_W][MAP_H]);
int CountGatherers(bool gatherers[MAP_W][MAP_H]);
int CountCampfires(bool campfires[MAP_W][MAP_H]);
int CountRoads(bool roads[MAP_W][MAP_H]);
int CountMines(bool mines[MAP_W][MAP_H]);
int CountWorkshops(bool workshops[MAP_W][MAP_H]);

// Villager counters and queries
int CountVillagersAtHome(Villager villagers[MAX_VILLAGERS], int homeX, int homeY);
int CountWorkersAtGatherers(Villager villagers[MAX_VILLAGERS]);
bool IsVillagerOnTile(Villager villagers[MAX_VILLAGERS], int gx, int gy);

// Placement validation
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
);

// Villager management
int FindAvailableHut(bool huts[MAP_W][MAP_H], Villager villagers[MAX_VILLAGERS]);
void SpawnVillager(Villager villagers[MAX_VILLAGERS], int homeX, int homeY);
void AssignGathererJobs(Villager villagers[MAX_VILLAGERS], bool gatherers[MAP_W][MAP_H]);
void UpdateVillagers(Villager villagers[MAX_VILLAGERS], float dt);

// Save/Load system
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

bool SaveGame(Age age, int food, int wood, int stone, int metal, float stability,
             bool huts[MAP_W][MAP_H], bool gatherers[MAP_W][MAP_H],
             bool campfires[MAP_W][MAP_H], bool roads[MAP_W][MAP_H],
             bool mines[MAP_W][MAP_H], bool workshops[MAP_W][MAP_H], Villager villagers[MAX_VILLAGERS]);

bool LoadGame(Age *age, int *food, int *wood, int *stone, int *metal, float *stability,
             bool huts[MAP_W][MAP_H], bool gatherers[MAP_W][MAP_H],
             bool campfires[MAP_W][MAP_H], bool roads[MAP_W][MAP_H],
             bool mines[MAP_W][MAP_H], bool workshops[MAP_W][MAP_H], Villager villagers[MAX_VILLAGERS]);

#endif // SIM_H
