#pragma once
#include "config.h"

// =====================================================================
// LƯU CÀI ĐẶT VÀ THỐNG KÊ RA FILE (settings.txt, stats.txt)
// =====================================================================

void LoadSettings();  // Gọi sau InitWindow
void SaveSettings();

struct GameStats {
    int pvp[3];        // [0] X thắng, [1] O thắng, [2] hòa
    int pvb[3][3];     // [độ khó][0 thắng, 1 thua, 2 hòa] (tính theo người chơi)
    int charWins[TOTAL_CHARS];
};

extern GameStats gStats;

void LoadStats();
void SaveStats();
void ResetStats();
// winner: 1 (X), -1 (O), 0 (hòa). botDiff: -1 nếu PvP
void RecordMatchResult(int winner, int botDiff);
