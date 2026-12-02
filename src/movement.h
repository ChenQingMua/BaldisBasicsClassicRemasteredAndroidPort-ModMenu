#pragma once

namespace bb {

void MovementSetSpeed(float multiplier);
float MovementGetSpeed();

void MovementSetNoclip(bool enabled);
bool MovementGetNoclip();

void MovementSetAntiPush(bool enabled);
bool MovementGetAntiPush();

bool MovementFlyAdjust(float delta);
bool MovementFlySetStep(float step);
float MovementFlyGetStep();
float MovementFlyHeight();

void MovementRestore();

}
