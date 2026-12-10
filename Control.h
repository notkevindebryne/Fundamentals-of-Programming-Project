#pragma once
#include "config.h"

void startgame();
void exitgame();
void moveright();
void moveleft();
void moveup();
void movedown();
void moveto(int direction);
void PvP(bool resume = false);
void PvB(int diff, bool resume = false);
