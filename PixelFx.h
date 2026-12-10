#pragma once
// =====================================================================
// PIXEL FX: các hệ thống dùng chung cho bản pixel
//  - Ghi log lỗi ra file, phát hiện lần chạy trước thoát bất thường
//  - Input gộp bàn phím + tay cầm (gamepad)
//  - Hạt hiệu ứng (object pool), chữ bay, rung màn hình, chuyển cảnh pixel
//  - Khung/nút pixel có trạng thái hover / nhấn / vô hiệu
//  - Thành tích (achievement) và cấp độ nhân vật (EXP)
// =====================================================================
#include "raylib.h"

// ---------- Cài đặt mở rộng (lưu trong settings.txt) ----------
extern int  gMusicVol;      // 0..100
extern int  gSfxVol;        // 0..100
extern bool gShakeOn;       // rung màn hình
extern bool gParticlesOn;   // hạt hiệu ứng
extern bool gShowFps;       // hiện FPS góc màn hình

// ---------- Log lỗi / khôi phục ----------
void LogInit();                 // mở logs/game.log, gắn vào TraceLog của raylib
void LogShutdown();             // đánh dấu thoát bình thường
bool LogPrevSessionCrashed();   // lần chạy trước không thoát đúng cách
void LogInfo(const char* fmt, ...);

// Ghi file an toàn: ghi ra file tạm rồi đổi tên, giữ bản .bak của lần trước
bool SafeWriteText(const char* path, const char* text, bool keepBackup = true);

// ---------- Input: bàn phím + tay cầm ----------
// Nhận mã phím bàn phím; tự ánh xạ thêm nút tay cầm tương ứng.
// Phím mũi tên / WASD có lặp khi giữ phím.
bool InputPressed(int key);

// ---------- Hạt hiệu ứng, chữ bay, rung ----------
void FxEmitBurst(Vector2 p, Color c, int count, float speed, float size = 3.0f);
void FxEmitConfetti(Rectangle area, int count);
void FxAmbientDust(float rate);              // bụi lơ lửng (menu)
void FxFloatText(Vector2 p, const char* text, Color c, int size = 14);
void FxShake(float amount);                  // 0..1
Vector2 FxShakeOffset();                     // độ lệch camera hiện tại
void FxFlashScreen(Color c, float seconds);  // chớp sáng toàn màn hình
void FxUpdateDraw();                         // gọi 1 lần mỗi khung hình (trong Mode2D)
void FxClear();
void DrawAchievementBanner();               // banner "Thành tích mới" (gọi mỗi khung hình)
void PixelFrameEnd();                       // cuối khung hình: reset trạng thái hover

// ---------- Chuyển cảnh pixel ----------
void FxStartTransition();
void FxDrawTransition();

// ---------- Khung / nút pixel ----------
// Hook thay cho DrawRectangleRounded / DrawRectangleRoundedLinesEx
void PixelHookRounded(Rectangle r, float roundness, int segments, Color c);
void PixelHookRoundedLines(Rectangle r, float roundness, int segments, float thick, Color c);
void PixelPanel(Rectangle r, Color fill, Color border, int step = 6);
// Nút pixel đầy đủ trạng thái. Trả về true khi được bấm (nhả chuột trên nút).
enum PixelBtnStyle { PB_NORMAL = 0, PB_PRIMARY, PB_DANGER, PB_GHOST };
bool PixelButton(Rectangle r, const char* label, int fontSize, PixelBtnStyle style = PB_NORMAL,
                 bool enabled = true, bool selected = false);
// Chỉ vẽ (không xử lý bấm) - dùng khi nơi khác đã tự xử lý click
void PixelButtonDraw(Rectangle r, const char* label, int fontSize, PixelBtnStyle style = PB_NORMAL,
                     bool enabled = true, bool selected = false);
// Thanh trượt 0..100, trả về giá trị mới
int PixelSlider(Rectangle r, int value, unsigned id);
// Công tắc bật/tắt pixel
bool PixelToggle(Rectangle r, bool on);
// Thanh tab; trả về tab đang chọn
int PixelTabs(Rectangle r, const char** labels, int count, int current);

// ---------- Thành tích ----------
enum AchId {
    ACH_FIRST_WIN = 0, ACH_BEAT_EASY, ACH_BEAT_MEDIUM, ACH_BEAT_HARD, ACH_FAST_WIN,
    ACH_STREAK3, ACH_NO_UNDO_HARD, ACH_GAMES10, ACH_GAMES50, ACH_ALL_CHARS,
    ACH_DRAW, ACH_LIGHTNING, ACH_COUNT
};
struct AchInfo { const char* nameVI; const char* nameEN; const char* descVI; const char* descEN; };
const AchInfo& AchGet(int id);
bool AchUnlocked(int id);
void AchUnlock(int id);           // hiện banner + âm thanh nếu mới mở khóa
int  AchCount();
void AchLoad();
void AchSave();
void AchReset();
// Ghi nhận kết thúc ván: winner 1/-1/0, botDiff -1 nếu PvP, số nước, có dùng đi lại không
void AchOnMatchEnd(int winner, int botDiff, int moves, bool usedUndo);
int  AchGamesPlayed();
int  AchBestStreak();

// ---------- Cấp độ nhân vật ----------
int  CharExp(int ch);
int  CharLevel(int ch);
float CharLevelProgress(int ch);  // 0..1 tới cấp tiếp theo
int  CharAddExp(int ch, int amount); // trả về số cấp tăng thêm
