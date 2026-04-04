#include "combat.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>

#define MILITIA_SPAWN_RATE 5        // Ticks between militia spawns per barracks
#define BARBARIAN_SPAWN_INTERVAL 45 // Initial ticks between barbarian waves
#define MILITIA_HEALTH 100
#define MILITIA_DAMAGE 20
#define MILITIA_SPEED 0.5f          // Tiles per second
#define BARBARIAN_HEALTH 60
#define BARBARIAN_DAMAGE 15
#define BARBARIAN_SPEED 0.33f       // Tiles per second (slower)
#define UNIT_ATTACK_COOLDOWN 1.0f   // Seconds between attacks

void InitializeCombatSystem(CombatSystem *combat) {
    combat->unit_count = 0;
    combat->barbarian_spawn_timer = 0;
    combat->wave_count = 0;
    combat->difficulty_multiplier = 1.0f;
    combat->militia_count = 0;
    combat->barbarian_count = 0;
    combat->combat_active = false;
    
    for (int i = 0; i < MAX_UNITS; i++) {
        combat->units[i].alive = false;
        combat->units[i].hp = 0;
    }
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
    unit->hp = MILITIA_HEALTH;
    unit->max_hp = MILITIA_HEALTH;
    unit->move_timer = 0.0f;
    unit->target_unit_idx = -1;
    unit->type = UNIT_TYPE_MILITIA;
    unit->is_attacking = false;
    unit->attack_cooldown = 0.0f;
    unit->alive = true;
    
    combat->unit_count++;
    combat->militia_count++;
}

void SpawnBarbarian(CombatSystem *combat, int grid_x, int grid_y) {
    if (combat->unit_count >= MAX_UNITS) return;
    
    int idx = combat->unit_count;
    Unit *unit = &combat->units[idx];
    
    int max_hp = (int)(BARBARIAN_HEALTH * combat->difficulty_multiplier);
    
    unit->x = grid_x;
    unit->y = grid_y;
    unit->sub_x = (float)grid_x;
    unit->sub_y = (float)grid_y;
    unit->target_x = 15.0f + (rand() % 10);  // Random patrol target
    unit->target_y = 15.0f + (rand() % 10);
    unit->hp = max_hp;
    unit->max_hp = max_hp;
    unit->move_timer = 0.0f;
    unit->target_unit_idx = -1;
    unit->type = UNIT_TYPE_BARBARIAN;
    unit->is_attacking = false;
    unit->attack_cooldown = 0.0f;
    unit->alive = true;
    
    combat->unit_count++;
    combat->barbarian_count++;
    combat->wave_count++;
}

void KillUnit(CombatSystem *combat, int unit_idx) {
    if (unit_idx < 0 || unit_idx >= combat->unit_count) return;
    if (!combat->units[unit_idx].alive) return;
    
    Unit *unit = &combat->units[unit_idx];
    unit->alive = false;
    unit->hp = 0;
    
    if (unit->type == UNIT_TYPE_MILITIA) {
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

void UpdateUnitMovement(Unit *unit, float dt) {
    if (!unit->alive) return;
    
    float speed = (unit->type == UNIT_TYPE_MILITIA) ? MILITIA_SPEED : BARBARIAN_SPEED;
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
    int target_idx = FindNearestEnemyUnit(combat, unit_idx, attack_range);
    
    if (target_idx >= 0) {
        Unit *target = &combat->units[target_idx];
        
        // Apply damage if cooldown expired
        if (unit->attack_cooldown <= 0.0f) {
            int damage = (unit->type == UNIT_TYPE_MILITIA) ? MILITIA_DAMAGE : BARBARIAN_DAMAGE;
            int scaled_damage = (int)(damage * combat->difficulty_multiplier);
            
            target->hp -= scaled_damage;
            unit->attack_cooldown = UNIT_ATTACK_COOLDOWN;
            unit->is_attacking = true;
            
            // Kill if hp <= 0
            if (target->hp <= 0) {
                KillUnit(combat, target_idx);
                unit->is_attacking = false;
                unit->target_unit_idx = -1;
            }
        }
        
        unit->target_unit_idx = target_idx;
    } else {
        unit->is_attacking = false;
        unit->target_unit_idx = -1;
    }
}

void UpdateCombat(CombatSystem *combat, int age, int total_resources, float dt) {
    if (age < 3) {  // Medieval age = 3
        combat->combat_active = false;
        return;
    }
    
    // Calculate difficulty multiplier
    combat->difficulty_multiplier = 1.0f + (age * 0.2f) + (total_resources / 500.0f);
    
    // Update all units
    for (int i = 0; i < combat->unit_count; i++) {
        if (!combat->units[i].alive) continue;
        
        UpdateUnitMovement(&combat->units[i], dt);
        UpdateUnitCombat(combat, i);
    }
    
    // Handle barbarian spawning
    combat->barbarian_spawn_timer -= (int)(dt * 60.0f);  // Convert to ticks
    
    if (combat->barbarian_spawn_timer <= 0) {
        // Spawn 1 barbarian at random edge
        int edge = rand() % 4;
        int spawn_x = (edge < 2) ? (edge * 29) : (10 + rand() % 10);
        int spawn_y = (edge >= 2) ? (edge - 2) * 29 : (10 + rand() % 10);
        
        SpawnBarbarian(combat, spawn_x, spawn_y);
        
        // Reset spawn timer (decreases as difficulty increases)
        int spawn_interval = (int)(BARBARIAN_SPAWN_INTERVAL / combat->difficulty_multiplier);
        combat->barbarian_spawn_timer = spawn_interval;
    }
    
    combat->combat_active = (combat->barbarian_count > 0 || combat->militia_count > 0);
}
