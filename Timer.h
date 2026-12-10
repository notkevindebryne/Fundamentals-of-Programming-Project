#pragma once
#include "config.h"

#define TURN_LIMIT_SEC 10

extern float gTurnLeftSec;
extern bool gTurnOn;
extern bool gTurnPause;
extern float gElapsedSec;

void ResetTurnTimer();
void ResetGameClock();
void UpdateClock();
void UpdateMatchClockOnly();
void DrawTimerUI(int posX, int posY);
void DrawTotalTimeUI(int posY = 18);
void DrawTurnTimerBar(int posX, int posY, int width);
