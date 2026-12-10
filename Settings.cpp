#include "Settings.h"
#include "View.h"
#include <cstring>
#include <sstream>
#include "PixelFx.h"

#define SETTINGS_FILE "settings.txt"
#define STATS_FILE "stats.txt"

GameStats gStats;

void LoadSettings() {
    ifstream in(SETTINGS_FILE);
    if (!in.is_open()) in.open(SETTINGS_FILE ".bak"); // file hỏng/mất -> dùng bản sao lưu
    if (!in.is_open()) return;
    string key;
    bool wantFullscreen = false;
    auto clamp100 = [](int v) { return v < 0 ? 0 : (v > 100 ? 100 : v); };
    while (in >> key) {
        int v = 0;
        if (!(in >> v)) break;
        if (key == "lang") _lang = (v == 1) ? LANG_EN : LANG_VI;
        else if (key == "sound") _sound = (v != 0);
        else if (key == "block2") _block2ends = (v != 0);
        else if (key == "fullscreen") wantFullscreen = (v != 0);
        else if (key == "time") {
            if (v == 0 || v == 10 || v == 15 || v == 20 || v == 30 || v == 60) _turnTimeLimit = v;
        }
        else if (key == "p1") { if (v >= 0 && v < TOTAL_CHARS) _player1Char = v; }
        else if (key == "p2") { if (v >= 0 && v < TOTAL_CHARS) _player2Char = v; }
        else if (key == "music") gMusicVol = clamp100(v);
        else if (key == "sfx") gSfxVol = clamp100(v);
        else if (key == "shake") gShakeOn = (v != 0);
        else if (key == "particles") gParticlesOn = (v != 0);
        else if (key == "fps") gShowFps = (v != 0);
    }
    if (wantFullscreen && !_fullscreen) ToggleGameFullscreen();
}

void SaveSettings() {
    ostringstream out;
    out << "lang " << (_lang == LANG_EN ? 1 : 0) << "\n";
    out << "sound " << (_sound ? 1 : 0) << "\n";
    out << "block2 " << (_block2ends ? 1 : 0) << "\n";
    out << "fullscreen " << (_fullscreen ? 1 : 0) << "\n";
    out << "time " << _turnTimeLimit << "\n";
    out << "p1 " << _player1Char << "\n";
    out << "p2 " << _player2Char << "\n";
    out << "music " << gMusicVol << "\n";
    out << "sfx " << gSfxVol << "\n";
    out << "shake " << (gShakeOn ? 1 : 0) << "\n";
    out << "particles " << (gParticlesOn ? 1 : 0) << "\n";
    out << "fps " << (gShowFps ? 1 : 0) << "\n";
    SafeWriteText(SETTINGS_FILE, out.str().c_str());
}

void ResetStats() {
    memset(&gStats, 0, sizeof(gStats));
}

void LoadStats() {
    ResetStats();
    ifstream in(STATS_FILE);
    if (!in.is_open()) in.open(STATS_FILE ".bak");
    if (!in.is_open()) return;
    string key;
    while (in >> key) {
        if (key == "pvp") in >> gStats.pvp[0] >> gStats.pvp[1] >> gStats.pvp[2];
        else if (key == "pvb0") in >> gStats.pvb[0][0] >> gStats.pvb[0][1] >> gStats.pvb[0][2];
        else if (key == "pvb1") in >> gStats.pvb[1][0] >> gStats.pvb[1][1] >> gStats.pvb[1][2];
        else if (key == "pvb2") in >> gStats.pvb[2][0] >> gStats.pvb[2][1] >> gStats.pvb[2][2];
        else if (key == "chars") {
            for (int i = 0; i < TOTAL_CHARS; i++) in >> gStats.charWins[i];
        }
        if (!in) { ResetStats(); return; }
    }
}

void SaveStats() {
    ostringstream out;
    out << "pvp " << gStats.pvp[0] << " " << gStats.pvp[1] << " " << gStats.pvp[2] << "\n";
    for (int d = 0; d < 3; d++)
        out << "pvb" << d << " " << gStats.pvb[d][0] << " " << gStats.pvb[d][1] << " " << gStats.pvb[d][2] << "\n";
    out << "chars";
    for (int i = 0; i < TOTAL_CHARS; i++) out << " " << gStats.charWins[i];
    out << "\n";
    SafeWriteText(STATS_FILE, out.str().c_str());
}

void RecordMatchResult(int winner, int botDiff) {
    if (botDiff < 0) {
        if (winner == 1) gStats.pvp[0]++;
        else if (winner == -1) gStats.pvp[1]++;
        else gStats.pvp[2]++;
    }
    else if (botDiff <= 2) {
        if (winner == 1) gStats.pvb[botDiff][0]++;
        else if (winner == -1) gStats.pvb[botDiff][1]++;
        else gStats.pvb[botDiff][2]++;
    }
    if (winner == 1) gStats.charWins[_player1Char]++;
    else if (winner == -1) gStats.charWins[_player2Char]++;
    SaveStats();
}
