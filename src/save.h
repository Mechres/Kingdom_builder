#ifndef SAVE_H
#define SAVE_H

#include <time.h>
#include <stdbool.h>
#include "sim.h"

#define MAX_SAVE_SLOTS 5
#define SAVE_DIR "saves"
#define SAVE_VERSION 1

typedef struct {
    int slot_number;
    time_t timestamp;
    int playtime_seconds;
    bool is_empty;
    char filename[256];
} SaveInfo;

typedef struct {
    bool exists;
    bool is_compatible;
    bool is_legacy;
    unsigned int schema_version;
    time_t timestamp;
    Age age;
    int food;
    int wood;
    int stone;
    int metal;
    int population;
} SaveSlotMetadata;

// Initialization
void InitializeSaveSystem(void);

// Save/Load operations (wrapper functions)
bool PersistGameToFile(int slot_number, GameSaveData *data);
bool RestoreGameFromFile(int slot_number, GameSaveData *out_data);
bool DeleteSave(int slot_number);

// Save/load operations for UI slots
bool SaveGameToSlot(int slot_number, Age age, int food, int wood, int stone, int metal, float stability,
                    bool huts[MAP_W][MAP_H], bool gatherers[MAP_W][MAP_H],
                    bool campfires[MAP_W][MAP_H], bool roads[MAP_W][MAP_H],
                    bool mines[MAP_W][MAP_H], bool workshops[MAP_W][MAP_H], Villager villagers[MAX_VILLAGERS]);
bool LoadGameFromSlot(int slot_number, Age *age, int *food, int *wood, int *stone, int *metal, float *stability,
                      bool huts[MAP_W][MAP_H], bool gatherers[MAP_W][MAP_H],
                      bool campfires[MAP_W][MAP_H], bool roads[MAP_W][MAP_H],
                      bool mines[MAP_W][MAP_H], bool workshops[MAP_W][MAP_H], Villager villagers[MAX_VILLAGERS]);

// Utilities
SaveInfo GetSaveInfo(int slot_number);
bool GetSaveSlotMetadata(int slot_number, SaveSlotMetadata *out_meta);
bool SaveExists(int slot_number);
bool ValidateSaveFile(const char *filename);
const char *GetLastSlotError(void);
const char *GetLastSlotRecoveryHint(void);

// Quick save
bool QuickSave(GameSaveData *data);
bool QuickLoad(GameSaveData *out_data);

#endif // SAVE_H
