#ifndef SIM_H
#define SIM_H

#include <stdbool.h>
#include <stdint.h>

#define MAP_W 30
#define MAP_H 30
#define MAX_VILLAGERS 64

typedef enum {
    VILLAGER_HOME = 0,
    VILLAGER_WANDER = 1,
    VILLAGER_TRAVEL_WORK = 2,
    VILLAGER_WORK = 3,
    VILLAGER_RETURN_HOME = 4,
    VILLAGER_TRAVEL_HARVEST = 5,
    VILLAGER_HARVEST = 6,
    VILLAGER_RETURN_HARVEST = 7,
    VILLAGER_TRAVEL_EAT = 8,
    VILLAGER_EAT = 9,
    VILLAGER_TRAVEL_REST = 10,
    VILLAGER_REST = 11
} VillagerState;

typedef enum {
    BUILD_HUT = 0,
    BUILD_GATHERER = 1,
    BUILD_CAMPFIRE = 2,
    BUILD_ROAD = 3,
    BUILD_MINE = 4,
    BUILD_TAVERN = 5,
    BUILD_WORKSHOP = 6,
    BUILD_SMELTER = 7,
    BUILD_BARRACKS = 8,
    BUILD_MONUMENT = 9
} BuildMode;

typedef enum {
    AGE_STONE = 0,
    AGE_BRONZE = 1,
    AGE_IRON = 2,
    AGE_MEDIEVAL = 3
} Age;

typedef enum {
    SEASON_SPRING = 0,
    SEASON_SUMMER = 1,
    SEASON_FALL = 2,
    SEASON_WINTER = 3
} Season;

typedef enum {
    EVENT_NONE = 0,
    EVENT_TREASURE_FOUND = 1,
    EVENT_CROP_FAILURE = 2,
    EVENT_PLAGUE = 3,
    EVENT_MIGRATION = 4,
    EVENT_FIRE = 5,
    EVENT_ABUNDANCE = 6,
    EVENT_BANDIT_RAID = 7,
    EVENT_TRADE_CARAVAN = 8,
    EVENT_FRONTIER_SKIRMISH = 9,
    EVENT_LOGISTICS_STRIKE = 10,
    EVENT_WATCH_CAPTAIN = 11,
    EVENT_GUILD_INSPECTION = 12
} GameEvent;

typedef enum {
    PLACE_OK = 0,
    PLACE_BLOCKED_BUILDING = 1,
    PLACE_BLOCKED_VILLAGER = 2,
    PLACE_CAMPFIRE_TOO_CLOSE = 3
} PlaceRuleResult;

typedef enum {
    RESOURCE_TREE = 0,
    RESOURCE_ROCK = 1
} ResourceType;

typedef enum {
    TERRITORY_ZONE_OUTSIDE = 0,
    TERRITORY_ZONE_FRONTIER = 1,
    TERRITORY_ZONE_CORE = 2
} TerritoryZone;

typedef enum {
    VILLAGER_SPECIALIZATION_NONE = 0,
    VILLAGER_SPECIALIZATION_FARMER = 1,
    VILLAGER_SPECIALIZATION_MINER = 2,
    VILLAGER_SPECIALIZATION_SMITH = 3,
    VILLAGER_SPECIALIZATION_GUARD = 4
} VillagerSpecialization;

typedef enum {
    WORK_POLICY_BALANCED = 0,
    WORK_POLICY_FOOD = 1,
    WORK_POLICY_INDUSTRY = 2
} VillagerWorkPolicy;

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
    VillagerSpecialization specialization;
    float animBobOffset;
    float animBobTimer;
    ResourceType carryingResource;
    bool isCarrying;
    int resourceAmount;
    float lastEatTime;       // Time since last meal
    float lastRestTime;      // Time since last rest
    float hunger;            // 0-100: needs food
    float energy;            // 0-100: needs rest
} Villager;

typedef struct {
    bool active;
    ResourceType type;
    int x, y;
    int amount;
} HarvestableResource;

#define MAX_HARVESTABLE 128

typedef enum {
    DECO_GRASS_TUFT = 0,
    DECO_FLOWER = 1,
    DECO_WATER_EDGE = 2
} DecoType;

typedef struct {
    bool active;
    DecoType type;
    int x, y;
} Decoration;

#define MAX_DECORATIONS 256

// Building definition structure for data-driven design
typedef struct {
    const char *name;
    const char *description;
    int woodCost;
    int stoneCost;
    int metalCost;
    Age requiredAge;
} BuildingDef;

typedef struct {
    int huts;
    int gatherers;
    int campfires;
    int roads;
    int mines;
    int workshops;
    int smelters;
    int taverns;
    int barracks;
    int monuments;
} BuildingCounts;

// Building definitions table
extern const BuildingDef BuildingDefs[10];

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
#define SMELTER_WOOD_COST 6
#define SMELTER_STONE_COST 6

// Building counters
int CountHuts(bool huts[MAP_W][MAP_H]);
int CountGatherers(bool gatherers[MAP_W][MAP_H]);
int CountCampfires(bool campfires[MAP_W][MAP_H]);
int CountRoads(bool roads[MAP_W][MAP_H]);
int CountMines(bool mines[MAP_W][MAP_H]);
int CountWorkshops(bool workshops[MAP_W][MAP_H]);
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
);

// Villager counters and queries
int CountVillagersAtHome(Villager villagers[MAX_VILLAGERS], int homeX, int homeY);
int CountWorkersAtGatherers(Villager villagers[MAX_VILLAGERS]);
bool IsVillagerOnTile(Villager villagers[MAX_VILLAGERS], int gx, int gy);
bool IsRoadTile(bool roads[MAP_W][MAP_H], float x, float y);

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
    bool smelters[MAP_W][MAP_H],
    bool taverns[MAP_W][MAP_H],
    bool barracks[MAP_W][MAP_H],
    bool monuments[MAP_W][MAP_H],
    Villager villagers[MAX_VILLAGERS]
);

// Villager management
int FindAvailableHut(bool huts[MAP_W][MAP_H], Villager villagers[MAX_VILLAGERS]);
void SpawnVillager(Villager villagers[MAX_VILLAGERS], int homeX, int homeY);
void AssignGathererJobs(Villager villagers[MAX_VILLAGERS], bool gatherers[MAP_W][MAP_H]);
int AssignHarvestingJobs(Villager villagers[MAX_VILLAGERS], HarvestableResource resources[MAX_HARVESTABLE]);
void UpdateVillagers(Villager villagers[MAX_VILLAGERS], float dt, bool roads[MAP_W][MAP_H]);
void ApplyVillagerWorkPolicy(Villager villagers[MAX_VILLAGERS], VillagerWorkPolicy policy, bool forceFoodEmergency);
const char *GetVillagerSpecializationName(VillagerSpecialization specialization);
float ComputeBuildingLogisticsFactor(
    bool producers[MAP_W][MAP_H],
    bool campfires[MAP_W][MAP_H],
    bool roads[MAP_W][MAP_H],
    int *outConnected,
    int *outStrained,
    int *outIsolated
);
TerritoryZone GetTerritoryZone(int gx, int gy, bool campfires[MAP_W][MAP_H]);
void BuildTerritoryMap(bool campfires[MAP_W][MAP_H], TerritoryZone outZones[MAP_W][MAP_H]);
float ComputeTerritoryProductionFactor(
    bool producers[MAP_W][MAP_H],
    bool campfires[MAP_W][MAP_H],
    int *outCore,
    int *outFrontier,
    int *outOutside
);

// Pathfinding
typedef struct {
    int x, y;
} PathNode;

typedef struct {
    PathNode path[MAP_W * MAP_H];
    int length;
} Path;

Path FindPath(int startX, int startY, int endX, int endY, 
              bool huts[MAP_W][MAP_H], bool gatherers[MAP_W][MAP_H], 
              bool campfires[MAP_W][MAP_H], bool mines[MAP_W][MAP_H], 
              bool workshops[MAP_W][MAP_H], bool roads[MAP_W][MAP_H]);

// Harvestable resources
void InitializeResources(HarvestableResource resources[MAX_HARVESTABLE]);
void UpdateResources(HarvestableResource resources[MAX_HARVESTABLE], float dt);
int FindNearestResource(float villagerX, float villagerY, HarvestableResource resources[MAX_HARVESTABLE], 
                        int maxDistance, int *outX, int *outY);
bool TryHarvestResource(HarvestableResource resources[MAX_HARVESTABLE], int x, int y, ResourceType type);

// Environmental decorations
void InitializeDecorations(Decoration decorations[MAX_DECORATIONS]);
DecoType GetDecorationType(Decoration decorations[MAX_DECORATIONS], int x, int y);

// Undo/Redo system
typedef struct {
    BuildMode mode;
    int x, y;
    bool isPlacement;
} BuildAction;

typedef struct {
    BuildAction actions[50];
    int count;
    int currentIndex;
} UndoStack;

void InitializeUndoStack(UndoStack *stack);
void RecordAction(UndoStack *stack, BuildMode mode, int x, int y, bool isPlacement);
bool CanUndo(UndoStack *stack);
BuildAction GetLastAction(UndoStack *stack);
void PopAction(UndoStack *stack);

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

extern const char *SAVE_FILE;

bool SaveGame(Age age, int food, int wood, int stone, int metal, float stability,
             bool huts[MAP_W][MAP_H], bool gatherers[MAP_W][MAP_H],
             bool campfires[MAP_W][MAP_H], bool roads[MAP_W][MAP_H],
             bool mines[MAP_W][MAP_H], bool workshops[MAP_W][MAP_H], Villager villagers[MAX_VILLAGERS]);

bool LoadGame(Age *age, int *food, int *wood, int *stone, int *metal, float *stability,
             bool huts[MAP_W][MAP_H], bool gatherers[MAP_W][MAP_H],
             bool campfires[MAP_W][MAP_H], bool roads[MAP_W][MAP_H],
             bool mines[MAP_W][MAP_H], bool workshops[MAP_W][MAP_H], Villager villagers[MAX_VILLAGERS]);
const char *GetLastSaveError(void);

#endif // SIM_H
