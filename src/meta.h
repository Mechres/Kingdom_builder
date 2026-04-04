#ifndef META_H
#define META_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    int legacyPoints;
    int runsStarted;
    int runsWon;
    bool perkStarterSupplies;
    bool perkFoundersFire;
    bool perkMetalStockpile;
} MetaProgressData;

void InitializeMetaProgress(MetaProgressData *meta);
bool LoadMetaProgress(MetaProgressData *meta);
bool SaveMetaProgress(const MetaProgressData *meta);
const char *GetLastMetaError(void);

void ApplyMetaStarterPerks(const MetaProgressData *meta, int *food, int *wood, int *stone, int *metal, bool *grantCampfire);
void DescribeMetaStarterPerks(const MetaProgressData *meta, char *out, size_t outSize);
bool AddLegacyPoints(MetaProgressData *meta, int amount, const char *source, char *outMessage, size_t outMessageSize);

#endif // META_H
