#pragma once

namespace bb {

enum {
    kFeatureIgnoreBaldi = 0,
    kFeatureIgnoreNull,
    kFeatureIgnoreCrafters,
    kFeatureIgnorePrincipal,
    kFeatureIgnorePlaytime,
    kFeatureInfiniteStamina,
    kPlayerFeatureCount,
};

struct PlayerFeatureInfo {
    int id;
    const char* key;
    const char* title;
};

extern const PlayerFeatureInfo kPlayerFeatures[kPlayerFeatureCount];

bool PreparePlayer();

bool SetPlayerFeature(int id, bool enabled);
bool IsPlayerFeatureEnabled(int id);
int PlayerFeatureHookCount(int id);

}
