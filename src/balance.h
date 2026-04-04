#ifndef BALANCE_H
#define BALANCE_H

// ============================================================================
// GAME BALANCE TUNING FILE
// All balance-related constants for easy tweaking without code changes
// ============================================================================

// RESOURCE PRODUCTION
// ============================================================================
#define GATHERER_FOOD_PRODUCTION 4           // Food per tick per working gatherer
#define CAMPFIRE_FOOD_BONUS 1                // Additional food from each campfire
#define BASE_WOOD_GENERATION 1               // Base wood per tick (modified by difficulty)
#define BASE_STONE_GENERATION 1              // Base stone per tick (modified by difficulty)
#define FOREST_FOOD_BONUS 1.5f               // Food production multiplier in forests (1.5x = +50% bonus)

// RESOURCE CONSUMPTION (per tick)
// ============================================================================
#define VILLAGER_FOOD_CONSUMPTION 1.0f       // Base food per villager per tick (modified by difficulty)
#define BUILDING_UPKEEP_HUT 0.5f             // Food per hut per tick (half is used, so hut/2)
#define BUILDING_UPKEEP_GATHERER 0.5f        // Food per gatherer building per tick

// VILLAGER SPAWNING & POPULATION
// ============================================================================
#define MAX_VILLAGERS_PER_HUT 2              // Housing capacity per hut
#define VILLAGER_SPAWN_CONDITION_FOOD 1      // Need at least this food to spawn villager

// DIFFICULTY MULTIPLIERS
// ============================================================================
// These affect:
// - Resource production/consumption
// - Combat difficulty
// - Building costs
#define DIFFICULTY_EASY_RESOURCE_MULT 0.6f      // Easy: +40% resources (0.6x consumption)
#define DIFFICULTY_NORMAL_RESOURCE_MULT 1.0f    // Normal: balanced baseline
#define DIFFICULTY_HARD_RESOURCE_MULT 1.5f      // Hard: -40% resources (1.5x consumption)

// STARTING RESOURCES (Easy Mode)
// ============================================================================
#define EASY_MODE_STARTING_FOOD 20
#define EASY_MODE_STARTING_WOOD 18
#define EASY_MODE_STARTING_STONE 10
#define EASY_MODE_STARTING_METAL 0

// EASY MODE BONUSES
// ============================================================================
#define EASY_MODE_START_CAMPFIRE_X 15       // Starting campfire position X
#define EASY_MODE_START_CAMPFIRE_Y 15       // Starting campfire position Y

// FOOD PRODUCTION MODIFIERS
// ============================================================================
#define WINTER_FOOD_PENALTY 0.5f             // Food production reduced to 50% in winter
#define FARMER_BONUS_MULTIPLIER 1.2f         // +20% food production with farmers
#define FARMER_BONUS_WITH_RESEARCH 1.3f      // +30% with advanced farming research

// BUILDING UPGRADE COSTS
// ============================================================================
#define SMELTER_UPGRADE_T2_METAL_COST 24
#define SMELTER_UPGRADE_T2_GOODS_COST 4
#define SMELTER_UPGRADE_T3_METAL_COST 42
#define SMELTER_UPGRADE_T3_GOODS_COST 10

#define WORKSHOP_UPGRADE_T2_METAL_COST 20
#define WORKSHOP_UPGRADE_T2_GOODS_COST 6
#define WORKSHOP_UPGRADE_T3_METAL_COST 36
#define WORKSHOP_UPGRADE_T3_GOODS_COST 14

#define TAVERN_UPGRADE_T2_METAL_COST 12
#define TAVERN_UPGRADE_T2_GOODS_COST 4

#define BARRACKS_UPGRADE_T2_METAL_COST 18
#define BARRACKS_UPGRADE_T2_GOODS_COST 8

// FOREST GENERATION
// ============================================================================
#define FOREST_CLUSTER_COUNT 4               // Number of forest clusters on map
#define FOREST_DENSITY 33                    // Percentage chance for forest tile in cluster (1-100)

// COMBAT & BARBARIANS (for future combat tuning)
// ============================================================================
#define MILITIA_HEALTH 100
#define MILITIA_DAMAGE 20
#define MILITIA_MOVEMENT_SPEED 0.5f          // Tiles per second

#define BARBARIAN_HEALTH 60
#define BARBARIAN_DAMAGE 12
#define BARBARIAN_MOVEMENT_SPEED 0.33f       // Tiles per second

#define MILITIA_SPAWN_RATE 5                 // Spawn 1 militia per N ticks per barracks (Medieval Age+)
#define BARBARIAN_SPAWN_INTERVAL 45.0f       // Seconds between barbarian waves at baseline difficulty
#define BARBARIAN_MIN_SPAWN_INTERVAL 18.0f   // Minimum seconds between waves at high difficulty
#define BARBARIAN_SPAWN_EDGE_RANGE 1         // Spawn at positions 1-29 on map edges

// STABILITY & SATISFACTION
// ============================================================================
#define FOOD_SATISFACTION_GOOD 2.0f          // Food per villager for good happiness
#define FOOD_SATISFACTION_OK 1.0f            // Food per villager for neutral happiness
#define CROWDING_HAPPINESS_THRESHOLD 0.8f    // Happiness penalty if crowding > this ratio

// AGE REQUIREMENTS
// ============================================================================
#define BRONZE_AGE_VILLAGER_REQ 6            // Population needed
#define BRONZE_AGE_STABILITY_REQ 60.0f
#define BRONZE_AGE_CAMPFIRE_REQ 1

#define IRON_AGE_VILLAGER_REQ 36
#define IRON_AGE_STABILITY_REQ 80.0f
#define IRON_AGE_WORKSHOP_REQ 1

#define MEDIEVAL_AGE_VILLAGER_REQ 60
#define MEDIEVAL_AGE_STABILITY_REQ 90.0f
#define MEDIEVAL_AGE_BARRACKS_REQ 2

// BALANCE SCENARIOS (TUNING SCAFFOLD)
// ============================================================================
// Timed checkpoints to support repeatable balancing passes during playtests.
// "Pass" currently means 4 out of 5 target metrics are met.
#define BALANCE_SCENARIO_COUNT 3

#define BALANCE_EARLY_CHECK_SEC 120
#define BALANCE_EARLY_MIN_VILLAGERS 8
#define BALANCE_EARLY_MIN_FOOD 20
#define BALANCE_EARLY_MIN_GATHERERS 2
#define BALANCE_EARLY_MIN_STABILITY 45.0f
#define BALANCE_EARLY_EXPECTED_AGE 0

#define BALANCE_MID_CHECK_SEC 360
#define BALANCE_MID_MIN_VILLAGERS 16
#define BALANCE_MID_MIN_FOOD 35
#define BALANCE_MID_MIN_GATHERERS 4
#define BALANCE_MID_MIN_STABILITY 60.0f
#define BALANCE_MID_EXPECTED_AGE 1

#define BALANCE_LATE_CHECK_SEC 720
#define BALANCE_LATE_MIN_VILLAGERS 28
#define BALANCE_LATE_MIN_FOOD 45
#define BALANCE_LATE_MIN_GATHERERS 6
#define BALANCE_LATE_MIN_STABILITY 72.0f
#define BALANCE_LATE_EXPECTED_AGE 2

#endif // BALANCE_H
