#pragma once
#include "config.h"

#include "CharacterSelect.h"
#include "SaveGame.h"
#include "LoadGame.h"

void LoadGameAssets();
void UnloadGameAssets();
void DrawBackgroundCover(Texture2D tex);

void ToggleGameFullscreen();
Vector2 GetGameMousePosition();
void GameBeginScissor(int x, int y, int w, int h); // BeginScissorMode theo toạ độ ảo
void GameBeginDrawing();
void GameEndDrawing();

// Thông báo nhỏ hiện vài giây ở đầu màn hình
void ShowToast(const char* text);
// Hiệu ứng mờ dần khi chuyển sang màn hình mới
void StartScreenFade();

// Trạng thái hiển thị trong ván đấu
extern bool gBotThinking;      // Bot đang tính nước đi

// 3 nút dưới bàn cờ: 0 Đi lại, 1 Đi tới, 2 Đầu hàng
Rectangle GetGameButtonRect(int index);

void drawboard(int psize = boardsize);
void redrawchess();
void wineffect(int winner);
int finish(int winner);
int askcontinue();
bool confirmdialog(const char* vi, const char* en);

void drawmainscreen();
void mainscreen();
void newgamescreen();
void PvBscreen();
void loadgamescreen();
int pausescreen();
bool exitconfirmscreen();
void DrawVictoryLine(Vector2 start, Vector2 end);
void settingscreen();
void creditscreen();
void statsscreen();
