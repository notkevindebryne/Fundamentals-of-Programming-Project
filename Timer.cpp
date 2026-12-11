#include "Timer.h"
#include "SoundEffect.h"
#include <cmath>

float gTurnLeftSec = 15.0f;
bool gTurnOn = false;
bool gTurnPause = false;
float gElapsedSec = 0.0f;

static bool tickStartedThisTurn = false;

void ResetTurnTimer() {
    StopSfxTick();
    tickStartedThisTurn = false;
    if (_turnTimeLimit > 0) {
        gTurnLeftSec = (float)_turnTimeLimit;
        gTurnOn = true;
    } else {
        gTurnLeftSec = 0.0f;
        gTurnOn = false;
    }
}

void ResetGameClock() {
    gElapsedSec = 0.0f;
    gTurnPause = false;
    ResetTurnTimer();
}

void UpdateClock() {
    if (gTurnPause) {
        StopSfxTick();
        return;
    }
    float dt = GetFrameTime();
    gElapsedSec += dt;
    if (gTurnOn) {
        gTurnLeftSec -= dt;
        if (gTurnLeftSec < 0.0f) {
            gTurnLeftSec = 0.0f;
        }
        // Bắt đầu chuỗi âm thanh đếm ngược 5 giây đúng 1 lần duy nhất trong lượt
        if (gTurnLeftSec <= 5.0f && gTurnLeftSec > 0.0f && !tickStartedThisTurn) {
            tickStartedThisTurn = true;
            PlaySfxTick();
        }
        if (gTurnLeftSec <= 0.0f) {
            StopSfxTick();
        }
    }
}

void DrawTotalTimeUI(int posY) {
    int totalS = (int)gElapsedSec;
    int m = totalS / 60;
    int s = totalS % 60;
    const char* str = TextFormat("%s: %02d:%02d", Loc("Thời gian", "Match Time"), m, s);
    const int fontSize = 16;
    int tw = MeasureText(str, fontSize);
    int posX = (SCREEN_WIDTH - tw) / 2;

    // Nền nhẹ phía sau chữ để dễ nhìn
    Rectangle bg = { (float)posX - 14.0f, (float)posY - 9.0f, (float)tw + 28.0f, 30.0f };
    DrawRectangleRounded(bg, 0.3f, 4, Color{ 48, 30, 22, 220 });
    DrawRectangleRoundedLinesEx(bg, 0.3f, 4, 1.2f, Color{ 211, 176, 131, 200 });
    DrawText(str, posX, posY - 2, fontSize, GOLD);
}

void DrawTurnTimerBar(int posX, int posY, int width) {
    if (gTurnOn && _turnTimeLimit > 0) {
        int remainS = (int)ceil(gTurnLeftSec);
        Color barColor = (remainS <= 3) ? RED : ((remainS <= 5) ? ORANGE : GREEN);

        const char* secStr = TextFormat("%s: %2ds", Loc("Còn lại", "Left"), remainS);
        int tw = MeasureText(secStr, 13);
        DrawText(secStr, posX + (width - tw) / 2, posY, 13, barColor);

        // Thanh tiến trình
        float progress = gTurnLeftSec / (float)_turnTimeLimit;
        if (progress > 1.0f) progress = 1.0f;
        if (progress < 0.0f) progress = 0.0f;

        Rectangle track = { (float)posX, (float)posY + 18.0f, (float)width, 8.0f };
        Rectangle fill  = { (float)posX, (float)posY + 18.0f, (float)width * progress, 8.0f };
        DrawRectangleRounded(track, 0.4f, 4, Color{ 40, 30, 25, 200 });
        DrawRectangleRounded(fill, 0.4f, 4, barColor);
        DrawRectangleRoundedLinesEx(track, 0.4f, 4, 1.0f, Color{ 140, 110, 85, 200 });
    }
    else {
        const char* str = Loc("Lượt: Vô hạn", "Turn: Infinite");
        int tw = MeasureText(str, 13);
        DrawText(str, posX + (width - tw) / 2, posY + 8, 13, GREEN);
    }
}

void DrawTimerUI(int posX, int posY) {
    DrawTotalTimeUI(posY);
}

// Chỉ chạy đồng hồ tổng của ván (dùng khi Bot đang suy nghĩ: không trừ giờ lượt)
void UpdateMatchClockOnly() {
    StopSfxTick();
    if (gTurnPause) return;
    gElapsedSec += GetFrameTime();
}
