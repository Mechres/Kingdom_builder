#include "meta.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>

static const char *META_FILE = "kingdom_builder_meta.dat";
static const uint32_t META_MAGIC = 0x4B424D54; // KBMT
static const uint32_t META_SCHEMA_VERSION = 1;
static char gLastMetaError[128] = "";

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t payloadSize;
} MetaHeader;

void InitializeMetaProgress(MetaProgressData *meta) {
    if (!meta) return;
    memset(meta, 0, sizeof(*meta));
}

const char *GetLastMetaError(void) {
    return gLastMetaError;
}

static void ClampMeta(MetaProgressData *meta) {
    if (!meta) return;
    if (meta->legacyPoints < 0) meta->legacyPoints = 0;
    if (meta->runsStarted < 0) meta->runsStarted = 0;
    if (meta->runsWon < 0) meta->runsWon = 0;
}

bool LoadMetaProgress(MetaProgressData *meta) {
    if (!meta) return false;

    FILE *file = fopen(META_FILE, "rb");
    if (!file) {
        InitializeMetaProgress(meta);
        gLastMetaError[0] = '\0';
        return true;
    }

    MetaHeader header = {0};
    if (fread(&header, sizeof(header), 1, file) != 1) {
        fclose(file);
        InitializeMetaProgress(meta);
        snprintf(gLastMetaError, sizeof(gLastMetaError), "Meta file header read failed");
        return false;
    }
    if (header.magic != META_MAGIC || header.version != META_SCHEMA_VERSION || header.payloadSize != sizeof(MetaProgressData)) {
        fclose(file);
        InitializeMetaProgress(meta);
        snprintf(gLastMetaError, sizeof(gLastMetaError), "Meta file version mismatch");
        return false;
    }
    if (fread(meta, sizeof(MetaProgressData), 1, file) != 1) {
        fclose(file);
        InitializeMetaProgress(meta);
        snprintf(gLastMetaError, sizeof(gLastMetaError), "Meta payload read failed");
        return false;
    }
    fclose(file);
    ClampMeta(meta);
    gLastMetaError[0] = '\0';
    return true;
}

bool SaveMetaProgress(const MetaProgressData *meta) {
    if (!meta) return false;

    FILE *file = fopen(META_FILE, "wb");
    if (!file) {
        snprintf(gLastMetaError, sizeof(gLastMetaError), "Failed to open meta file for writing");
        return false;
    }
    MetaHeader header = {META_MAGIC, META_SCHEMA_VERSION, (uint32_t)sizeof(MetaProgressData)};
    if (fwrite(&header, sizeof(header), 1, file) != 1 ||
        fwrite(meta, sizeof(MetaProgressData), 1, file) != 1) {
        fclose(file);
        snprintf(gLastMetaError, sizeof(gLastMetaError), "Failed to write meta data");
        return false;
    }
    fclose(file);
    gLastMetaError[0] = '\0';
    return true;
}

void ApplyMetaStarterPerks(const MetaProgressData *meta, int *food, int *wood, int *stone, int *metal, bool *grantCampfire) {
    if (!meta) return;
    if (meta->perkStarterSupplies) {
        if (food) *food += 10;
        if (wood) *wood += 8;
        if (stone) *stone += 4;
    }
    if (meta->perkFoundersFire && grantCampfire) {
        *grantCampfire = true;
    }
    if (meta->perkMetalStockpile && metal) {
        *metal += 6;
    }
}

void DescribeMetaStarterPerks(const MetaProgressData *meta, char *out, size_t outSize) {
    if (!out || outSize == 0) return;
    if (!meta) {
        snprintf(out, outSize, "No meta perks active.");
        return;
    }

    int wrote = 0;
    wrote += snprintf(out + wrote, outSize > (size_t)wrote ? outSize - (size_t)wrote : 0, "Perks:");
    if (meta->perkStarterSupplies) {
        wrote += snprintf(out + wrote, outSize > (size_t)wrote ? outSize - (size_t)wrote : 0, " Starter Supplies");
    }
    if (meta->perkFoundersFire) {
        wrote += snprintf(out + wrote, outSize > (size_t)wrote ? outSize - (size_t)wrote : 0, " Founder's Fire");
    }
    if (meta->perkMetalStockpile) {
        wrote += snprintf(out + wrote, outSize > (size_t)wrote ? outSize - (size_t)wrote : 0, " Metal Stockpile");
    }
    if (!meta->perkStarterSupplies && !meta->perkFoundersFire && !meta->perkMetalStockpile) {
        snprintf(out, outSize, "Perks: none yet (earn Legacy Points by reaching new ages/wins).");
    }
}

bool AddLegacyPoints(MetaProgressData *meta, int amount, const char *source, char *outMessage, size_t outMessageSize) {
    if (!meta || amount <= 0) return false;
    meta->legacyPoints += amount;
    if (outMessage && outMessageSize > 0) {
        snprintf(outMessage, outMessageSize, "+%d Legacy Points (%s). Total: %d", amount, source ? source : "progress", meta->legacyPoints);
    }

    bool unlocked = true;
    while (unlocked) {
        unlocked = false;
        if (!meta->perkStarterSupplies && meta->legacyPoints >= 5) {
            meta->perkStarterSupplies = true;
            unlocked = true;
        } else if (!meta->perkFoundersFire && meta->legacyPoints >= 10) {
            meta->perkFoundersFire = true;
            unlocked = true;
        } else if (!meta->perkMetalStockpile && meta->legacyPoints >= 18) {
            meta->perkMetalStockpile = true;
            unlocked = true;
        }
    }

    return true;
}
