#include "save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <direct.h>

static const char *GetSaveFilename(int slot_number) {
    static char filename[256];
    if (slot_number == -1) {
        snprintf(filename, sizeof(filename), "%s/quicksave.json", SAVE_DIR);
    } else {
        snprintf(filename, sizeof(filename), "%s/save_slot_%d.json", SAVE_DIR, slot_number);
    }
    return filename;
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

bool QuickSave(GameSaveData *data) {
    const char *filename = GetSaveFilename(-1);
    WriteSaveFile(filename, data);
    printf("Quick save successful: %s\n", filename);
    return true;
}

bool QuickLoad(GameSaveData *out_data) {
    const char *filename = GetSaveFilename(-1);
    FILE *test = fopen(filename, "r");
    if (!test) {
        printf("No quick save available\n");
        return false;
    }
    fclose(test);
    return ReadSaveFile(filename, out_data);
}
