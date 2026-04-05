#include "save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <direct.h>

static char gLastSlotError[160] = "";
static char gLastSlotRecoveryHint[192] = "";
static const uint32_t SLOT_SAVE_MAGIC = 0x4B425356; // KBSV

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t payload_size;
} SlotHeader;

static const char *GetSaveFilename(int slot_number) {
    static char filename[256];
    if (slot_number == -1) {
        snprintf(filename, sizeof(filename), "%s/quicksave.json", SAVE_DIR);
    } else {
        snprintf(filename, sizeof(filename), "%s/save_slot_%d.dat", SAVE_DIR, slot_number);
    }
    return filename;
}

static const char *GetAgeLabel(Age age) {
    switch (age) {
        case AGE_STONE: return "Stone";
        case AGE_BRONZE: return "Bronze";
        case AGE_IRON: return "Iron";
        case AGE_MEDIEVAL: return "Medieval";
        default: return "Unknown";
    }
}

static int CountActiveVillagers(Villager villagers[MAX_VILLAGERS]) {
    int total = 0;
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        if (villagers[i].active) total++;
    }
    return total;
}

static bool PopulateMetadataFromSaveData(GameSaveData *data, SaveSlotMetadata *out_meta) {
    if (!data || !out_meta) return false;
    out_meta->age = data->currentAge;
    out_meta->food = data->food;
    out_meta->wood = data->wood;
    out_meta->stone = data->stone;
    out_meta->metal = data->metal;
    out_meta->population = CountActiveVillagers(data->villagers);
    return true;
}

static bool ReadSaveDataFromSlot(int slot_number, GameSaveData *out_data) {
    if (slot_number < 0 || slot_number >= MAX_SAVE_SLOTS || !out_data) {
        return false;
    }
    const char *originalSaveFile = SAVE_FILE;
    char slotPath[256];
    snprintf(slotPath, sizeof(slotPath), "%s", GetSaveFilename(slot_number));
    SAVE_FILE = slotPath;
    bool ok = LoadGame(&out_data->currentAge, &out_data->food, &out_data->wood, &out_data->stone, &out_data->metal, &out_data->stability,
                       out_data->huts, out_data->gatherers, out_data->campfires, out_data->roads,
                       out_data->mines, out_data->workshops, out_data->villagers);
    SAVE_FILE = originalSaveFile;
    return ok;
}

void InitializeSaveSystem(void) {
    struct stat st = {0};
    
    // Create saves directory if it doesn't exist
    if (stat(SAVE_DIR, &st) == -1) {
        #ifdef _WIN32
            _mkdir(SAVE_DIR);
        #else
            mkdir(SAVE_DIR, 0700);
        #endif
    }
}

static void WriteSaveFile(const char *filename, GameSaveData *data) {
    FILE *file = fopen(filename, "w");
    if (!file) {
        printf("ERROR: Could not open save file for writing: %s\n", filename);
        return;
    }
    
    // Write JSON manually
    fprintf(file, "{\n");
    fprintf(file, "  \"version\": %d,\n", SAVE_VERSION);
    fprintf(file, "  \"timestamp\": %ld,\n", time(NULL));
    fprintf(file, "  \"game_state\": {\n");
    fprintf(file, "    \"food\": %d,\n", data->food);
    fprintf(file, "    \"wood\": %d,\n", data->wood);
    fprintf(file, "    \"stone\": %d,\n", data->stone);
    fprintf(file, "    \"metal\": %d,\n", data->metal);
    fprintf(file, "    \"stability\": %.2f\n", data->stability);
    fprintf(file, "  }\n");
    fprintf(file, "}\n");
    
    fclose(file);
}

static bool ReadSaveFile(const char *filename, GameSaveData *out_data) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        printf("ERROR: Could not open save file for reading: %s\n", filename);
        return false;
    }
    
    // Simple manual JSON parsing
    char line[512];
    memset(out_data, 0, sizeof(GameSaveData));
    
    while (fgets(line, sizeof(line), file)) {
        // Parse each line looking for key-value pairs
        if (strstr(line, "\"food\":")) sscanf(line, " \"food\": %d", &out_data->food);
        else if (strstr(line, "\"wood\":")) sscanf(line, " \"wood\": %d", &out_data->wood);
        else if (strstr(line, "\"stone\":")) sscanf(line, " \"stone\": %d", &out_data->stone);
        else if (strstr(line, "\"metal\":")) sscanf(line, " \"metal\": %d", &out_data->metal);
        else if (strstr(line, "\"stability\":")) sscanf(line, " \"stability\": %f", &out_data->stability);
    }
    
    fclose(file);
    return true;
}

bool PersistGameToFile(int slot_number, GameSaveData *data) {
    if (slot_number < 0 || slot_number >= MAX_SAVE_SLOTS) {
        printf("ERROR: Invalid save slot: %d\n", slot_number);
        return false;
    }
    
    if (!data) {
        printf("ERROR: Save data is NULL\n");
        return false;
    }
    
    const char *filename = GetSaveFilename(slot_number);
    WriteSaveFile(filename, data);
    printf("Game saved to slot %d: %s\n", slot_number, filename);
    return true;
}

bool RestoreGameFromFile(int slot_number, GameSaveData *out_data) {
    if (slot_number < 0 || slot_number >= MAX_SAVE_SLOTS) {
        printf("ERROR: Invalid save slot: %d\n", slot_number);
        return false;
    }
    
    if (!out_data) {
        printf("ERROR: Output data is NULL\n");
        return false;
    }
    
    const char *filename = GetSaveFilename(slot_number);
    
    // Check if file exists
    FILE *test = fopen(filename, "r");
    if (!test) {
        printf("ERROR: Save file does not exist: %s\n", filename);
        return false;
    }
    fclose(test);
    
    bool success = ReadSaveFile(filename, out_data);
    if (success) {
        printf("Game loaded from slot %d: %s\n", slot_number, filename);
    }
    return success;
}

bool DeleteSave(int slot_number) {
    if (slot_number < 0 || slot_number >= MAX_SAVE_SLOTS) {
        printf("ERROR: Invalid save slot: %d\n", slot_number);
        return false;
    }
    
    const char *filename = GetSaveFilename(slot_number);
    if (remove(filename) == 0) {
        printf("Save deleted from slot %d\n", slot_number);
        return true;
    }
    printf("ERROR: Could not delete save from slot %d\n", slot_number);
    return false;
}

SaveInfo GetSaveInfo(int slot_number) {
    SaveInfo info = {0};
    info.slot_number = slot_number;
    info.is_empty = true;
    
    const char *filename = GetSaveFilename(slot_number);
    strcpy(info.filename, filename);
    
    FILE *file = fopen(filename, "r");
    if (file) {
        struct stat st;
        stat(filename, &st);
        info.timestamp = st.st_mtime;
        info.is_empty = false;
        fclose(file);
    }
    
    return info;
}

bool SaveExists(int slot_number) {
    if (slot_number < 0 || slot_number >= MAX_SAVE_SLOTS) {
        return false;
    }
    
    const char *filename = GetSaveFilename(slot_number);
    FILE *file = fopen(filename, "r");
    if (file) {
        fclose(file);
        return true;
    }
    return false;
}

bool ValidateSaveFile(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) return false;
    
    // Simple validation: check for required fields
    char line[512];
    bool has_version = false;
    bool has_resources = false;
    
    while (fgets(line, sizeof(line), file)) {
        if (strstr(line, "\"version\":")) has_version = true;
        if (strstr(line, "\"food\":")) has_resources = true;
    }
    
    fclose(file);
    return has_version && has_resources;
}

const char *GetLastSlotError(void) {
    return gLastSlotError;
}

const char *GetLastSlotRecoveryHint(void) {
    return gLastSlotRecoveryHint;
}

static void SetSlotError(const char *error, const char *hint) {
    snprintf(gLastSlotError, sizeof(gLastSlotError), "%s", (error && error[0]) ? error : "Unknown slot error");
    snprintf(gLastSlotRecoveryHint, sizeof(gLastSlotRecoveryHint), "%s", (hint && hint[0]) ? hint : "Try another slot or create a new save.");
}

bool GetSaveSlotMetadata(int slot_number, SaveSlotMetadata *out_meta) {
    if (!out_meta || slot_number < 0 || slot_number >= MAX_SAVE_SLOTS) {
        return false;
    }

    memset(out_meta, 0, sizeof(*out_meta));
    const char *filename = GetSaveFilename(slot_number);
    FILE *f = fopen(filename, "rb");
    if (!f) {
        out_meta->exists = false;
        return true;
    }
    fclose(f);

    struct stat st = {0};
    if (stat(filename, &st) == 0) {
        out_meta->timestamp = st.st_mtime;
    }

    SlotHeader header = {0};
    FILE *headerFile = fopen(filename, "rb");
    if (headerFile) {
        if (fread(&header, sizeof(header), 1, headerFile) == 1 && header.magic == SLOT_SAVE_MAGIC) {
            out_meta->schema_version = header.version;
        } else {
            out_meta->schema_version = 1; // legacy raw blob
            out_meta->is_legacy = true;
        }
        fclose(headerFile);
    }

    GameSaveData data = {0};
    if (ReadSaveDataFromSlot(slot_number, &data)) {
        out_meta->exists = true;
        out_meta->is_compatible = true;
        PopulateMetadataFromSaveData(&data, out_meta);
        return true;
    }

    const char *err = GetLastSaveError();
    out_meta->exists = true;
    out_meta->is_compatible = false;
    out_meta->is_legacy = (err && strstr(err, "Legacy"));
    out_meta->schema_version = 0;
    return true;
}

bool QuickSave(GameSaveData *data) {
    const char *filename = GetSaveFilename(-1);
    WriteSaveFile(filename, data);
    printf("Quick save successful: %s\n", filename);
    return true;
}

bool QuickLoad(GameSaveData *out_data) {
    const char *filename = GetSaveFilename(-1);
    if (!SaveExists(-1)) {
        printf("No quick save found\n");
        return false;
    }
    
    bool result = ReadSaveFile(filename, out_data);
    if (result) {
        printf("Quick load successful: %s\n", filename);
    }
    return result;
}

// Save/load wrapper functions for menu UI slot operations
bool SaveGameToSlot(int slot_number, Age age, int food, int wood, int stone, int metal, float stability,
                    bool huts[MAP_W][MAP_H], bool gatherers[MAP_W][MAP_H],
                    bool campfires[MAP_W][MAP_H], bool roads[MAP_W][MAP_H],
                    bool mines[MAP_W][MAP_H], bool workshops[MAP_W][MAP_H], Villager villagers[MAX_VILLAGERS]) {
    if (slot_number < 0 || slot_number >= MAX_SAVE_SLOTS) {
        SetSlotError("Invalid save slot selected.", "Pick a slot between 1 and 5.");
        return false;
    }

    const char *originalSaveFile = SAVE_FILE;
    char slotPath[256];
    snprintf(slotPath, sizeof(slotPath), "%s", GetSaveFilename(slot_number));
    SAVE_FILE = slotPath;
    bool saved = SaveGame(age, food, wood, stone, metal, stability, huts, gatherers, campfires, roads, mines, workshops, villagers);
    SAVE_FILE = originalSaveFile;
    if (!saved) {
        SetSlotError(GetLastSaveError(), "Check disk permissions/free space, then retry.");
        return false;
    }

    gLastSlotError[0] = '\0';
    gLastSlotRecoveryHint[0] = '\0';
    printf("Game saved to slot %d: %s (%s Age)\n", slot_number + 1, slotPath, GetAgeLabel(age));
    return true;
}

bool LoadGameFromSlot(int slot_number, Age *age, int *food, int *wood, int *stone, int *metal, float *stability,
                      bool huts[MAP_W][MAP_H], bool gatherers[MAP_W][MAP_H],
                      bool campfires[MAP_W][MAP_H], bool roads[MAP_W][MAP_H],
                      bool mines[MAP_W][MAP_H], bool workshops[MAP_W][MAP_H], Villager villagers[MAX_VILLAGERS]) {
    if (slot_number < 0 || slot_number >= MAX_SAVE_SLOTS) {
        SetSlotError("Invalid load slot selected.", "Pick a slot between 1 and 5.");
        return false;
    }

    if (!SaveExists(slot_number)) {
        SetSlotError("That slot is empty.", "Save to this slot first, or pick another slot.");
        return false;
    }

    const char *originalSaveFile = SAVE_FILE;
    char slotPath[256];
    snprintf(slotPath, sizeof(slotPath), "%s", GetSaveFilename(slot_number));
    SAVE_FILE = slotPath;
    bool loaded = LoadGame(age, food, wood, stone, metal, stability, huts, gatherers, campfires, roads, mines, workshops, villagers);
    SAVE_FILE = originalSaveFile;
    if (!loaded) {
        const char *err = GetLastSaveError();
        const char *hint = "Try loading another slot. If this keeps happening, create a fresh save.";
        if (err && strstr(err, "Unsupported save version")) {
            hint = "Load this save with a matching/newer game build, then re-save.";
        } else if (err && strstr(err, "payload mismatch")) {
            hint = "This save is from a different build. Try another slot or update the game.";
        } else if (err && strstr(err, "truncated")) {
            hint = "This save appears incomplete. Try another slot, then overwrite this one.";
        } else if (err && strstr(err, "Legacy")) {
            hint = "Legacy save could not be migrated. Load another slot and save again.";
        }
        SetSlotError(err, hint);
        return false;
    }

    gLastSlotError[0] = '\0';
    gLastSlotRecoveryHint[0] = '\0';
    printf("Game loaded from slot %d: %s\n", slot_number + 1, slotPath);
    return true;
}
