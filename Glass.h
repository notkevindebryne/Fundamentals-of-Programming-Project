#pragma once
// =====================================================================
// LIQUID GLASS - lớp vẽ giao diện kiểu kính lỏng (giống iOS)
//  - Cả khung hình được vẽ vào một RenderTexture theo độ phân giải thật
//    của cửa sổ, rồi mới đưa ra màn hình (nét ở mọi kích thước).
//  - Tấm kính lấy mẫu phần nền phía sau đã làm mờ, bẻ cong (khúc xạ) ở mép,
//    có viền sáng, tách màu nhẹ và bóng đổ mềm. Tất cả vẽ bằng 1 shader SDF.
//  - Các hàm vẽ khung bo góc cũ (DrawRectangleRounded...) được chuyển hướng
//    sang kính qua macro trong config.h, nên mọi màn hình đổi kiểu tự động.
// =====================================================================
#include "raylib.h"

enum GlassTone {
    GLASS_CLEAR = 0,   // Kính trong
    GLASS_LIGHT,       // Kính sáng hơn (nút đang chọn / hover)
    GLASS_DARK,        // Kính tối (khung chứa nội dung)
    GLASS_ACCENT,      // Xanh dương nhấn
    GLASS_DANGER,      // Đỏ
    GLASS_SUCCESS,     // Xanh lá
    GLASS_GOLD         // Vàng
};

// Màu nhấn theo phong cách iOS
#define UI_BLUE   Color{ 10, 132, 255, 255 }
#define UI_RED    Color{ 255, 69, 58, 255 }
#define UI_GREEN  Color{ 48, 209, 88, 255 }
#define UI_ORANGE Color{ 255, 159, 10, 255 }
#define UI_YELLOW Color{ 255, 214, 10, 255 }
#define UI_CYAN   Color{ 100, 210, 255, 255 }
#define UI_PINK   Color{ 255, 100, 130, 255 }
#define UI_TEXT   Color{ 255, 255, 255, 245 }
#define UI_TEXT2  Color{ 240, 240, 248, 205 }

void GlassInit();
void GlassShutdown();

// Khung hình: thay cho BeginDrawing/EndDrawing (gọi từ GameBeginDrawing/GameEndDrawing)
void GlassBeginFrame(float screenZoom);
void GlassEndFrame(Rectangle screenDest);
float GlassRenderScale();

// Nền gradient động (thay cho ảnh nền pixel)
void DrawWallpaper();

// Tấm kính bo góc. alpha: độ hiện (0..1) để làm hiệu ứng xuất hiện
void GlassPanel(Rectangle r, float radius, GlassTone tone = GLASS_CLEAR, float alpha = 1.0f);
void GlassPanelTint(Rectangle r, float radius, Color tint, float alpha = 1.0f);
void GlassShadow(Rectangle r, float radius, float blur = 16.0f, float alpha = 0.35f, float offsetY = 6.0f);
void GlassStroke(Rectangle r, float radius, float thick, Color c);
void GlassFill(Rectangle r, float radius, Color c);
void DrawImageRounded(Texture2D tex, Rectangle dst, float radius, Color tint = WHITE);

// Nút kính có hiệu ứng lò xo khi rê chuột / bấm
void GlassButton(Rectangle r, const char* label, int fontSize, bool hovered,
                 GlassTone tone = GLASS_CLEAR, Color textColor = UI_TEXT);

// Quân cờ vẽ bằng vector (không dùng ảnh pixel)
void DrawStone(Rectangle cell, int who, float alpha = 1.0f, float scale = 1.0f);

// Lò xo tắt dần: trả về giá trị đang tiến dần tới target
float GlassSpring(unsigned id, float target, float stiffness = 420.0f, float damping = 24.0f);
unsigned GlassRectId(Rectangle r, unsigned salt = 0);

// Màu chữ: tự đổi chữ tối (thiết kế cho nền gỗ sáng) sang trắng
Color GlassTextColor(Color c);

// Cắt vùng vẽ (tọa độ ảo 960x540, tự nhân theo độ phân giải thật)
void GlassBeginScissor(int x, int y, int w, int h);
void GlassEndScissor();

// Chuyển hướng các hàm vẽ khung cũ sang kính
void GlassHookRounded(Rectangle r, float roundness, int segments, Color c);
void GlassHookRoundedLines(Rectangle r, float roundness, int segments, float thick, Color c);

// Chụp ảnh khung hình để kiểm tra (chỉ dùng cho công cụ test)
extern const char* gGlassShotPath;
extern int gGlassShotFrames;
struct GlassShotDone {};

// ---- Tiện ích giao diện ----
// align: 0 trái, 1 giữa, 2 phải; maxW > 0 thì tự thu nhỏ chữ cho vừa
int UIFit(const char* text, int size, int minSize, float maxW);
void UIText(const char* text, float x, float y, int size, Color c, int align = 0, float maxW = 0.0f);
// Khung sáng trượt mượt (lò xo) tới mục đang chọn / đang rê chuột
void GlassSelection(unsigned group, Rectangle target, float radius, bool visible = true);
// Công tắc bật/tắt kiểu iOS
bool UISwitch(Rectangle r, bool on, unsigned id);
// Hiệu ứng hiện ra có nảy: trả về tỉ lệ 0.9 -> 1.0 tính từ thời điểm t0
float UIPopScale(double t0);
Rectangle UIScaleRect(Rectangle r, float s);
// Vùng cuộn: cuộn bằng con lăn hoặc kéo thanh cuộn. Trả về độ lệch (px) để trừ vào tọa độ y nội dung
float GlassScrollBegin(unsigned id, Rectangle view, float contentH);
void GlassScrollEnd(unsigned id, Rectangle view, float contentH);
bool GlassScrollDragging(unsigned id);
void GlassScrollTo(unsigned id, float off);
