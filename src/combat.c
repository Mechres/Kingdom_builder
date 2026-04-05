#include "combat.h"
#include "balance.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>

#define MAP_W 30
#define MAP_H 30
#define UNIT_ATTACK_COOLDOWN 1.0f   // Seconds between attacks
#define MILITIA_ROLE_COUNT 3

static const float kMilitiaRoleHealthMult[MILITIA_ROLE_COUNT] = {1.25f, 1.0f, 0.82f};
static const float kMilitiaRoleDamageMult[MILITIA_ROLE_COUNT] = {0.88f, 1.32f, 0.72f};
static const float kMilitiaRoleSpeedMult[MILITIA_ROLE_COUNT] = {0.88f, 1.0f, 1.32f};
static const float kMilitiaRoleRangeBonus[MILITIA_ROLE_COUNT] = {0.0f, 0.35f, 0.95f};
static const float kMilitiaRoleCooldownMult[MILITIA_ROLE_COUNT] = {0.95f, 1.08f, 0.78f};

static MilitiaRole DetermineMilitiaRole(const CombatSystem *combat, int spawn_x, int spawn_y);
static float GetMilitiaCounterModifier(MilitiaRole role, UnitType enemy_type);
static float GetBarbarianCounterModifier(UnitType barbarian_type, MilitiaRole militia_role);

static WaveArchetype SelectWaveArchetype(const CombatSystem *combat, int age);
static void GetWaveComposition(WaveArchetype archetype, int wave_size, int wave_index, int *raiders, int *brutes, int *warriors);
static void ComputeSpawnPointForArchetype(WaveArchetype archetype, int wave_index, int spawn_idx, int wave_size, int *spawn_x, int *spawn_y);
static void SpawnBarbarianVariant(CombatSystem *combat, int grid_x, int grid_y, UnitType forced_type);
static float gTerritoryDefenseBonus = 0.0f;

void InitializeCombatSystem(CombatSystem *combat) {
    combat->unit_count = 0;
    combat->barbarian_spawn_timer = BARBARIAN_SPAWN_INTERVAL;  // Initialize in seconds
    combat->wave_count = 0;
    combat->difficulty_multiplier = 1.0f;
    combat->militia_count = 0;
    combat->barbarian_count = 0;
    combat->combat_active = false;
    combat->rally_x = 15.0f;
    combat->rally_y = 15.0f;
    combat->rally_active = false;
    combat->defense_x = 15.0f;
    combat->defense_y = 15.0f;
    combat->defense_radius = 6.0f;
    combat->defense_active = false;
    combat->target_priority = 0;
    combat->current_wave_archetype = WAVE_ARCHETYPE_NONE;
    for (int i = 0; i < MILITIA_ROLE_COUNT; i++) {
        combat->militia_role_counts[i] = 0;
    }
    
    for (int i = 0; i < MAX_UNITS; i++) {
        combat->units[i].alive = false;
        combat->units[i].hp = 0;
    }
}

const char* GetWaveArchetypeName(WaveArchetype archetype) {
    switch (archetype) {
        case WAVE_ARCHETYPE_SWARM: return "Swarm";
        case WAVE_ARCHETYPE_BALANCED: return "Balanced";
        case WAVE_ARCHETYPE_BRUTE_HEAVY: return "Brute-heavy";
        case WAVE_ARCHETYPE_RAIDER_HEAVY: return "Raider-heavy";
        default: return "None";
    }
}

const char* GetMilitiaRoleName(MilitiaRole role) {
    switch (role) {
        case MILITIA_ROLE_GUARD: return "Guard";
        case MILITIA_ROLE_SPEAR: return "Spear";
        case MILITIA_ROLE_SKIRMISHER: return "Skirmisher";
        default: return "Unknown";
    }
}

void GetMilitiaRoleCounts(const CombatSystem *combat, int *guards, int *spears, int *skirmishers) {
    if (!combat) return;
    if (guards) *guards = combat->militia_role_counts[MILITIA_ROLE_GUARD];
    if (spears) *spears = combat->militia_role_counts[MILITIA_ROLE_SPEAR];
    if (skirmishers) *skirmishers = combat->militia_role_counts[MILITIA_ROLE_SKIRMISHER];
}

const char* GetCombatCounterplayHint(const CombatSystem *combat) {
    static char hint[192];
    if (!combat || combat->militia_count <= 0) {
        snprintf(hint, sizeof(hint), "Train militia to field mixed roles: Guards hold, Spears break brutes, Skirmishers chase raiders.");
        return hint;
    }
    int guards = combat->militia_role_counts[MILITIA_ROLE_GUARD];
    int spears = combat->militia_role_counts[MILITIA_ROLE_SPEAR];
    int skirm = combat->militia_role_counts[MILITIA_ROLE_SKIRMISHER];
    if (combat->barbarian_count <= 0) {
        snprintf(hint, sizeof(hint), "Militia mix G:%d S:%d K:%d. Keep mixed roles ready for next wave.", guards, spears, skirm);
        return hint;
    }
    if (combat->current_wave_archetype == WAVE_ARCHETYPE_BRUTE_HEAVY) {
        snprintf(hint, sizeof(hint), "Brute-heavy wave: Spears counter best. Current mix G:%d S:%d K:%d.", guards, spears, skirm);
    } else if (combat->current_wave_archetype == WAVE_ARCHETYPE_RAIDER_HEAVY || combat->current_wave_archetype == WAVE_ARCHETYPE_SWARM) {
        snprintf(hint, sizeof(hint), "Raider pressure: Skirmishers excel chasing fast units. Mix G:%d S:%d K:%d.", guards, spears, skirm);
    } else {
        snprintf(hint, sizeof(hint), "Balanced fighting: Guards anchor while Spears and Skirmishers flex. Mix G:%d S:%d K:%d.", guards, spears, skirm);
    }
    return hint;
}

void SpawnMilitia(CombatSystem *combat, int grid_x, int grid_y) {
    if (combat->unit_count >= MAX_UNITS) return;
    if (combat->militia_count >= 100) return;  // Cap militia at 100
    
    int idx = combat->unit_count;
    Unit *unit = &combat->units[idx];
    
    unit->x = grid_x;
    unit->y = grid_y;
    unit->sub_x = (float)grid_x;
    unit->sub_y = (float)grid_y;
    unit->target_x = (float)grid_x;
    unit->target_y = (float)grid_y;
    unit->move_timer = 0.0f;
    unit->target_unit_idx = -1;
    unit->type = UNIT_TYPE_MILITIA;
    unit->militia_role = DetermineMilitiaRole(combat, grid_x, grid_y);
    int role_index = (int)unit->militia_role;
    if (role_index < 0 || role_index >= MILITIA_ROLE_COUNT) {
        role_index = MILITIA_ROLE_GUARD;
        unit->militia_role = MILITIA_ROLE_GUARD;
    }
    int role_hp = (int)(MILITIA_HEALTH * kMilitiaRoleHealthMult[role_index]);
    if (role_hp < 1) role_hp = 1;
    unit->hp = role_hp;
    unit->max_hp = role_hp;
    unit->is_attacking = false;
    unit->attack_cooldown = 0.0f;
    unit->alive = true;
    combat->militia_role_counts[role_index]++;
    
    combat->unit_count++;
    combat->militia_count++;
}

void SpawnBarbarian(CombatSystem *combat, int grid_x, int grid_y) {
    SpawnBarbarianVariant(combat, grid_x, grid_y, UNIT_TYPE_BARBARIAN);
}

static void SpawnBarbarianVariant(CombatSystem *combat, int grid_x, int grid_y, UnitType forced_type) {
    if (combat->unit_count >= MAX_UNITS) return;
    
    int idx = combat->unit_count;
    Unit *unit = &combat->units[idx];
    
    int max_hp = (int)(BARBARIAN_HEALTH * combat->difficulty_multiplier);
    
    unit->x = grid_x;
    unit->y = grid_y;
    unit->sub_x = (float)grid_x;
    unit->sub_y = (float)grid_y;
    int target_seed_x = (grid_x * 3 + grid_y * 5 + idx * 7 + combat->wave_count * 11) % 11;
    int target_seed_y = (grid_x * 5 + grid_y * 2 + idx * 11 + combat->wave_count * 3) % 11;
    unit->target_x = 10.0f + (float)target_seed_x;
    unit->target_y = 10.0f + (float)target_seed_y;
    unit->move_timer = 0.0f;
    unit->target_unit_idx = -1;
    unit->type = UNIT_TYPE_BARBARIAN;
    unit->militia_role = MILITIA_ROLE_GUARD;
    if (forced_type == UNIT_TYPE_BARBARIAN_RAIDER) {
        unit->type = UNIT_TYPE_BARBARIAN_RAIDER;
        max_hp = (int)(BARBARIAN_HEALTH * BARBARIAN_RAIDER_HEALTH_MULT * combat->difficulty_multiplier);
    } else if (forced_type == UNIT_TYPE_BARBARIAN_BRUTE) {
        unit->type = UNIT_TYPE_BARBARIAN_BRUTE;
        max_hp = (int)(BARBARIAN_HEALTH * BARBARIAN_BRUTE_HEALTH_MULT * combat->difficulty_multiplier);
    }
    unit->hp = max_hp;
    unit->max_hp = max_hp;
    unit->is_attacking = false;
    unit->attack_cooldown = 0.0f;
    unit->alive = true;
    
    combat->unit_count++;
    combat->barbarian_count++;
}

void KillUnit(CombatSystem *combat, int unit_idx) {
    if (unit_idx < 0 || unit_idx >= combat->unit_count) return;
    if (!combat->units[unit_idx].alive) return;
    
    Unit *unit = &combat->units[unit_idx];
    unit->alive = false;
    unit->hp = 0;
    
    if (unit->type == UNIT_TYPE_MILITIA) {
        int role_index = (int)unit->militia_role;
        if (role_index >= 0 && role_index < MILITIA_ROLE_COUNT && combat->militia_role_counts[role_index] > 0) {
            combat->militia_role_counts[role_index]--;
        }
        combat->militia_count--;
    } else {
        combat->barbarian_count--;
    }
    
    // Remove dead unit by swapping with last
    if (unit_idx < combat->unit_count - 1) {
        combat->units[unit_idx] = combat->units[combat->unit_count - 1];
    }
    combat->unit_count--;
}

float GetUnitDistance(float x1, float y1, float x2, float y2) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    return sqrtf(dx * dx + dy * dy);
}

static MilitiaRole DetermineMilitiaRole(const CombatSystem *combat, int spawn_x, int spawn_y) {
    int guards = combat->militia_role_counts[MILITIA_ROLE_GUARD];
    int spears = combat->militia_role_counts[MILITIA_ROLE_SPEAR];
    int skirm = combat->militia_role_counts[MILITIA_ROLE_SKIRMISHER];
    int minCount = guards;
    MilitiaRole role = MILITIA_ROLE_GUARD;
    if (spears < minCount) {
        minCount = spears;
        role = MILITIA_ROLE_SPEAR;
    }
    if (skirm < minCount) {
        role = MILITIA_ROLE_SKIRMISHER;
    }

    int tieSeed = (spawn_x * 17 + spawn_y * 31 + combat->wave_count * 7 + combat->militia_count) % 3;
    if (guards == spears && spears == skirm) {
        role = (MilitiaRole)tieSeed;
    }
    return role;
}

static float GetMilitiaCounterModifier(MilitiaRole role, UnitType enemy_type) {
    if (enemy_type == UNIT_TYPE_BARBARIAN_BRUTE) {
        if (role == MILITIA_ROLE_SPEAR) return 1.35f;
        if (role == MILITIA_ROLE_SKIRMISHER) return 0.78f;
    } else if (enemy_type == UNIT_TYPE_BARBARIAN_RAIDER) {
        if (role == MILITIA_ROLE_SKIRMISHER) return 1.30f;
        if (role == MILITIA_ROLE_GUARD) return 0.86f;
    } else if (enemy_type == UNIT_TYPE_BARBARIAN) {
        if (role == MILITIA_ROLE_GUARD) return 1.08f;
    }
    return 1.0f;
}

static float GetBarbarianCounterModifier(UnitType barbarian_type, MilitiaRole militia_role) {
    if (barbarian_type == UNIT_TYPE_BARBARIAN_BRUTE) {
        if (militia_role == MILITIA_ROLE_GUARD) return 1.12f;
        if (militia_role == MILITIA_ROLE_SPEAR) return 0.82f;
    } else if (barbarian_type == UNIT_TYPE_BARBARIAN_RAIDER) {
        if (militia_role == MILITIA_ROLE_SKIRMISHER) return 0.80f;
        if (militia_role == MILITIA_ROLE_GUARD) return 1.10f;
    }
    return 1.0f;
}

int FindNearestEnemyUnit(CombatSystem *combat, int unit_idx, float range) {
    if (unit_idx < 0 || unit_idx >= combat->unit_count) return -1;
    
    Unit *source = &combat->units[unit_idx];
    if (!source->alive) return -1;
    
    int nearest_idx = -1;
    float nearest_dist = range + 1.0f;
    
    for (int i = 0; i < combat->unit_count; i++) {
        if (i == unit_idx) continue;
        
        Unit *other = &combat->units[i];
        if (!other->alive) continue;
        
        // Different types are enemies
        if (other->type == source->type) continue;
        
        float dist = GetUnitDistance(source->sub_x, source->sub_y, 
                                   other->sub_x, other->sub_y);
        
        if (dist < nearest_dist) {
            nearest_dist = dist;
            nearest_idx = i;
        }
    }
    
    return nearest_idx;
}

static int FindPriorityEnemyUnit(CombatSystem *combat, int unit_idx, float range) {
    if (unit_idx < 0 || unit_idx >= combat->unit_count) return -1;
    Unit *source = &combat->units[unit_idx];
    if (!source->alive) return -1;

    int best_idx = -1;
    float best_dist = range + 1.0f;
    int best_hp = 0;

    for (int i = 0; i < combat->unit_count; i++) {
        if (i == unit_idx) continue;
        Unit *other = &combat->units[i];
        if (!other->alive || other->type == source->type) continue;

        float dist = GetUnitDistance(source->sub_x, source->sub_y, other->sub_x, other->sub_y);
        if (dist > range) continue;

        if (combat->target_priority == 1) {
            // Weakest first
            if (best_idx < 0 || other->hp < best_hp || (other->hp == best_hp && dist < best_dist)) {
                best_idx = i;
                best_hp = other->hp;
                best_dist = dist;
            }
        } else if (combat->target_priority == 2) {
            // Strongest first
            if (best_idx < 0 || other->hp > best_hp || (other->hp == best_hp && dist < best_dist)) {
                best_idx = i;
                best_hp = other->hp;
                best_dist = dist;
            }
        } else {
            // Nearest first (default)
            if (dist < best_dist) {
                best_idx = i;
                best_dist = dist;
            }
        }
    }

    return best_idx;
}

void UpdateUnitMovement(Unit *unit, float dt) {
    if (!unit->alive) return;
    
    float speed = (unit->type == UNIT_TYPE_MILITIA) ? MILITIA_MOVEMENT_SPEED : BARBARIAN_MOVEMENT_SPEED;
    if (unit->type == UNIT_TYPE_MILITIA) {
        int role_index = (int)unit->militia_role;
        if (role_index < 0 || role_index >= MILITIA_ROLE_COUNT) role_index = MILITIA_ROLE_GUARD;
        speed *= kMilitiaRoleSpeedMult[role_index];
    }
    if (unit->type == UNIT_TYPE_BARBARIAN_RAIDER) {
        speed *= BARBARIAN_RAIDER_SPEED_MULT;
    } else if (unit->type == UNIT_TYPE_BARBARIAN_BRUTE) {
        speed *= BARBARIAN_BRUTE_SPEED_MULT;
    }
    float dx = unit->target_x - unit->sub_x;
    float dy = unit->target_y - unit->sub_y;
    float dist = sqrtf(dx * dx + dy * dy);
    
    if (dist < 0.1f) {
        unit->sub_x = unit->target_x;
        unit->sub_y = unit->target_y;
        return;
    }
    
    float move_dist = speed * dt;
    if (move_dist > dist) {
        unit->sub_x = unit->target_x;
        unit->sub_y = unit->target_y;
    } else {
        float ratio = move_dist / dist;
        unit->sub_x += dx * ratio;
        unit->sub_y += dy * ratio;
    }
}

void UpdateUnitCombat(CombatSystem *combat, int unit_idx) {
    if (unit_idx < 0 || unit_idx >= combat->unit_count) return;
    
    Unit *unit = &combat->units[unit_idx];
    if (!unit->alive) return;
    
    // Reduce attack cooldown
    if (unit->attack_cooldown > 0.0f) {
        unit->attack_cooldown -= 0.016f;  // Approximately 1/60 second
    }
    
    // Find enemy to attack
    float attack_range = (unit->type == UNIT_TYPE_MILITIA) ? UNIT_ATTACK_RANGE : BARBARIAN_ATTACK_RANGE;
    if (unit->type == UNIT_TYPE_MILITIA) {
        int role_index = (int)unit->militia_role;
        if (role_index < 0 || role_index >= MILITIA_ROLE_COUNT) role_index = MILITIA_ROLE_GUARD;
        attack_range += kMilitiaRoleRangeBonus[role_index];
    }
    int target_idx = FindPriorityEnemyUnit(combat, unit_idx, attack_range);
    
    if (target_idx >= 0) {
        Unit *target = &combat->units[target_idx];
        
        // Move toward target if out of range
        if (unit->type == UNIT_TYPE_BARBARIAN) {
            float dist_to_target = GetUnitDistance(unit->sub_x, unit->sub_y, target->sub_x, target->sub_y);
            if (dist_to_target > attack_range) {
                unit->target_x = target->sub_x;
                unit->target_y = target->sub_y;
            }
        }
        
        // Apply damage if cooldown expired and in range
        if (unit->attack_cooldown <= 0.0f) {
            float dist_to_target = GetUnitDistance(unit->sub_x, unit->sub_y, target->sub_x, target->sub_y);
            if (dist_to_target <= attack_range) {
                int scaled_damage = (unit->type == UNIT_TYPE_MILITIA)
                    ? MILITIA_DAMAGE
                    : (int)(BARBARIAN_DAMAGE * combat->difficulty_multiplier);
                if (unit->type != UNIT_TYPE_MILITIA) {
                    scaled_damage = (int)(scaled_damage * (1.0f - gTerritoryDefenseBonus));
                    if (scaled_damage < 1) {
                        scaled_damage = 1;
                    }
                }
                if (unit->type == UNIT_TYPE_BARBARIAN_RAIDER) {
                    scaled_damage = (int)(scaled_damage * BARBARIAN_RAIDER_DAMAGE_MULT);
                } else if (unit->type == UNIT_TYPE_BARBARIAN_BRUTE) {
                    scaled_damage = (int)(scaled_damage * BARBARIAN_BRUTE_DAMAGE_MULT);
                }
                if (unit->type == UNIT_TYPE_MILITIA) {
                    int role_index = (int)unit->militia_role;
                    if (role_index < 0 || role_index >= MILITIA_ROLE_COUNT) role_index = MILITIA_ROLE_GUARD;
                    scaled_damage = (int)(scaled_damage * kMilitiaRoleDamageMult[role_index] * GetMilitiaCounterModifier(unit->militia_role, target->type));
                    if (scaled_damage < 1) scaled_damage = 1;
                    unit->attack_cooldown = UNIT_ATTACK_COOLDOWN * kMilitiaRoleCooldownMult[role_index];
                } else {
                    if (target->type == UNIT_TYPE_MILITIA) {
                        scaled_damage = (int)(scaled_damage * GetBarbarianCounterModifier(unit->type, target->militia_role));
                        if (scaled_damage < 1) scaled_damage = 1;
                    }
                    unit->attack_cooldown = UNIT_ATTACK_COOLDOWN;
                }
                
                target->hp -= scaled_damage;
                unit->is_attacking = true;
                
                // Kill if hp <= 0
                if (target->hp <= 0) {
                    KillUnit(combat, target_idx);
                    unit->is_attacking = false;
                    unit->target_unit_idx = -1;
                }
            }
        }
        
        unit->target_unit_idx = target_idx;
    } else {
        unit->is_attacking = false;
        unit->target_unit_idx = -1;
    }
}

bool IsUnitInCombat(CombatSystem *combat, int unit_idx) {
    if (!combat || unit_idx < 0 || unit_idx >= combat->unit_count) return false;
    Unit *unit = &combat->units[unit_idx];
    return unit->alive && unit->is_attacking;
}

void UpdateCombat(CombatSystem *combat, int age, int total_resources, float difficulty_modifier, float territory_defense_bonus, float dt) {
    if (age < 3) {  // Medieval age = 3
        combat->combat_active = false;
        return;
    }
    
    // Calculate difficulty multiplier based on age and settlement wealth
    // More wealth = stronger/more frequent waves
    float age_based_mult = 1.0f + (age * BARBARIAN_DIFFICULTY_AGE_SCALE) + (total_resources / BARBARIAN_DIFFICULTY_RESOURCE_DIVISOR);
    combat->difficulty_multiplier = age_based_mult * difficulty_modifier;
    if (combat->difficulty_multiplier < BARBARIAN_DIFFICULTY_MIN) combat->difficulty_multiplier = BARBARIAN_DIFFICULTY_MIN;
    if (combat->difficulty_multiplier > BARBARIAN_DIFFICULTY_MAX) combat->difficulty_multiplier = BARBARIAN_DIFFICULTY_MAX;
    gTerritoryDefenseBonus = territory_defense_bonus;
    if (gTerritoryDefenseBonus < 0.0f) gTerritoryDefenseBonus = 0.0f;
    if (gTerritoryDefenseBonus > 0.45f) gTerritoryDefenseBonus = 0.45f;
    
    // Update all units
    for (int i = 0; i < combat->unit_count; i++) {
        if (!combat->units[i].alive) continue;
        if (combat->units[i].type == UNIT_TYPE_MILITIA) {
            if (combat->defense_active) {
                float d = GetUnitDistance(combat->units[i].sub_x, combat->units[i].sub_y, combat->defense_x, combat->defense_y);
                if (d > combat->defense_radius) {
                    combat->units[i].target_x = combat->defense_x;
                    combat->units[i].target_y = combat->defense_y;
                }
            } else if (combat->rally_active) {
                if (!combat->units[i].is_attacking) {
                    combat->units[i].target_x = combat->rally_x;
                    combat->units[i].target_y = combat->rally_y;
                }
            }
        }
        
        UpdateUnitMovement(&combat->units[i], dt);
        UpdateUnitCombat(combat, i);
    }
    
    // Handle barbarian spawning with waves (timer in seconds)
    combat->barbarian_spawn_timer -= dt;
    
    if (combat->barbarian_spawn_timer <= 0) {
        int wave_index = combat->wave_count;
        int wave_size = 1 + (age - 3) / BARBARIAN_WAVE_AGE_STEP;
        int difficultyWaveBonus = (int)((combat->difficulty_multiplier - BARBARIAN_WAVE_DIFFICULTY_OFFSET) / BARBARIAN_WAVE_DIFFICULTY_SCALE);
        if (difficultyWaveBonus < 0) difficultyWaveBonus = 0;
        wave_size += difficultyWaveBonus;
        if (wave_index < BARBARIAN_WAVE_MEDIEVAL_GRACE_WAVES && wave_size > 2) {
            wave_size = 2;
        }
        if (wave_size < 1) wave_size = 1;
        if (wave_size > 10) wave_size = 10;

        WaveArchetype archetype = SelectWaveArchetype(combat, age);
        combat->current_wave_archetype = archetype;

        int raiders = 0, brutes = 0, warriors = 0;
        GetWaveComposition(archetype, wave_size, wave_index, &raiders, &brutes, &warriors);

        for (int i = 0; i < wave_size; i++) {
            int spawn_x = 0, spawn_y = 0;
            ComputeSpawnPointForArchetype(archetype, wave_index, i, wave_size, &spawn_x, &spawn_y);

            UnitType forced_type = UNIT_TYPE_BARBARIAN;
            if (raiders > 0) {
                forced_type = UNIT_TYPE_BARBARIAN_RAIDER;
                raiders--;
            } else if (brutes > 0) {
                forced_type = UNIT_TYPE_BARBARIAN_BRUTE;
                brutes--;
            } else if (warriors > 0) {
                warriors--;
            }

            SpawnBarbarianVariant(combat, spawn_x, spawn_y, forced_type);
        }
        combat->wave_count++;
        
        // Reset spawn timer (higher difficulty = faster waves)
        float spawnDenominator = BARBARIAN_SPAWN_INTERVAL_DENOM_BASE + combat->difficulty_multiplier * BARBARIAN_SPAWN_INTERVAL_DENOM_SCALE;
        if (spawnDenominator < 0.2f) spawnDenominator = 0.2f;
        float spawn_interval = BARBARIAN_SPAWN_INTERVAL / spawnDenominator;
        if (spawn_interval < BARBARIAN_MIN_SPAWN_INTERVAL) {
            spawn_interval = BARBARIAN_MIN_SPAWN_INTERVAL;
        }
        combat->barbarian_spawn_timer = spawn_interval;
    }
    
    combat->combat_active = (combat->barbarian_count > 0 || combat->militia_count > 0);
}

static WaveArchetype SelectWaveArchetype(const CombatSystem *combat, int age) {
    int phase = combat->wave_count / 3;
    int difficulty_band = (combat->difficulty_multiplier >= 2.6f) ? 2 : (combat->difficulty_multiplier >= 1.8f ? 1 : 0);
    int selector = (phase + age + difficulty_band) % 4;
    if (selector == 0) return WAVE_ARCHETYPE_SWARM;
    if (selector == 1) return WAVE_ARCHETYPE_BALANCED;
    if (selector == 2) return WAVE_ARCHETYPE_BRUTE_HEAVY;
    return WAVE_ARCHETYPE_RAIDER_HEAVY;
}

static void GetWaveComposition(WaveArchetype archetype, int wave_size, int wave_index, int *raiders, int *brutes, int *warriors) {
    float raider_ratio = WAVE_BALANCED_RAIDER_RATIO;
    float brute_ratio = WAVE_BALANCED_BRUTE_RATIO;
    switch (archetype) {
        case WAVE_ARCHETYPE_SWARM:
            raider_ratio = WAVE_SWARM_RAIDER_RATIO;
            brute_ratio = WAVE_SWARM_BRUTE_RATIO;
            break;
        case WAVE_ARCHETYPE_BALANCED:
            raider_ratio = WAVE_BALANCED_RAIDER_RATIO;
            brute_ratio = WAVE_BALANCED_BRUTE_RATIO;
            break;
        case WAVE_ARCHETYPE_BRUTE_HEAVY:
            raider_ratio = WAVE_BRUTE_HEAVY_RAIDER_RATIO;
            brute_ratio = WAVE_BRUTE_HEAVY_BRUTE_RATIO;
            break;
        case WAVE_ARCHETYPE_RAIDER_HEAVY:
            raider_ratio = WAVE_RAIDER_HEAVY_RAIDER_RATIO;
            brute_ratio = WAVE_RAIDER_HEAVY_BRUTE_RATIO;
            break;
        default:
            break;
    }

    int local_raiders = (int)(wave_size * raider_ratio);
    int local_brutes = (int)(wave_size * brute_ratio);
    int local_warriors = wave_size - local_raiders - local_brutes;
    if (wave_index < 2 && local_brutes > 0) {
        local_warriors += local_brutes;
        local_brutes = 0;
    }
    if (local_warriors < 0) local_warriors = 0;

    *raiders = local_raiders;
    *brutes = local_brutes;
    *warriors = local_warriors;
}

static void ComputeSpawnPointForArchetype(WaveArchetype archetype, int wave_index, int spawn_idx, int wave_size, int *spawn_x, int *spawn_y) {
    int edge = (wave_index + spawn_idx) % 4;
    int offset_seed = (wave_index * 11 + spawn_idx * 7 + 3) % MAP_W;

    if (archetype == WAVE_ARCHETYPE_SWARM) {
        edge = wave_index % 4;
        int center = (wave_index * 5 + 9) % MAP_W;
        int spread = spawn_idx - (wave_size / 2);
        offset_seed = center + spread * 2;
    } else if (archetype == WAVE_ARCHETYPE_RAIDER_HEAVY) {
        edge = (wave_index + spawn_idx * 2) % 4;
        offset_seed = (wave_index * 13 + spawn_idx * 11) % MAP_W;
    } else if (archetype == WAVE_ARCHETYPE_BRUTE_HEAVY) {
        edge = (wave_index / 2) % 4;
        int staging = (wave_index * 7 + 4) % MAP_W;
        offset_seed = staging + (spawn_idx / 2) * 3;
    }
    while (offset_seed < 0) offset_seed += MAP_W;

    if (edge == 0) {
        *spawn_x = offset_seed % MAP_W;
        *spawn_y = 0;
    } else if (edge == 1) {
        *spawn_x = offset_seed % MAP_W;
        *spawn_y = MAP_H - 1;
    } else if (edge == 2) {
        *spawn_x = 0;
        *spawn_y = offset_seed % MAP_H;
    } else {
        *spawn_x = MAP_W - 1;
        *spawn_y = offset_seed % MAP_H;
    }
}
