#pragma once
#include "config.h"

void resetdata();
int testboard();
int checkboard(int row, int col);
bool saveGameData(const string& filename);
bool loadGameData(const string& filename);
