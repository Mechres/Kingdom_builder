#ifndef CONFIG_H
#define CONFIG_H

// Game simulation constants
#define STARTING_FOOD 20
#define STARTING_WOOD 18
#define STARTING_STONE 10
#define STARTING_METAL 0

#define INITIAL_STABILITY 50.0f
#define MAX_STABILITY 100.0f
#define MIN_STABILITY 0.0f

// Zoom constraints
#define MIN_ZOOM 0.35f
#define MAX_ZOOM 2.5f

// Status message timers
#define STATUS_TIMER_PLACEMENT 1.5f
#define STATUS_TIMER_REMOVAL 1.5f
#define STATUS_TIMER_INVALID 2.0f
#define STATUS_TIMER_REMOVAL_SPECIAL 1.7f
#define STATUS_TIMER_AGE_UP 2.4f
#define STATUS_TIMER_TUTORIAL 2.0f
#define STATUS_TIMER_STARVATION 5.0f
#define STATUS_TIMER_VICTORY 2.0f

// Stability modifiers
#define STABILITY_BASE 50.0f
#define STABILITY_HOUSING_PENALTY 15.0f
#define STABILITY_FOOD_SHORTAGE_PENALTY 30.0f
#define STABILITY_EMPLOYMENT_BONUS 20.0f
#define STABILITY_EMPLOYMENT_GOOD 10.0f
#define STABILITY_EMPLOYMENT_FAIR 5.0f
#define STABILITY_TAVERN_BONUS 15.0f
#define STABILITY_NO_CAMPFIRE_PENALTY 10.0f

// Resource generation rates (per simulation tick)
#define RESOURCE_GENERATION_RATE 1

// Villager spawning and limits
#define VILLAGER_SPAWN_RATE 2

// Food consumption
#define FOOD_CONSUMPTION_PER_VILLAGER 1
#define FOOD_PER_TICK 1

// Gameplay constants
#define ROAD_SPEED_MULTIPLIER 1.5f
#define BRONZE_AGE_POPULATION 6
#define BRONZE_AGE_STABILITY 60.0f
#define BRONZE_AGE_CAMPFIRE_COUNT 1

#define IRON_AGE_POPULATION 36
#define IRON_AGE_STABILITY 80.0f
#define IRON_AGE_WORKSHOP_COUNT 1

// Seasons system
#define SEASON_DURATION 60.0f
#define WINTER_FOOD_PRODUCTION_PENALTY 0.5f
#define WINTER_STABILITY_PENALTY 5.0f

// Villager needs
#define VILLAGER_HUNGER_TICK_RATE 5.0f   // Hunger increases per tick
#define VILLAGER_HUNGER_CRITICAL 80.0f   // Stop working if hunger > this
#define VILLAGER_EAT_RECOVERY 30.0f      // Eating reduces hunger to 0
#define VILLAGER_ENERGY_TICK_RATE 3.0f   // Energy decreases per tick
#define VILLAGER_ENERGY_CRITICAL 20.0f   // Return to hut if energy < this
#define VILLAGER_REST_RECOVERY 60.0f     // Resting fully restores energy

// Medieval Age victory
#define MEDIEVAL_AGE_POPULATION 60
#define MEDIEVAL_AGE_STABILITY 90.0f
#define MEDIEVAL_AGE_BARRACKS_COUNT 2
#define MEDIEVAL_AGE_MILITIA_BONUS 5.0f  // Stability bonus per militia

// Difficulty settings (applied as multipliers)
typedef enum {
    DIFFICULTY_EASY = 0,
    DIFFICULTY_NORMAL = 1,
    DIFFICULTY_HARD = 2
} GameDifficulty;

// Difficulty modifiers (affect resource generation, combat, population needs)
#define DIFFICULTY_EASY_MODIFIER 0.6f      // 40% easier
#define DIFFICULTY_NORMAL_MODIFIER 1.0f    // Standard
#define DIFFICULTY_HARD_MODIFIER 1.5f      // 50% harder

#endif // CONFIG_H
