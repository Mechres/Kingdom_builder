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

// Initialization
void InitializeSaveSystem(void);

// Save/Load operations (wrapper functions)
bool PersistGameToFile(int slot_number, GameSaveData *data);
bool RestoreGameFromFile(int slot_number, GameSaveData *out_data);
bool DeleteSave(int slot_number);

// Simple save/load operations (for UI menu - stores placeholder for now)
bool SaveGameToSlot(int slot_number);
bool LoadGameFromSlot(int slot_number);

// Utilities
SaveInfo GetSaveInfo(int slot_number);
bool SaveExists(int slot_number);
bool ValidateSaveFile(const char *filename);

// Quick save
bool QuickSave(GameSaveData *data);
bool QuickLoad(GameSaveData *out_data);

#endif // SAVE_H
