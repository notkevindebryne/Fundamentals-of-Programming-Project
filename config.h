#pragma once
#define _CRT_SECURE_NO_WARNINGS

#include "raylib.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include "Language.h"

using namespace std;

// Bàn cờ cố định 12x12
#define boardsize 12
#define MAX_BOARD boardsize
#define CELL_SIZE 35
#define BOARD_PIX (boardsize * CELL_SIZE)
#define BOARD_OFFSET_X 270
#define BOARD_OFFSET_Y 60
#define SCREEN_WIDTH 960
#define SCREEN_HEIGHT 540

struct _point {
  int x; // Tọa độ X trên ma trận (0..boardsize-1)
  int y; // Tọa độ Y trên ma trận (0..boardsize-1)
  int c; // 0: Trống, 1: X, -1: O
};

struct CellPos {
  int r;
  int c;
};

extern bool _turn;  // true: X, false: O
extern int _winner; // 1: X thắng, -1: O thắng, 0: hòa, 2: tiếp tục
extern int _X, _Y;  // Tọa độ con trỏ hiện tại trên bàn cờ
extern _point _a[MAX_BOARD][MAX_BOARD];
extern vector<CellPos> winCells;

extern int _lastRow, _lastCol;
extern double _lastPlaceTime; // Thời điểm đặt quân gần nhất (cho hiệu ứng)
#define SAVE_DIR "saves"

// Cài đặt
extern bool _sound;
extern bool _block2ends;
extern int _botDiff; // -1: PvP, 0: Easy, 1: Medium, 2: Hard
extern bool
    _fullscreen; // true: Toàn màn hình ẩn thanh tiêu đề, false: Cửa sổ 960x540
extern int _turnTimeLimit; // Thời gian đếm ngược lượt (giây), 0: không giới hạn

// Nhân vật và Lịch sử nước đi
#define TOTAL_CHARS 6
extern int _player1Char;
extern int _player2Char;
extern vector<CellPos> _moveHistory;
extern vector<CellPos> _redoStack;
extern const char *CHAR_NAMES[TOTAL_CHARS];
extern const char *CHAR_TITLES[TOTAL_CHARS];
bool undoMove(bool isBotMode = false);
bool redoMove(bool isBotMode = false);

// Tài nguyên đồ họa
extern Texture2D texBackground;
extern Texture2D texX;
extern Texture2D texO;
extern Texture2D texMainBackground;
extern Texture2D texLogo;
extern Texture2D texBar;
extern Texture2D texBarHover;
extern Texture2D texChars[TOTAL_CHARS];
extern Texture2D texCharAvas[TOTAL_CHARS];
extern Font fontPixel;

// ---------------------------------------------------------------------------
// FONT TIẾNG VIỆT (VT323): chữ VT323 hẹp và thấp hơn PressStart2P cũ,
// nên mọi cỡ chữ trong code được nhân FONT_SCALE và dịch lên FONT_YOFF
// để chữ hoa có kích thước và vị trí gần như cũ, dấu tiếng Việt nằm phía trên.
// Chuỗi trong code là UTF-8 (dự án biên dịch với /utf-8).
// ---------------------------------------------------------------------------
#define FONT_SCALE 1.9f
#define FONT_YOFF 0.46f

inline void DrawTextFx(Font font, const char *text, Vector2 pos, float size,
                       float spacing, Color color) {
  DrawTextEx(font, text, {pos.x, pos.y - size * FONT_YOFF}, size * FONT_SCALE,
             spacing, color);
}
inline Vector2 MeasureTextFx(Font font, const char *text, float size,
                             float spacing) {
  Vector2 v = MeasureTextEx(font, text, size * FONT_SCALE, spacing);
  v.y = size; // chiều cao "logic" như font cũ để căn giữa không bị lệch
  return v;
}

#define DrawText(text, posX, posY, fontSize, ...)                               \
  DrawTextFx(fontPixel, text, {(float)(posX), (float)(posY)},                    \
             (float)(fontSize), 1.0f, __VA_ARGS__)
#define MeasureText(text, fontSize)                                              \
  ((int)MeasureTextFx(fontPixel, text, (float)(fontSize), 1.0f).x)

// ---------------------------------------------------------------------------
// KHUNG PIXEL: mọi khung bo tròn cũ được vẽ lại thành khối góc bậc thang
// (đúng chất pixel, nét sắc), kèm hover sáng / nhấn lõm cho các nút.
// PixelFx.cpp tự vẽ bằng hàm gốc nên định nghĩa PIXEL_NO_HOOKS.
// ---------------------------------------------------------------------------
#ifndef PIXEL_NO_HOOKS
void PixelHookRounded(Rectangle r, float roundness, int segments, Color c);
void PixelHookRoundedLines(Rectangle r, float roundness, int segments,
                           float thick, Color c);
#define DrawRectangleRounded PixelHookRounded
#define DrawRectangleRoundedLinesEx PixelHookRoundedLines
#endif
