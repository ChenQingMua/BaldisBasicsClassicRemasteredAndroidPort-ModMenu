#pragma once

namespace bb {

struct Vector3 {
    float x;
    float y;
    float z;
};

struct GameObjects {
    bool ready;

    void* playerMovementClass;
    void* playerManagerClass;

    void* updateMethod;
    void* teleportMethod;
    void* getTransformMethod;
    void* getPositionMethod;
    void* getDeltaTimeMethod;
    void* useItemMethod;
    void* addItemMethod;
    int itmOffset;

    int pmOffset;
    int moveXOffset;
    int moveZOffset;
    int walkSpeedOffset;
    int runSpeedOffset;
    int staminaOffset;
    int heightOffset;
    int sensitivityOffset;
    int runningOffset;
    int addendImmuneOffset;
    int amOffset;
    int amMoveModsOffset;
    int plmOffset;
    int timeScaleOffset;
};

extern GameObjects g_game;

bool PrepareManager();

void* CurrentPlayerMovement();
void* PlayerManagerOf(void* movement);
void* PlayerItemManager();

typedef void (*FrameCallback)(void* self);

bool RegisterFrame(FrameCallback before, FrameCallback after);
void UnregisterFrame(FrameCallback before, FrameCallback after);

bool EnsureTick();

void SetSpeed(float multiplier);
float GetSpeed();

void SetNoclip(bool enabled);
bool GetNoclip();

void SetAntiPush(bool enabled);
bool GetAntiPush();

bool FlyAdjust(float delta);
bool FlySetStep(float step);
float FlyGetStep();
float FlyHeight();

void RestoreAll();

void ReapplyPending();

}
