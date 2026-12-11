#pragma once
#include "config.h"

struct MatchStart {
    bool hasSnapshot = false;
    int board[MAX_BOARD][MAX_BOARD] = {};
    bool xTurn = true;
    CellPos lastMove{-1, -1};
};

const MatchStart& GetMatchStart();
int StoneForMove(size_t index);

void resetdata();
int testboard();
int checkboard(int row, int col);
bool saveGameData(const string& filename);
bool loadGameData(const string& filename);
