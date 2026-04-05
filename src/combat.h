#ifndef COMBAT_H
#define COMBAT_H

#include <stdbool.h>
#include "raylib.h"

#define MAX_UNITS 200
#define UNIT_ATTACK_RANGE 2.0f
#define BARBARIAN_ATTACK_RANGE 1.0f

// Unit types
typedef enum {
    UNIT_TYPE_MILITIA = 0,
    UNIT_TYPE_BARBARIAN = 1,
    UNIT_TYPE_BARBARIAN_RAIDER = 2,
    UNIT_TYPE_BARBARIAN_BRUTE = 3
} UnitType;

typedef enum {
    MILITIA_ROLE_GUARD = 0,
    MILITIA_ROLE_SPEAR = 1,
    MILITIA_ROLE_SKIRMISHER = 2
} MilitiaRole;

typedef enum {
    WAVE_ARCHETYPE_NONE = 0,
    WAVE_ARCHETYPE_SWARM = 1,
    WAVE_ARCHETYPE_BALANCED = 2,
    WAVE_ARCHETYPE_BRUTE_HEAVY = 3,
    WAVE_ARCHETYPE_RAIDER_HEAVY = 4
} WaveArchetype;

// Unit state
typedef struct {
    int x, y;                   // Grid position
    float sub_x, sub_y;         // Sub-tile position for smooth movement
    float target_x, target_y;   // Movement target
    int hp;                     // Current health (0 means dead)
    int max_hp;                 // Maximum health
    float move_timer;           // Movement progress (0-1)
    int target_unit_idx;        // Index of target unit (-1 if none)
    UnitType type;              // Militia or Barbarian
    MilitiaRole militia_role;   // Militia archetype (ignored for barbarians)
    bool is_attacking;          // Currently in melee range
    float attack_cooldown;      // Cooldown between attacks
    bool alive;                 // False when hp <= 0
} Unit;

// Combat system state
typedef struct CombatSystem {
    Unit units[MAX_UNITS];      // All units (militia + barbarians)
    int unit_count;             // Current number of active units
    float barbarian_spawn_timer;  // Seconds until next barbarian wave
    int wave_count;             // Number of waves completed
    float difficulty_multiplier; // Based on age and settlement wealth
    int militia_count;          // Current militia alive
    int barbarian_count;        // Current barbarians alive
    bool combat_active;         // Whether combat is happening
    float rally_x;              // Militia rally target X (grid-space)
    float rally_y;              // Militia rally target Y (grid-space)
    bool rally_active;          // Rally command enabled
    float defense_x;            // Defensive zone center X (grid-space)
    float defense_y;            // Defensive zone center Y (grid-space)
    float defense_radius;       // Defensive zone radius (tiles)
    bool defense_active;        // Defensive command enabled
    int target_priority;        // 0=nearest, 1=weakest, 2=strongest
    WaveArchetype current_wave_archetype; // Archetype of the latest spawned wave
    int militia_role_counts[3]; // Guard/Spear/Skirmisher live counts
} CombatSystem;

// Initialization
void InitializeCombatSystem(CombatSystem *combat);

// Unit management
void SpawnMilitia(CombatSystem *combat, int grid_x, int grid_y);
void SpawnBarbarian(CombatSystem *combat, int grid_x, int grid_y);
void KillUnit(CombatSystem *combat, int unit_idx);

// Updates
void UpdateCombat(CombatSystem *combat, int age, int total_resources, float difficulty_modifier, float territory_defense_bonus, float dt);
void UpdateUnitMovement(Unit *unit, float dt);
void UpdateUnitCombat(CombatSystem *combat, int unit_idx);

// Queries
int FindNearestEnemyUnit(CombatSystem *combat, int unit_idx, float range);
bool IsUnitInCombat(CombatSystem *combat, int unit_idx);
float GetUnitDistance(float x1, float y1, float x2, float y2);
const char* GetWaveArchetypeName(WaveArchetype archetype);
const char* GetMilitiaRoleName(MilitiaRole role);
void GetMilitiaRoleCounts(const CombatSystem *combat, int *guards, int *spears, int *skirmishers);
const char* GetCombatCounterplayHint(const CombatSystem *combat);

#endif // COMBAT_H
