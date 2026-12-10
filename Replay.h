#pragma once
#include "config.h"

// Hàm thực thi màn hình Replay xem lại toàn bộ diễn biến ván chơi
void RunReplayMatch(const vector<CellPos>& historyMoves, int winner, const vector<CellPos>& winLine, int p1Char, int p2Char);
