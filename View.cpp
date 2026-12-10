#include "View.h"
#include "Model.h"
#include "Control.h"
#include "Timer.h"
#include "MusicPlayer.h"
#include "SoundEffect.h"
#include "Settings.h"
#include "PixelFx.h"
#include <cmath>

bool gBotThinking = false;
extern bool gUsedUndo; // Control.cpp: ván này có dùng Đi lại không (cho thành tích)

// Huy hiệu cấp độ + thanh EXP chia khối dưới tên nhân vật
static void DrawLevelBadge(int ch, int x, int y, int w, Color accent) {
    int lv = CharLevel(ch);
    const char* lvText = TextFormat(Loc("CẤP %d", "LV %d"), lv);
    int bw = MeasureText(lvText, 10) + 12;
    DrawRectangle(x, y, bw, 16, accent);
    DrawRectangle(x + 2, y + 2, bw - 4, 2, Fade(WHITE, 0.35f));
    DrawText(lvText, x + 6, y + 3, 10, Color{ 30, 18, 12, 255 });
    int barX = x + bw + 6, barW = w - bw - 6;
    DrawRectangle(barX, y + 3, barW, 10, Color{ 20, 12, 8, 255 });
    int seg = 10, filled = (int)(CharLevelProgress(ch) * seg);
    float sw = (float)(barW - 4) / seg;
    for (int i = 0; i < seg; i++)
        DrawRectangle(barX + 2 + (int)(i * sw), y + 5, (int)sw - 1, 6, i < filled ? Color{ 120, 210, 255, 255 } : Color{ 50, 40, 36, 255 });
}

static string gToastText;
static double gToastUntil = 0.0;
static double gFadeStart = -10.0;

void ShowToast(const char* text) {
    gToastText = text;
    gToastUntil = GetTime() + 2.2;
}

void StartScreenFade() {
    gFadeStart = GetTime();
    FxStartTransition();
}

static void DrawOverlays() {
    // Thông báo nhỏ (toast)
    double now = GetTime();
    if (now < gToastUntil && !gToastText.empty()) {
        float left = (float)(gToastUntil - now);
        float alpha = (left < 0.35f) ? left / 0.35f : 1.0f;
        int fs = 11;
        int tw = MeasureText(gToastText.c_str(), fs);
        Rectangle box = { (SCREEN_WIDTH - tw) / 2.0f - 14.0f, 44.0f, (float)tw + 28.0f, 26.0f };
        DrawRectangleRounded(box, 0.5f, 6, Fade(Color{ 25, 15, 10, 255 }, 0.92f * alpha));
        DrawRectangleRoundedLinesEx(box, 0.5f, 6, 1.5f, Fade(GOLD, alpha));
        DrawText(gToastText.c_str(), (int)box.x + 14, (int)box.y + 8, fs, Fade(RAYWHITE, alpha));
    }
    // Chuyển cảnh: các ô pixel tan dần khi vào màn hình mới
    (void)gFadeStart;
    FxDrawTransition();
    DrawAchievementBanner();
    if (gShowFps) {
        const char* f = TextFormat("FPS %d", GetFPS());
        DrawRectangle(6, SCREEN_HEIGHT - 22, MeasureText(f, 10) + 10, 18, Color{ 0, 0, 0, 160 });
        DrawText(f, 11, SCREEN_HEIGHT - 18, 10, Color{ 140, 255, 140, 255 });
    }
}

Rectangle GetGameButtonRect(int index) {
    const float w = 124.0f, gap = 12.0f;
    float startX = ((float)SCREEN_WIDTH - (3 * w + 2 * gap)) / 2.0f;
    float y = (float)BOARD_OFFSET_Y + BOARD_PIX + 12.0f;
    return { startX + index * (w + gap), y, w, 34.0f };
}

Texture2D texBackground;
Texture2D texX;
Texture2D texO;
Texture2D texMainBackground;
Texture2D texLogo;
Texture2D texBar;
Texture2D texBarHover;
Texture2D texChars[TOTAL_CHARS];
Texture2D texCharAvas[TOTAL_CHARS];
Font fontPixel;

bool _fullscreen = false;

static int FitTextFontSize(const char* text, int maxSize, int minSize, int maxWidth) {
    int fontSize = maxSize;
    while (fontSize > minSize && MeasureText(text, fontSize) > maxWidth) {
        --fontSize;
    }
    return fontSize;
}

void ToggleGameFullscreen() {
    ToggleBorderlessWindowed();
    _fullscreen = IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
}

static Camera2D gameCam = { 0 };

static void UpdateGameCamera() {
    float sw = (float)GetScreenWidth();
    float sh = (float)GetScreenHeight();
    float scale = (sw / (float)SCREEN_WIDTH < sh / (float)SCREEN_HEIGHT) ? (sw / (float)SCREEN_WIDTH) : (sh / (float)SCREEN_HEIGHT);
    float offX = (sw - (float)SCREEN_WIDTH * scale) * 0.5f;
    float offY = (sh - (float)SCREEN_HEIGHT * scale) * 0.5f;

    Vector2 sh2 = FxShakeOffset(); // rung màn hình (đã làm tròn theo pixel)
    gameCam.offset = { roundf(offX + sh2.x * scale), roundf(offY + sh2.y * scale) };
    gameCam.target = { 0.0f, 0.0f };
    gameCam.rotation = 0.0f;
    gameCam.zoom = scale;
}

Vector2 GetGameMousePosition() {
    UpdateGameCamera();
    Vector2 m = GetScreenToWorld2D(GetMousePosition(), gameCam);
    Vector2 s = FxShakeOffset(); // vị trí chuột không bị lệch theo rung màn hình
    return { m.x + s.x, m.y + s.y };
}

void GameBeginDrawing() {
    UpdateMusicPlayer();
    UpdateGameCamera();
    BeginDrawing();
    ClearBackground(BLACK);
    BeginMode2D(gameCam);
}

#ifdef CARO_SHOTS
// Chỉ dùng cho công cụ chụp ảnh kiểm thử (không có trong bản build game)
const char* gShotPath = nullptr;
int gShotFrames = 0;
struct ShotDone {};
#endif

void GameEndDrawing() {
    FxUpdateDraw();
    DrawOverlays();
    EndMode2D();
#ifdef CARO_SHOTS
    if (gShotPath && --gShotFrames <= 0) {
        Image im = LoadImageFromScreen();
        ExportImage(im, gShotPath);
        UnloadImage(im);
        EndDrawing();
        throw ShotDone{};
    }
#endif
    EndDrawing();
    PixelFrameEnd();
}

// ---------------------------------------------------------------------------
// MÀN HÌNH TẢI: logo chữ pixel + thanh tiến trình chia khối
// ---------------------------------------------------------------------------
static void DrawLoadingFrame(float progress, const char* what) {
    if (WindowShouldClose()) return;
    GameBeginDrawing();
    ClearBackground(Color{ 28, 17, 12, 255 });
    // nền ô gạch mờ kiểu pixel
    for (int y = 0; y < SCREEN_HEIGHT; y += 40)
        for (int x = ((y / 40) % 2) * 40; x < SCREEN_WIDTH; x += 80)
            DrawRectangle(x, y, 40, 40, Color{ 36, 22, 16, 255 });
    const char* title = "CARO";
    int ts = 48;
    int tw = MeasureText(title, ts);
    DrawText(title, (SCREEN_WIDTH - tw) / 2 + 4, 170 + 4, ts, Color{ 0, 0, 0, 160 });
    DrawText(title, (SCREEN_WIDTH - tw) / 2, 170, ts, GOLD);
    Rectangle bar = { 280, 300, 400, 26 };
    PixelPanel(bar, Color{ 20, 12, 8, 255 }, Color{ 211, 176, 131, 255 }, 4);
    int blocks = 24;
    int filled = (int)(progress * blocks + 0.5f);
    float bw = (bar.width - 12) / blocks;
    for (int i = 0; i < filled; i++)
        DrawRectangle((int)(bar.x + 6 + i * bw), (int)bar.y + 6, (int)bw - 3, (int)bar.height - 12,
                      i % 2 ? Color{ 230, 140, 60, 255 } : Color{ 245, 165, 80, 255 });
    const char* pct = TextFormat("%d%%", (int)(progress * 100));
    DrawText(pct, (SCREEN_WIDTH - MeasureText(pct, 14)) / 2, 340, 14, RAYWHITE);
    DrawText(what, (SCREEN_WIDTH - MeasureText(what, 11)) / 2, 366, 11, Color{ 200, 170, 140, 255 });
    GameEndDrawing();
}

// Ảnh nền gốc rất lớn (2880x5120): thu nhỏ khi nạp để tiết kiệm bộ nhớ GPU,
// vẫn đủ nét vì chỉ hiển thị phần cắt 960x540.
static Texture2D LoadTextureSmart(const char* path, int maxW) {
    Image img = LoadImage(path);
    if (img.data == nullptr) {
        TraceLog(LOG_ERROR, "Thieu file anh: %s", path);
        return Texture2D{ 0 };
    }
    while (img.width > maxW) ImageResize(&img, img.width / 2, img.height / 2);
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    return tex;
}

void LoadGameAssets() {
    // Nạp font VT323 kèm đầy đủ chữ cái tiếng Việt có dấu (nạp đầu tiên để màn hình tải có chữ)
    {
        string chars;
        for (int c = 32; c < 127; c++) chars += (char)c;
        chars += "àáảãạăằắẳẵặâầấẩẫậèéẻẽẹêềếểễệìíỉĩịòóỏõọôồốổỗộơờớởỡợùúủũụưừứửữựỳýỷỹỵđ"
                 "ÀÁẢÃẠĂẰẮẲẴẶÂẦẤẨẪẬÈÉẺẼẸÊỀẾỂỄỆÌÍỈĨỊÒÓỎÕỌÔỒỐỔỖỘƠỜỚỞỠỢÙÚỦŨỤƯỪỨỬỮỰỲÝỶỸỴĐ–—…•";
        int count = 0;
        int* cps = LoadCodepoints(chars.c_str(), &count);
        fontPixel = LoadFontEx("assets/VT323-Regular.ttf", 64, cps, count);
        UnloadCodepoints(cps);
        if (fontPixel.texture.id == 0 || fontPixel.glyphCount <= 1) {
            TraceLog(LOG_WARNING, "Khong nap duoc VT323, dung PressStart2P");
            fontPixel = LoadFontEx("assets/PressStart2P-Regular.ttf", 16, 0, 0);
        }
        GenTextureMipmaps(&fontPixel.texture);
        SetTextureFilter(fontPixel.texture, TEXTURE_FILTER_TRILINEAR);
    }
    DrawLoadingFrame(0.05f, Loc("Đang nạp phông chữ...", "Loading fonts..."));

    DrawLoadingFrame(0.12f, Loc("Đang nạp ảnh nền...", "Loading backgrounds..."));
    texBackground = LoadTextureSmart("assets/background.png", 1600);
    if (texBackground.id > 0) {
        GenTextureMipmaps(&texBackground);
        SetTextureFilter(texBackground, TEXTURE_FILTER_TRILINEAR);
    }

    texX = LoadTexture("assets/X.png");
    if (texX.id > 0) {
        GenTextureMipmaps(&texX);
        SetTextureFilter(texX, TEXTURE_FILTER_TRILINEAR);
    }

    DrawLoadingFrame(0.45f, Loc("Đang nạp quân cờ...", "Loading stones..."));
    texO = LoadTexture("assets/O.png");
    if (texO.id > 0) {
        GenTextureMipmaps(&texO);
        SetTextureFilter(texO, TEXTURE_FILTER_TRILINEAR);
    }

    texMainBackground = LoadTexture("assets/menu_background.png");
    if (texMainBackground.id > 0) {
        GenTextureMipmaps(&texMainBackground);
        SetTextureFilter(texMainBackground, TEXTURE_FILTER_TRILINEAR);
    }

    texLogo = LoadTexture("assets/menu_logo.png");
    texBar = LoadTexture("assets/menu_bar.png");
    texBarHover = LoadTexture("assets/menu_bar_hover.png");

    for (int i = 0; i < TOTAL_CHARS; i++) {
        DrawLoadingFrame(0.55f + 0.06f * i, Loc("Đang nạp nhân vật...", "Loading characters..."));
        string pChar = TextFormat("assets/char%d.png", i + 1);
        texChars[i] = LoadTexture(pChar.c_str());
        if (texChars[i].id > 0) {
            GenTextureMipmaps(&texChars[i]);
            SetTextureFilter(texChars[i], TEXTURE_FILTER_TRILINEAR);
        }

        string pAva = TextFormat("assets/char%dava.png", i + 1);
        if (FileExists(pAva.c_str())) {
            texCharAvas[i] = LoadTexture(pAva.c_str());
            if (texCharAvas[i].id > 0) {
                GenTextureMipmaps(&texCharAvas[i]);
                SetTextureFilter(texCharAvas[i], TEXTURE_FILTER_TRILINEAR);
            }
            else {
                texCharAvas[i] = texChars[i];
            }
        }
        else {
            texCharAvas[i] = texChars[i];
        }
    }

    SetTextureFilter(texLogo, TEXTURE_FILTER_POINT);
    SetTextureFilter(texBar, TEXTURE_FILTER_POINT);
    SetTextureFilter(texBarHover, TEXTURE_FILTER_POINT);

    DrawLoadingFrame(0.92f, Loc("Đang nạp âm nhạc...", "Loading music..."));
    LoadMusicPlayer();
    DrawLoadingFrame(1.0f, Loc("Sẵn sàng!", "Ready!"));
    StartScreenFade();
}

void UnloadGameAssets() {
    UnloadTexture(texBackground);
    UnloadTexture(texX);
    UnloadTexture(texO);
    UnloadTexture(texMainBackground);
    UnloadTexture(texLogo);
    UnloadTexture(texBar);
    UnloadTexture(texBarHover);
    for (int i = 0; i < TOTAL_CHARS; i++) {
        if (texCharAvas[i].id > 0 && texCharAvas[i].id != texChars[i].id) {
            UnloadTexture(texCharAvas[i]);
        }
        UnloadTexture(texChars[i]);
    }
    UnloadFont(fontPixel);
    UnloadMusicPlayer();
}

void redrawchess() {
    for (int i = 0; i < boardsize; i++) {
        for (int j = 0; j < boardsize; j++) {
            int posX = BOARD_OFFSET_X + j * CELL_SIZE;
            int posY = BOARD_OFFSET_Y + i * CELL_SIZE;
            Rectangle destRect = { (float)posX + 2.0f, (float)posY + 2.0f, (float)CELL_SIZE - 4.0f, (float)CELL_SIZE - 4.0f };

            // Làm nổi bật nước đi vừa đánh của mỗi lượt
            if (i == _lastRow && j == _lastCol) {
                DrawRectangleRec(destRect, Fade(GOLD, 0.42f));
                DrawRectangleLinesEx({ (float)posX + 1.0f, (float)posY + 1.0f, (float)CELL_SIZE - 2.0f, (float)CELL_SIZE - 2.0f }, 2.5f, Color{ 255, 125, 20, 255 });
            }

            // Hiệu ứng "bật" khi vừa đặt quân: phóng từ 0 lên hơi quá cỡ rồi về 1
            Rectangle stoneRect = destRect;
            if (i == _lastRow && j == _lastCol) {
                float t = (float)((GetTime() - _lastPlaceTime) / 0.18);
                if (t >= 0.0f && t < 1.0f) {
                    const float c1 = 1.70158f, c3 = c1 + 1.0f;
                    float s = 1.0f + c3 * powf(t - 1.0f, 3.0f) + c1 * powf(t - 1.0f, 2.0f);
                    float cx = destRect.x + destRect.width * 0.5f;
                    float cy = destRect.y + destRect.height * 0.5f;
                    stoneRect = { cx - destRect.width * 0.5f * s, cy - destRect.height * 0.5f * s, destRect.width * s, destRect.height * s };
                }
            }

            if (_a[i][j].c == 1) {
                Rectangle sourceX = { 0.0f, 0.0f, (float)texX.width, (float)texX.height };
                DrawTexturePro(texX, sourceX, stoneRect, { 0.0f, 0.0f }, 0.0f, WHITE);
            }
            else if (_a[i][j].c == -1) {
                Rectangle sourceO = { 0.0f, 0.0f, (float)texO.width, (float)texO.height };
                DrawTexturePro(texO, sourceO, stoneRect, { 0.0f, 0.0f }, 0.0f, WHITE);
            }
        }
    }
}

void DrawBackgroundCover(Texture2D tex) {
    if (tex.id <= 0 || tex.width <= 0 || tex.height <= 0) {
        ClearBackground(Color{ 245, 238, 220, 255 });
        return;
    }
    // Giữ nguyên đúng tỉ lệ gốc (aspect ratio), căn giữa (center crop) không bị bẹp méo
    float scale = (float)SCREEN_WIDTH / (float)tex.width;
    if ((float)SCREEN_HEIGHT / (float)tex.height > scale) {
        scale = (float)SCREEN_HEIGHT / (float)tex.height;
    }
    float srcW = (float)SCREEN_WIDTH / scale;
    float srcH = (float)SCREEN_HEIGHT / scale;
    float srcX = ((float)tex.width - srcW) / 2.0f;
    float srcY = ((float)tex.height - srcH) / 2.0f;
    Rectangle sourceBg = { srcX, srcY, srcW, srcH };
    Rectangle destBg = { 0.0f, 0.0f, (float)SCREEN_WIDTH, (float)SCREEN_HEIGHT };
    DrawTexturePro(tex, sourceBg, destBg, { 0.0f, 0.0f }, 0.0f, WHITE);
}

void drawboard(int psize) {
    DrawBackgroundCover(texBackground);

    // Thời gian tổng ở chính giữa màn hình
    DrawTotalTimeUI(18);

    // Bảng hồ sơ Player 1 (bên trái)
    Rectangle p1Card = { 25, 50, 215, 340 };
    bool isP1Turn = (_turn && _winner == 2);
    DrawRectangleRounded({ p1Card.x + 3, p1Card.y + 3, p1Card.width, p1Card.height }, 0.08f, 6, Fade(BLACK, 0.45f));
    DrawRectangleRounded(p1Card, 0.08f, 6, isP1Turn ? Color{ 58, 30, 22, 255 } : Color{ 40, 28, 22, 230 });
    DrawRectangleRoundedLinesEx(p1Card, 0.08f, 6, isP1Turn ? 2.5f : 1.5f, isP1Turn ? GOLD : Color{ 140, 100, 75, 255 });

    const char* p1Label = Loc("NGƯỜI CHƠI 1 [X]", "PLAYER 1 [X]");
    int p1LabelSize = FitTextFontSize(p1Label, 10, 8, (int)p1Card.width - 16);
    DrawText(p1Label, (int)p1Card.x + ((int)p1Card.width - MeasureText(p1Label, p1LabelSize)) / 2, 62 + (10 - p1LabelSize) / 2, p1LabelSize, isP1Turn ? GOLD : RAYWHITE);
    Rectangle p1Art = { p1Card.x + 20, 85, 175, 175 };
    DrawTexturePro(texChars[_player1Char], { 0.0f, 0.0f, (float)texChars[_player1Char].width, (float)texChars[_player1Char].height }, p1Art, { 0.0f, 0.0f }, 0.0f, WHITE);
    DrawRectangleLinesEx(p1Art, 2.0f, isP1Turn ? GOLD : Color{ 120, 90, 70, 255 });

    const char* p1Name = GetCharName(_player1Char);
    int p1NameSize = FitTextFontSize(p1Name, 16, 9, (int)p1Card.width - 20);
    DrawText(p1Name, (int)p1Card.x + ((int)p1Card.width - MeasureText(p1Name, p1NameSize)) / 2, 268 + (16 - p1NameSize) / 2, p1NameSize, isP1Turn ? Color{ 255, 180, 50, 255 } : WHITE);

    const char* p1Title = GetCharTitle(_player1Char);
    int p1TitleSize = FitTextFontSize(p1Title, 13, 8, (int)p1Card.width - 20);
    DrawText(p1Title, (int)p1Card.x + ((int)p1Card.width - MeasureText(p1Title, p1TitleSize)) / 2, 290 + (13 - p1TitleSize) / 2, p1TitleSize, LIGHTGRAY);
    DrawLevelBadge(_player1Char, (int)p1Art.x, 313, 175, isP1Turn ? GOLD : Color{ 200, 170, 130, 255 });

    // Thanh đếm giờ hiện ở dưới ảnh người chơi của lượt hiện tại
    if (isP1Turn) {
        DrawTurnTimerBar((int)p1Art.x, (int)p1Card.y + (int)p1Card.height - 35, 175);
    }

    // Bảng hồ sơ Player 2 / Bot (bên phải)
    Rectangle p2Card = { 720, 50, 215, 340 };
    bool isP2Turn = (!_turn && _winner == 2);
    DrawRectangleRounded({ p2Card.x + 3, p2Card.y + 3, p2Card.width, p2Card.height }, 0.08f, 6, Fade(BLACK, 0.45f));
    DrawRectangleRounded(p2Card, 0.08f, 6, isP2Turn ? Color{ 30, 40, 55, 255 } : Color{ 32, 28, 30, 230 });
    DrawRectangleRoundedLinesEx(p2Card, 0.08f, 6, isP2Turn ? 2.5f : 1.5f, isP2Turn ? SKYBLUE : Color{ 140, 100, 75, 255 });

    const char* p2Label = (_botDiff >= 0) ? Loc("MÁY (BOT) [O]", "BOT (CPU) [O]") : Loc("NGƯỜI CHƠI 2 [O]", "PLAYER 2 [O]");
    int p2LabelSize = FitTextFontSize(p2Label, 10, 8, (int)p2Card.width - 16);
    DrawText(p2Label, (int)p2Card.x + ((int)p2Card.width - MeasureText(p2Label, p2LabelSize)) / 2, 62 + (10 - p2LabelSize) / 2, p2LabelSize, isP2Turn ? SKYBLUE : RAYWHITE);
    Rectangle p2Art = { p2Card.x + 20, 85, 175, 175 };
    DrawTexturePro(texChars[_player2Char], { 0.0f, 0.0f, (float)texChars[_player2Char].width, (float)texChars[_player2Char].height }, p2Art, { 0.0f, 0.0f }, 0.0f, WHITE);
    DrawRectangleLinesEx(p2Art, 2.0f, isP2Turn ? SKYBLUE : Color{ 120, 90, 70, 255 });

    const char* p2Name = GetCharName(_player2Char);
    int p2NameSize = FitTextFontSize(p2Name, 16, 9, (int)p2Card.width - 20);
    DrawText(p2Name, (int)p2Card.x + ((int)p2Card.width - MeasureText(p2Name, p2NameSize)) / 2, 268 + (16 - p2NameSize) / 2, p2NameSize, isP2Turn ? SKYBLUE : WHITE);

    const char* p2Title = GetCharTitle(_player2Char);
    int p2TitleSize = FitTextFontSize(p2Title, 13, 8, (int)p2Card.width - 20);
    DrawText(p2Title, (int)p2Card.x + ((int)p2Card.width - MeasureText(p2Title, p2TitleSize)) / 2, 290 + (13 - p2TitleSize) / 2, p2TitleSize, LIGHTGRAY);
    if (_botDiff >= 0) {
        // Bot không lên cấp: hiện độ khó dạng 3 ngôi sao pixel
        const char* dl = Loc("ĐỘ KHÓ", "LEVEL");
        DrawText(dl, (int)p2Art.x, 315, 10, Color{ 200, 170, 130, 255 });
        for (int s = 0; s < 3; s++) {
            int sx = (int)p2Art.x + MeasureText(dl, 10) + 10 + s * 18, sy = 314;
            Color sc = (s <= _botDiff) ? Color{ 255, 205, 60, 255 } : Color{ 70, 60, 55, 255 };
            DrawRectangle(sx + 4, sy, 4, 12, sc);
            DrawRectangle(sx, sy + 4, 12, 4, sc);
            DrawRectangle(sx + 2, sy + 2, 8, 8, sc);
        }
    }
    else {
        DrawLevelBadge(_player2Char, (int)p2Art.x, 313, 175, isP2Turn ? SKYBLUE : Color{ 200, 170, 130, 255 });
    }

    // Thanh đếm giờ / trạng thái Bot đang suy nghĩ
    if (isP2Turn) {
        if (_botDiff >= 0) {
            int dots = (int)(GetTime() * 3.0) % 4;
            string thinking = string(Loc("Đang suy nghĩ", "Thinking")) + string(dots, '.');
            int tx = (int)p2Art.x + (175 - MeasureText(Loc("Đang suy nghĩ...", "Thinking..."), 12)) / 2;
            DrawText(thinking.c_str(), tx, (int)p2Card.y + (int)p2Card.height - 30, 12, SKYBLUE);
        }
        else {
            DrawTurnTimerBar((int)p2Art.x, (int)p2Card.y + (int)p2Card.height - 35, 175);
        }
    }

    {
        const char* mv = TextFormat(Loc("NƯỚC #%d", "MOVE #%d"), (int)_moveHistory.size());
        Rectangle pill = { 25, 12, (float)MeasureText(mv, 12) + 20, 26 };
        PixelPanel(pill, Color{ 40, 26, 20, 235 }, Color{ 140, 100, 75, 255 }, 4);
        DrawText(mv, (int)pill.x + 10, (int)pill.y + 7, 12, RAYWHITE);
        if (_botDiff >= 0 && AchBestStreak() > 0) {
            const char* st = TextFormat(Loc("KỶ LỤC CHUỖI THẮNG: %d", "BEST STREAK: %d"), AchBestStreak());
            Rectangle sp = { SCREEN_WIDTH - 25 - (float)MeasureText(st, 11) - 20, 12, (float)MeasureText(st, 11) + 20, 26 };
            PixelPanel(sp, Color{ 40, 26, 20, 235 }, Color{ 140, 100, 75, 255 }, 4);
            DrawText(st, (int)sp.x + 10, (int)sp.y + 7, 11, GOLD);
        }
    }

    const int offX = BOARD_OFFSET_X;
    const int offY = BOARD_OFFSET_Y;
    const int cell = CELL_SIZE;

    // Tấm gỗ nền bàn cờ (lề trái/trên rộng hơn để ghi tọa độ)
    Rectangle boardPlate = {
        (float)offX - 26.0f,
        (float)offY - 18.0f,
        (float)(psize * cell) + 36.0f,
        (float)(psize * cell) + 28.0f
    };
    DrawRectangleRec(boardPlate, Color{ 250, 243, 227, 240 });
    DrawRectangleLinesEx(boardPlate, 3.0f, Color{ 92, 45, 38, 255 });

    // Tọa độ: chữ cái theo cột, số theo hàng
    const Color coordCol = Color{ 120, 80, 60, 255 };
    for (int j = 0; j < psize; j++) {
        char letter[2] = { (char)('A' + j), 0 };
        int w = MeasureText(letter, 8);
        DrawText(letter, offX + j * cell + (cell - w) / 2, offY - 13, 8, coordCol);
    }
    for (int i = 0; i < psize; i++) {
        const char* num = TextFormat("%d", i + 1);
        int w = MeasureText(num, 8);
        DrawText(num, offX - 4 - w, offY + i * cell + (cell - 8) / 2, 8, coordCol);
    }

    // Vẽ các đường lưới bàn cờ
    for (int i = 0; i <= psize; i++) {
        DrawLine(offX, offY + i * cell, offX + psize * cell, offY + i * cell, Color{ 70, 50, 40, 255 });
        DrawLine(offX + i * cell, offY, offX + i * cell, offY + psize * cell, Color{ 70, 50, 40, 255 });
    }

    // Con trỏ bàn cờ (_X, _Y) + quân cờ mờ xem trước ở ô đang trỏ
    bool humanTurn = (_winner == 2) && !(_botDiff >= 0 && !_turn);
    if (_X >= 0 && _X < boardsize && _Y >= 0 && _Y < boardsize) {
        Rectangle cur = { (float)offX + _X * cell, (float)offY + _Y * cell, (float)cell, (float)cell };
        if (humanTurn && _a[_Y][_X].c == 0) {
            Texture2D ghost = _turn ? texX : texO;
            Rectangle dst = { cur.x + 2.0f, cur.y + 2.0f, cur.width - 4.0f, cur.height - 4.0f };
            DrawTexturePro(ghost, { 0.0f, 0.0f, (float)ghost.width, (float)ghost.height }, dst, { 0.0f, 0.0f }, 0.0f, Fade(WHITE, 0.35f));
        }
        float pulse = 0.65f + 0.3f * sinf((float)GetTime() * 6.0f);
        DrawRectangleLinesEx(cur, 2.0f, Fade(_turn ? Color{ 200, 60, 40, 255 } : Color{ 40, 110, 190, 255 }, pulse));
        // 4 góc pixel đậm cho con trỏ dễ thấy
        Color cc = _turn ? Color{ 200, 60, 40, 255 } : Color{ 40, 110, 190, 255 };
        int cx0 = (int)cur.x - 2, cy0 = (int)cur.y - 2, cs = (int)cur.width + 4;
        DrawRectangle(cx0, cy0, 7, 3, cc); DrawRectangle(cx0, cy0, 3, 7, cc);
        DrawRectangle(cx0 + cs - 7, cy0, 7, 3, cc); DrawRectangle(cx0 + cs - 3, cy0, 3, 7, cc);
        DrawRectangle(cx0, cy0 + cs - 3, 7, 3, cc); DrawRectangle(cx0, cy0 + cs - 7, 3, 7, cc);
        DrawRectangle(cx0 + cs - 7, cy0 + cs - 3, 7, 3, cc); DrawRectangle(cx0 + cs - 3, cy0 + cs - 7, 3, 7, cc);
    }

    redrawchess();

    // 3 nút dưới bàn cờ: Đi lại, Đi tới, Đầu hàng
    Vector2 mouse = GetGameMousePosition();
    const char* labels[3] = {
        Loc("ĐI LẠI", "UNDO"), Loc("ĐI TỚI", "REDO"), Loc("ĐẦU HÀNG", "RESIGN")
    };
    for (int b = 0; b < 3; b++) {
        Rectangle r = GetGameButtonRect(b);
        bool enabled = (_winner == 2) && !(b == 0 && _moveHistory.empty()) && !(b == 1 && _redoStack.empty());
        (void)mouse;
        // Chỉ vẽ; bấm được xử lý trong Control.cpp (PixelButton cũng trả về click nhưng bỏ qua ở đây)
        PixelButtonDraw(r, labels[b], 12, b == 2 ? PB_DANGER : PB_NORMAL, enabled);
    }
}

void wineffect(int winner) {
    if (winCells.empty()) return;

    // Lấy tọa độ tâm 5 ô cờ chiến thắng
    CellPos firstCell = winCells.front();
    CellPos lastCell  = winCells.back();
    Vector2 pStart = { (float)BOARD_OFFSET_X + firstCell.c * CELL_SIZE + CELL_SIZE * 0.5f, (float)BOARD_OFFSET_Y + firstCell.r * CELL_SIZE + CELL_SIZE * 0.5f };
    Vector2 pEnd   = { (float)BOARD_OFFSET_X + lastCell.c * CELL_SIZE + CELL_SIZE * 0.5f,   (float)BOARD_OFFSET_Y + lastCell.r * CELL_SIZE + CELL_SIZE * 0.5f };

    int winCharIdx = (winner == 1) ? _player1Char : _player2Char;
    const char* winName = GetCharName(winCharIdx);

    // Chạy tổng cộng 270 frame (~4.5 giây ở 60 FPS từ SetTargetFPS): 3 giây đầu (180 frame) chỉ tỏa sáng hào quang, sau đó mới hiện bảng chiến thắng
    for (int frame = 0; frame < 270; frame++) {
        if (WindowShouldClose()) break;

        // Bấm chuột / phím bất kỳ để bỏ qua: lần 1 hiện ngay bảng chiến thắng, lần 2 thoát
        if (frame > 8 && (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || GetKeyPressed() != 0)) {
            if (frame < 200) frame = 200;
            else break;
        }

        if (frame == 0) {
            FxShake(0.55f);
            FxFlashScreen(Color{ 255, 240, 200, 120 }, 0.3f);
            for (auto cell : winCells) {
                Vector2 c = { (float)BOARD_OFFSET_X + cell.c * CELL_SIZE + CELL_SIZE * 0.5f, (float)BOARD_OFFSET_Y + cell.r * CELL_SIZE + CELL_SIZE * 0.5f };
                FxEmitBurst(c, Color{ 255, 205, 60, 255 }, 14, 170.0f, 4.0f);
            }
        }
        if (frame == 180) FxEmitConfetti({ 250, 120, 452, 20 }, 110);

        GameBeginDrawing();
        drawboard(boardsize);

        // 1. Vẽ hào quang phát sáng xung quanh 5 ô chiến thắng
        float pulse = (float)sin(frame * 0.15f) * 4.0f + 6.0f;
        for (auto cell : winCells) {
            float cx = (float)BOARD_OFFSET_X + cell.c * CELL_SIZE + CELL_SIZE * 0.5f;
            float cy = (float)BOARD_OFFSET_Y + cell.r * CELL_SIZE + CELL_SIZE * 0.5f;
            DrawCircleGradient(Vector2{ cx, cy }, (float)CELL_SIZE * 0.7f + pulse, Fade(GOLD, 0.45f), Fade(YELLOW, 0.0f));
            DrawRectangleLinesEx({ (float)BOARD_OFFSET_X + cell.c * CELL_SIZE + 2, (float)BOARD_OFFSET_Y + cell.r * CELL_SIZE + 2, (float)CELL_SIZE - 4, (float)CELL_SIZE - 4 }, 2.5f, GOLD);
        }

        // 2. Tia nối 5 quân cờ chiến thắng (Victory Strike Line)
        DrawLineEx(pStart, pEnd, 8.0f, Fade(GOLD, 0.85f));
        DrawLineEx(pStart, pEnd, 4.0f, RAYWHITE);

        // 3. Victory Banner: Sau đúng 3 giây (180 frame) mới bắt đầu xuất hiện
        if (frame >= 180) {
            float bannerAlpha = (frame < 200) ? ((float)(frame - 180) / 20.0f) : 1.0f;
            Rectangle shadow = { 254, 144, 452, 252 };
            Rectangle panel  = { 250, 140, 452, 252 };
            DrawRectangleRounded(shadow, 0.08f, 6, Fade(BLACK, 0.5f * bannerAlpha));
            DrawRectangleRounded(panel, 0.08f, 6, Fade(Color{ 45, 25, 18, 255 }, bannerAlpha));
            DrawRectangleRoundedLinesEx(panel, 0.08f, 6, 2.5f, Fade(GOLD, bannerAlpha));

            const char* victoryTitle = Loc("VICTORY - CHIẾN THẮNG!", "VICTORY - MATCH WON!");
            int victoryTitleSize = FitTextFontSize(victoryTitle, 22, 10, (int)panel.width - 32);
            DrawText(victoryTitle, (int)panel.x + ((int)panel.width - MeasureText(victoryTitle, victoryTitleSize)) / 2, 160, victoryTitleSize, Fade(GOLD, bannerAlpha));

            // Ảnh nhân vật chiến thắng
            Rectangle artBox = { 275, 205, 140, 140 };
            DrawTexturePro(texChars[winCharIdx], { 0.0f, 0.0f, (float)texChars[winCharIdx].width, (float)texChars[winCharIdx].height }, artBox, { 0.0f, 0.0f }, 0.0f, Fade(WHITE, bannerAlpha));
            DrawRectangleLinesEx(artBox, 2.0f, Fade(GOLD, bannerAlpha));

            // Tên vinh danh
            const int detailsX = 435;
            const int detailsWidth = 245;
            int nameSize = FitTextFontSize(winName, 20, 9, detailsWidth);
            const char* charTitle = GetCharTitle(winCharIdx);
            int charTitleSize = FitTextFontSize(charTitle, 14, 9, detailsWidth);
            const char* stoneLabel = (winner == 1 ? Loc("Quân cờ: X", "Stone: X") : Loc("Quân cờ: O", "Stone: O"));
            int stoneSize = FitTextFontSize(stoneLabel, 15, 9, detailsWidth);
            const char* victoryLabel = Loc("XUẤT SẮC THẮNG VÁN!", "SPLENDID VICTORY!");
            int victoryLabelSize = FitTextFontSize(victoryLabel, 15, 9, detailsWidth);
            DrawText(winName, detailsX, 225, nameSize, Fade(Color{ 255, 180, 50, 255 }, bannerAlpha));
            DrawText(charTitle, detailsX, 255, charTitleSize, Fade(LIGHTGRAY, bannerAlpha));
            DrawText(stoneLabel, detailsX, 280, stoneSize, Fade(RAYWHITE, bannerAlpha));
            DrawText(victoryLabel, detailsX, 310, victoryLabelSize, Fade(GREEN, bannerAlpha));
        }

        if (frame >= 200) {
            const char* skipHint = Loc("Bấm phím bất kỳ để tiếp tục", "Press any key to continue");
            DrawText(skipHint, 250 + (452 - MeasureText(skipHint, 9)) / 2, 375, 9, Fade(LIGHTGRAY, 0.8f));
        }

        GameEndDrawing();
    }
}

int finish(int winner) {
    if (winner == 2) {
        _turn = !_turn;
        ResetTurnTimer();
        return winner;
    }
    _winner = winner;
    RecordMatchResult(winner, _botDiff);
    AchOnMatchEnd(winner, _botDiff, (int)_moveHistory.size(), gUsedUndo);
    remove(SAVE_DIR "/autosave.txt"); // ván đã xong, không cần bản tự lưu nữa
    if (winCells.empty()) FxShake(0.3f);
    PlaySfxWin();
    wineffect(winner);
    return winner;
}

bool confirmdialog(const char* vi, const char* en) {
    gTurnPause = true;
    bool mouseReady = false;
    int option = 1; // 1: Có, 2: Không
    bool result = false;
    while (!WindowShouldClose()) {
        if (!mouseReady && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) mouseReady = true;
        Vector2 mouse = GetGameMousePosition();

        GameBeginDrawing();
        drawboard(boardsize);
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.55f));
        Rectangle panel = { 300, 200, 360, 160 };
        DrawRectangleRounded({ panel.x + 4, panel.y + 4, panel.width, panel.height }, 0.08f, 6, Fade(BLACK, 0.45f));
        DrawRectangleRounded(panel, 0.08f, 6, Color{ 48, 30, 22, 255 });
        DrawRectangleRoundedLinesEx(panel, 0.08f, 6, 2.5f, Color{ 211, 176, 131, 255 });

        const char* q = Loc(vi, en);
        int qs = FitTextFontSize(q, 15, 8, (int)panel.width - 30);
        DrawText(q, (int)panel.x + ((int)panel.width - MeasureText(q, qs)) / 2, 235, qs, GOLD);

        Rectangle btnYes = { 330, 285, 140, 42 };
        Rectangle btnNo  = { 490, 285, 140, 42 };
        if (CheckCollisionPointRec(mouse, btnYes)) option = 1;
        if (CheckCollisionPointRec(mouse, btnNo)) option = 2;
        DrawRectangleRounded(btnYes, 0.15f, 4, option == 1 ? Color{ 200, 45, 35, 255 } : Color{ 80, 60, 50, 255 });
        DrawRectangleRoundedLinesEx(btnYes, 0.15f, 4, 1.5f, RAYWHITE);
        const char* yes = Loc("CÓ [Y]", "YES [Y]");
        DrawText(yes, (int)btnYes.x + ((int)btnYes.width - MeasureText(yes, 14)) / 2, (int)btnYes.y + 14, 14, WHITE);
        DrawRectangleRounded(btnNo, 0.15f, 4, option == 2 ? Color{ 220, 110, 45, 255 } : Color{ 80, 60, 50, 255 });
        DrawRectangleRoundedLinesEx(btnNo, 0.15f, 4, 1.5f, RAYWHITE);
        const char* no = Loc("KHÔNG [N]", "NO [N]");
        DrawText(no, (int)btnNo.x + ((int)btnNo.width - MeasureText(no, 14)) / 2, (int)btnNo.y + 14, 14, WHITE);
        GameEndDrawing();

        if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) option = 1;
        if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) option = 2;
        if (IsKeyPressed(KEY_Y)) { result = true; break; }
        if (IsKeyPressed(KEY_N) || IsKeyPressed(KEY_ESCAPE)) { result = false; break; }
        if (IsKeyPressed(KEY_ENTER)) { result = (option == 1); break; }
        if (mouseReady && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (CheckCollisionPointRec(mouse, btnYes)) { result = true; break; }
            if (CheckCollisionPointRec(mouse, btnNo)) { result = false; break; }
        }
    }
    PlaySfxClick();
    gTurnPause = false;
    return result;
}

int askcontinue() {
    bool mouseReady = false;
    while (!WindowShouldClose()) {
        if (!mouseReady && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            mouseReady = true;
        }

        GameBeginDrawing();
        drawboard(boardsize);
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.55f));

        Rectangle shadow = { 304, 209, 360, 230 };
        Rectangle panel  = { 300, 205, 360, 230 };
        DrawRectangleRounded(shadow, 0.08f, 6, Fade(BLACK, 0.45f));
        DrawRectangleRounded(panel, 0.08f, 6, Color{ 48, 30, 22, 255 });
        DrawRectangleRoundedLinesEx(panel, 0.08f, 6, 2.5f, Color{ 211, 176, 131, 255 });

        string winTitle;
        if (_winner == 1) {
            winTitle = Loc("NGƯỜI CHƠI 1 (X) THẮNG!", "PLAYER 1 (X) WINS!");
        } else if (_winner == -1) {
            winTitle = (_botDiff >= 0) ? Loc("MÁY (BOT) (O) THẮNG!", "BOT (O) WINS!") : Loc("NGƯỜI CHƠI 2 (O) THẮNG!", "PLAYER 2 (O) WINS!");
        } else {
            winTitle = Loc("HAI BÊN HÒA NHAU!", "DRAW GAME!");
        }
        Color winColor = (_winner == 1) ? GOLD : ((_winner == -1) ? SKYBLUE : LIGHTGRAY);
        int winTitleFontSize = FitTextFontSize(winTitle.c_str(), 18, 8, 336);
        DrawText(winTitle.c_str(), 300 + (360 - MeasureText(winTitle.c_str(), winTitleFontSize)) / 2, 228, winTitleFontSize, winColor);

        const char* promptText = Loc("CHƠI TIẾP VÁN MỚI?", "PLAY ANOTHER MATCH?");
        int promptFontSize = FitTextFontSize(promptText, 15, 9, 336);
        DrawText(promptText, 300 + (360 - MeasureText(promptText, promptFontSize)) / 2, 266, promptFontSize, RAYWHITE);

        Rectangle btnYes    = { 325, 302, 145, 40 };
        Rectangle btnNo     = { 490, 302, 145, 40 };
        Rectangle btnReplay = { 325, 356, 310, 42 };
        Vector2 mouse = GetGameMousePosition();

        bool hYes    = CheckCollisionPointRec(mouse, btnYes);
        bool hNo     = CheckCollisionPointRec(mouse, btnNo);
        bool hReplay = CheckCollisionPointRec(mouse, btnReplay);

        DrawRectangleRounded(btnYes, 0.15f, 4, hYes ? Color{ 220, 110, 45, 255 } : Color{ 80, 60, 50, 255 });
        DrawRectangleRoundedLinesEx(btnYes, 0.15f, 4, 1.5f, RAYWHITE);
        const char* yesLabel = Loc("CÓ [Y]", "YES [Y]");
        int yesSize = FitTextFontSize(yesLabel, 15, 9, (int)btnYes.width - 14);
        DrawText(yesLabel, (int)btnYes.x + ((int)btnYes.width - MeasureText(yesLabel, yesSize)) / 2, (int)btnYes.y + ((int)btnYes.height - yesSize) / 2, yesSize, WHITE);

        DrawRectangleRounded(btnNo, 0.15f, 4, hNo ? Color{ 220, 110, 45, 255 } : Color{ 80, 60, 50, 255 });
        DrawRectangleRoundedLinesEx(btnNo, 0.15f, 4, 1.5f, RAYWHITE);
        const char* noLabel = Loc("KHÔNG [N]", "NO [N]");
        int noSize = FitTextFontSize(noLabel, 15, 9, (int)btnNo.width - 14);
        DrawText(noLabel, (int)btnNo.x + ((int)btnNo.width - MeasureText(noLabel, noSize)) / 2, (int)btnNo.y + ((int)btnNo.height - noSize) / 2, noSize, WHITE);

        DrawRectangleRounded(btnReplay, 0.15f, 4, hReplay ? Color{ 190, 85, 25, 255 } : Color{ 70, 45, 35, 255 });
        DrawRectangleRoundedLinesEx(btnReplay, 0.15f, 4, 1.5f, GOLD);
        const char* replayLabel = Loc("XEM LẠI TRẬN ĐẤU [R]", "MATCH REPLAY [R]");
        int replaySize = FitTextFontSize(replayLabel, 14, 9, (int)btnReplay.width - 16);
        DrawText(replayLabel, (int)btnReplay.x + ((int)btnReplay.width - MeasureText(replayLabel, replaySize)) / 2, (int)btnReplay.y + ((int)btnReplay.height - replaySize) / 2, replaySize, hReplay ? WHITE : GOLD);

        GameEndDrawing();

        if (IsKeyPressed(KEY_Y)) return 'Y';
        if (IsKeyPressed(KEY_N) || IsKeyPressed(KEY_ESCAPE)) return 'N';
        if (IsKeyPressed(KEY_R)) return 'R';

        if (mouseReady && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (hYes) return 'Y';
            if (hNo) return 'N';
            if (hReplay) return 'R';
        }
    }
    return 'N';
}

int pausescreen() {
    gTurnPause = true;
    int option = 1;
    while (!WindowShouldClose()) {
        GameBeginDrawing();
        drawboard(boardsize);
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.55f));

        Rectangle panel = { 350, 150, 260, 300 };
        PixelPanel(panel, Color{ 48, 30, 22, 255 }, Color{ 211, 176, 131, 255 });

        const char* pauseTitle = Loc("TẠM DỪNG", "PAUSED");
        int pauseTitleSize = FitTextFontSize(pauseTitle, 24, 10, (int)panel.width - 24);
        DrawText(pauseTitle, (int)panel.x + ((int)panel.width - MeasureText(pauseTitle, pauseTitleSize)) / 2, 176, pauseTitleSize, GOLD);

        Rectangle btns[3] = { { 375, 232, 210, 44 }, { 375, 290, 210, 44 }, { 375, 348, 210, 44 } };
        const char* labels[3] = { Loc("Tiếp Tục", "Continue"), Loc("Cài Đặt", "Settings"), Loc("Thoát Ván", "Quit Match") };
        Vector2 mouse = GetGameMousePosition();
        for (int i = 0; i < 3; i++) if (CheckCollisionPointRec(mouse, btns[i])) option = i + 1;
        int clicked = 0;
        for (int i = 0; i < 3; i++) {
            if (PixelButton(btns[i], labels[i], 16, i == 2 ? PB_DANGER : PB_NORMAL, true, option == i + 1)) clicked = i + 1;
        }
        const char* hint = Loc("ESC: tiếp tục  |  W/S + Enter", "ESC: resume  |  W/S + Enter");
        DrawText(hint, (int)panel.x + ((int)panel.width - MeasureText(hint, 9)) / 2, 412, 9, Color{ 200, 170, 140, 255 });

        GameEndDrawing();

        if (InputPressed(KEY_UP) || InputPressed(KEY_W)) option = (option == 1) ? 3 : option - 1;
        if (InputPressed(KEY_DOWN) || InputPressed(KEY_S)) option = (option == 3) ? 1 : option + 1;
        if (InputPressed(KEY_ENTER)) { PlaySfxClick(); clicked = option; }
        if (InputPressed(KEY_ESCAPE)) { PlaySfxClick(); clicked = 1; }

        if (clicked == 2) {
            settingscreen();
            StartScreenFade();
            continue;
        }
        if (clicked == 1 || clicked == 3) {
            gTurnPause = false;
            return clicked == 1 ? 1 : 2;
        }
    }
    gTurnPause = false;
    return 1;
}

void exitconfirmscreen() {
    gTurnPause = true;
    int option = 1;
    while (!WindowShouldClose()) {
        GameBeginDrawing();
        drawboard(boardsize);
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.6f));

        Rectangle shadow = { 344, 204, 320, 260 };
        Rectangle panel  = { 340, 200, 320, 260 };
        DrawRectangleRounded(shadow, 0.08f, 6, Fade(BLACK, 0.45f));
        DrawRectangleRounded(panel, 0.08f, 6, Color{ 48, 30, 22, 255 });
        DrawRectangleRoundedLinesEx(panel, 0.08f, 6, 2.5f, Color{ 211, 176, 131, 255 });

        const char* exitTitle = Loc("BẠN CÓ MUỐN LƯU?", "DO YOU WANT TO SAVE?");
        int exitTitleSize = FitTextFontSize(exitTitle, 20, 10, (int)panel.width - 28);
        DrawText(exitTitle, (int)panel.x + ((int)panel.width - MeasureText(exitTitle, exitTitleSize)) / 2, 230 + (20 - exitTitleSize) / 2, exitTitleSize, GOLD);

        Rectangle btnSave     = { 370, 285, 260, 45 };
        Rectangle btnDontSave = { 370, 350, 260, 45 };
        Vector2 mouse = GetGameMousePosition();

        if (CheckCollisionPointRec(mouse, btnSave)) option = 1;
        if (CheckCollisionPointRec(mouse, btnDontSave)) option = 2;

        DrawRectangleRounded(btnSave, 0.15f, 4, (option == 1) ? Color{ 220, 110, 45, 255 } : Color{ 80, 60, 50, 255 });
        DrawRectangleRoundedLinesEx(btnSave, 0.15f, 4, 1.5f, RAYWHITE);
        const char* saveLabel = Loc("Lưu Ván Đấu", "Save Game");
        int saveLabelSize = FitTextFontSize(saveLabel, 18, 10, (int)btnSave.width - 20);
        DrawText(saveLabel, (int)btnSave.x + ((int)btnSave.width - MeasureText(saveLabel, saveLabelSize)) / 2, (int)btnSave.y + ((int)btnSave.height - saveLabelSize) / 2, saveLabelSize, WHITE);

        DrawRectangleRounded(btnDontSave, 0.15f, 4, (option == 2) ? Color{ 220, 110, 45, 255 } : Color{ 80, 60, 50, 255 });
        DrawRectangleRoundedLinesEx(btnDontSave, 0.15f, 4, 1.5f, RAYWHITE);
        const char* dontSaveLabel = Loc("Không Lưu", "Don't Save");
        int dontSaveLabelSize = FitTextFontSize(dontSaveLabel, 18, 10, (int)btnDontSave.width - 20);
        DrawText(dontSaveLabel, (int)btnDontSave.x + ((int)btnDontSave.width - MeasureText(dontSaveLabel, dontSaveLabelSize)) / 2, (int)btnDontSave.y + ((int)btnDontSave.height - dontSaveLabelSize) / 2, dontSaveLabelSize, WHITE);

        GameEndDrawing();

        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) option = 1;
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) option = 2;
        if (IsKeyPressed(KEY_ESCAPE)) {
            PlaySfxClick();
            gTurnPause = false;
            return;
        }

        bool doSave = false;
        bool doExit = false;

        if (IsKeyPressed(KEY_ENTER)) {
            PlaySfxClick();
            if (option == 1) doSave = true;
            else doExit = true;
        }

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (CheckCollisionPointRec(mouse, btnSave)) { PlaySfxClick(); doSave = true; }
            if (CheckCollisionPointRec(mouse, btnDontSave)) { PlaySfxClick(); doExit = true; }
        }

        if (doSave) {
            bool saved = OpenSaveGameDialog();
            gTurnPause = false;
            if (saved) return;
            continue;
        }

        if (doExit) {
            gTurnPause = false;
            return;
        }
    }
    gTurnPause = false;
}

// Bố cục Menu chính
static int gMenuKeyOption = 0;     // mục đang chọn bằng bàn phím / tay cầm
static bool gMenuKeyNav = false;   // đang điều khiển bằng phím (hiện viền chọn)
static const int MENU_FONT_SIZE = 16;
static const float MENU_FONT_SPACING = 1.0f;
static const Color MENU_TEXT_COLOR = { 176, 64, 30, 255 };
static const Color MENU_TEXT_HOVER_COLOR = { 110, 38, 12, 255 };

static const int TOTAL_MAIN_OPTIONS = 7;

Rectangle GetMainButtonRect(int index) {
    float x = ((float)SCREEN_WIDTH - 280.0f) / 2.0f;
    float y = 160.0f + index * 52.0f;
    return { x, y, 280.0f, 44.0f };
}

void drawmainscreen() {
    DrawBackgroundCover(texMainBackground);
    FxAmbientDust(9.0f); // bụi phấn lơ lửng trong lớp học

    // Vẽ Logo căn giữa (330x145), nhấp nhô nhẹ theo từng pixel
    float bob = roundf(sinf((float)GetTime() * 1.6f) * 3.0f);
    Rectangle srcLogo = { 0.0f, 0.0f, (float)texLogo.width, (float)texLogo.height };
    Rectangle dstLogo = { ((float)SCREEN_WIDTH - 330.0f) / 2.0f, 10.0f + bob, 330.0f, 145.0f };
    DrawTexturePro(texLogo, srcLogo, dstLogo, { 0.0f, 0.0f }, 0.0f, WHITE);

    Vector2 mouse = GetGameMousePosition();
    for (int i = 0; i < TOTAL_MAIN_OPTIONS; i++) {
        Rectangle r = GetMainButtonRect(i);
        bool hovered = CheckCollisionPointRec(mouse, r) || (i == gMenuKeyOption && gMenuKeyNav);
        // Nhấn giữ: nút lún xuống 2px
        if (hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, r)) r.y += 2.0f;

        if (hovered) {
            Rectangle srcH = { 0.0f, 0.0f, (float)texBarHover.width, (float)texBarHover.height };
            Rectangle dstH = { r.x - 10.0f, r.y - 5.0f, r.width + 20.0f, r.height + 10.0f };
            DrawTexturePro(texBarHover, srcH, dstH, { 0.0f, 0.0f }, 0.0f, WHITE);
        }
        else {
            Rectangle srcB = { 0.0f, 0.0f, (float)texBar.width, (float)texBar.height };
            DrawTexturePro(texBar, srcB, r, { 0.0f, 0.0f }, 0.0f, WHITE);
        }

        const char* menuLabelsVI[TOTAL_MAIN_OPTIONS] = { "Chơi Mới", "Tải Game", "Cài Đặt", "Âm Nhạc", "Thống Kê", "Thông Tin", "Thoát" };
        const char* menuLabelsEN[TOTAL_MAIN_OPTIONS] = { "New Game", "Load Game", "Settings", "Music", "Statistics", "Credits", "Exit" };
        const char* label = (_lang == LANG_VI) ? menuLabelsVI[i] : menuLabelsEN[i];

        Vector2 ts = MeasureTextFx(fontPixel, label, (float)MENU_FONT_SIZE, MENU_FONT_SPACING);
        Vector2 pos = { (float)(int)(r.x + (r.width - ts.x) / 2.0f), (float)(int)(r.y + (r.height - ts.y) / 2.0f) - 2.0f };
        DrawTextFx(fontPixel, label, pos, (float)MENU_FONT_SIZE, MENU_FONT_SPACING,
            hovered ? MENU_TEXT_HOVER_COLOR : MENU_TEXT_COLOR);
    }
}

void mainscreen() {
    int option = 0;
    while (!WindowShouldClose()) {
        if (IsMusicPlayerOpen()) {
            HandleMusicPlayerInput();
            GameBeginDrawing();
            drawmainscreen();
            DrawMusicPlayer();
            GameEndDrawing();

            if (IsKeyPressed(KEY_ESCAPE)) {
                CloseMusicPlayer();
            }
            continue;
        }

        Vector2 mouse = GetGameMousePosition();
        Vector2 md = GetMouseDelta();
        if (md.x != 0.0f || md.y != 0.0f) gMenuKeyNav = false;
        for (int i = 0; i < TOTAL_MAIN_OPTIONS; i++) {
            if (!gMenuKeyNav && CheckCollisionPointRec(mouse, GetMainButtonRect(i)) && option != i) { option = i; PlaySfxHover(); }
        }
        gMenuKeyOption = option;

        GameBeginDrawing();
        drawmainscreen();
        GameEndDrawing();

        if (InputPressed(KEY_UP) || InputPressed(KEY_W)) {
            option = (option == 0) ? TOTAL_MAIN_OPTIONS - 1 : option - 1;
            gMenuKeyNav = true; PlaySfxHover();
        }
        if (InputPressed(KEY_DOWN) || InputPressed(KEY_S)) {
            option = (option == TOTAL_MAIN_OPTIONS - 1) ? 0 : option + 1;
            gMenuKeyNav = true; PlaySfxHover();
        }

        if (InputPressed(KEY_ENTER) || (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, GetMainButtonRect(option)))) {
            PlaySfxClick();
            if (option != 3 && option != 6) StartScreenFade();
            switch (option) {
            case 0: newgamescreen(); break;
            case 1: loadgamescreen(); break;
            case 2: settingscreen(); break;
            case 3: OpenMusicPlayer(); break;
            case 4: statsscreen(); break;
            case 5: creditscreen(); break;
            case 6: SaveSettings(); return;
            }
            if (option != 3) StartScreenFade();
        }
    }
}

void newgamescreen() {
    int option = 0;
    while (!WindowShouldClose()) {
        Vector2 mouse = GetGameMousePosition();
        GameBeginDrawing();
        DrawBackgroundCover(texMainBackground);
        
        Rectangle panelShadow = { 314, 114, 372, 380 };
        Rectangle panel       = { 310, 110, 372, 380 };
        DrawRectangleRounded(panelShadow, 0.08f, 6, Fade(BLACK, 0.45f));
        DrawRectangleRounded(panel, 0.08f, 6, Color{ 48, 30, 22, 255 });
        DrawRectangleRoundedLinesEx(panel, 0.08f, 6, 2.5f, Color{ 211, 176, 131, 255 });

        DrawText(Loc("CHỌN CHẾ ĐỘ CHƠI", "CHOOSE GAME MODE"), 310 + (372 - MeasureText(Loc("CHỌN CHẾ ĐỘ CHƠI", "CHOOSE GAME MODE"), 14)) / 2, 145, 14, GOLD);

        const char* optsVI[2] = { "Chơi Với Bạn", "Chơi Với Máy" };
        const char* optsEN[2] = { "Play With Friend", "Play With Bot" };

        for (int i = 0; i < 2; i++) {
            Rectangle r = { 346, (float)(205 + i * 75), 300, 52 };
            bool hovered = CheckCollisionPointRec(mouse, r);
            if (hovered) option = i;

            DrawRectangleRounded(r, 0.2f, 4, (option == i) ? Color{ 220, 110, 45, 255 } : Color{ 80, 60, 50, 255 });
            DrawRectangleRoundedLinesEx(r, 0.2f, 4, 1.5f, RAYWHITE);

            const char* optText = (_lang == LANG_VI) ? optsVI[i] : optsEN[i];
            int textW = MeasureText(optText, 14);
            DrawText(optText, (int)(r.x + (r.width - textW) / 2), (int)(r.y + 19), 14, WHITE);
        }

        Rectangle btnBack = { 346, 380, 300, 46 };
        bool hBack = CheckCollisionPointRec(mouse, btnBack);
        DrawRectangleRounded(btnBack, 0.2f, 4, hBack ? Color{ 180, 60, 40, 255 } : Color{ 60, 40, 30, 255 });
        DrawRectangleRoundedLinesEx(btnBack, 0.2f, 4, 1.5f, Color{ 211, 176, 131, 255 });
        DrawText(Loc("QUAY LẠI", "BACK"), 346 + (300 - MeasureText(Loc("QUAY LẠI", "BACK"), 12)) / 2, 395, 12, GOLD);

        GameEndDrawing();

        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) option = (option == 0) ? 1 : 0;
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) option = (option == 1) ? 0 : 1;
        if (IsKeyPressed(KEY_ESCAPE)) { PlaySfxClick(); return; }

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (hBack) { PlaySfxClick(); return; }
            if (CheckCollisionPointRec(mouse, { 346, 205, 300, 52 })) {
                PlaySfxClick();
                if (characterselectscreen(false) == 1) {
                    PvP();
                    return;
                }
            }
            if (CheckCollisionPointRec(mouse, { 346, 280, 300, 52 })) {
                PlaySfxClick();
                PvBscreen();
                return;
            }
        }
        if (IsKeyPressed(KEY_ENTER)) {
            PlaySfxClick();
            if (option == 0) {
                if (characterselectscreen(false) == 1) {
                    PvP();
                    return;
                }
            }
            else {
                PvBscreen();
                return;
            }
        }
    }
}

void PvBscreen() {
    int option = 0;
    while (!WindowShouldClose()) {
        Vector2 mouse = GetGameMousePosition();
        GameBeginDrawing();
        DrawBackgroundCover(texMainBackground);

        Rectangle panelShadow = { 334, 104, 332, 405 };
        Rectangle panel       = { 330, 100, 332, 405 };
        DrawRectangleRounded(panelShadow, 0.08f, 6, Fade(BLACK, 0.45f));
        DrawRectangleRounded(panel, 0.08f, 6, Color{ 48, 30, 22, 255 });
        DrawRectangleRoundedLinesEx(panel, 0.08f, 6, 2.5f, Color{ 211, 176, 131, 255 });

        DrawText(Loc("CHỌN ĐỘ KHÓ BOT", "BOT DIFFICULTY"), 330 + (332 - MeasureText(Loc("CHỌN ĐỘ KHÓ BOT", "BOT DIFFICULTY"), 14)) / 2, 130, 14, GOLD);

        const char* lvlsVI[3] = { "Dễ", "Trung Bình", "Khó" };
        const char* lvlsEN[3] = { "Easy", "Medium", "Hard" };

        for (int i = 0; i < 3; i++) {
            Rectangle r = { 366, (float)(185 + i * 65), 260, 48 };
            bool hovered = CheckCollisionPointRec(mouse, r);
            if (hovered) option = i;

            DrawRectangleRounded(r, 0.2f, 4, (option == i) ? Color{ 220, 110, 45, 255 } : Color{ 80, 60, 50, 255 });
            DrawRectangleRoundedLinesEx(r, 0.2f, 4, 1.5f, RAYWHITE);

            const char* lvlText = (_lang == LANG_VI) ? lvlsVI[i] : lvlsEN[i];
            int textW = MeasureText(lvlText, 14);
            DrawText(lvlText, (int)(r.x + (r.width - textW) / 2), (int)(r.y + 17), 14, WHITE);
        }

        Rectangle btnBack = { 366, 395, 260, 46 };
        bool hBack = CheckCollisionPointRec(mouse, btnBack);
        DrawRectangleRounded(btnBack, 0.2f, 4, hBack ? Color{ 180, 60, 40, 255 } : Color{ 60, 40, 30, 255 });
        DrawRectangleRoundedLinesEx(btnBack, 0.2f, 4, 1.5f, Color{ 211, 176, 131, 255 });
        DrawText(Loc("QUAY LẠI", "BACK"), 366 + (260 - MeasureText(Loc("QUAY LẠI", "BACK"), 12)) / 2, 412, 12, GOLD);

        GameEndDrawing();

        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) option = (option == 0) ? 2 : option - 1;
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) option = (option == 2) ? 0 : option + 1;
        if (IsKeyPressed(KEY_ESCAPE)) { PlaySfxClick(); return; }

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (hBack) { PlaySfxClick(); return; }
            for (int i = 0; i < 3; i++) {
                if (CheckCollisionPointRec(mouse, { 366, (float)(185 + i * 65), 260, 48 })) {
                    PlaySfxClick();
                    _botDiff = i;
                    if (characterselectscreen(true) == 1) {
                        PvB(i);
                        return;
                    }
                }
            }
        }

        if (IsKeyPressed(KEY_ENTER)) {
            PlaySfxClick();
            _botDiff = option;
            if (characterselectscreen(true) == 1) {
                PvB(option);
                return;
            }
        }
    }
}

void loadgamescreen() {
    OpenLoadGameScreen();
}

void creditscreen() {
    while (!WindowShouldClose()) {
        Vector2 mouse = GetGameMousePosition();
        GameBeginDrawing();
        DrawBackgroundCover(texMainBackground);

        Rectangle panelShadow = { 224, 44, 512, 452 };
        Rectangle panel       = { 220, 40, 512, 452 };
        DrawRectangleRounded(panelShadow, 0.08f, 6, Fade(BLACK, 0.45f));
        DrawRectangleRounded(panel, 0.08f, 6, Color{ 48, 30, 22, 255 });
        DrawRectangleRoundedLinesEx(panel, 0.08f, 6, 2.5f, Color{ 211, 176, 131, 255 });

        const char* creditsTitle = Loc("THÔNG TIN ĐỒ ÁN / CREDITS", "PROJECT INFO / CREDITS");
        int creditsTitleSize = FitTextFontSize(creditsTitle, 22, 10, 480);
        DrawText(creditsTitle, 220 + (512 - MeasureText(creditsTitle, creditsTitleSize)) / 2, 65, creditsTitleSize, GOLD);

        Rectangle contentFrame = { 245, 110, 462, 275 };
        DrawRectangleRounded(contentFrame, 0.06f, 4, Color{ 35, 20, 15, 255 });
        DrawRectangleRoundedLinesEx(contentFrame, 0.06f, 4, 1.5f, Color{ 140, 100, 75, 255 });

        BeginScissorMode((int)contentFrame.x + 8, (int)contentFrame.y + 8,
                         (int)contentFrame.width - 16, (int)contentFrame.height - 16);
        auto drawFittedCredit = [](const char* text, int x, int y, int maxSize, int maxWidth, Color color) {
            int fontSize = maxSize;
            while (fontSize > 8 && MeasureTextFx(fontPixel, text, (float)fontSize, 1.0f).x > (float)maxWidth) {
                --fontSize;
            }
            DrawTextFx(fontPixel, text, { (float)x, (float)y }, (float)fontSize, 1.0f, color);
        };

        int startY = 124;
        drawFittedCredit(Loc("ĐỒ ÁN: CARO (GOMOKU)", "PROJECT: CARO (GOMOKU)"), 265, startY, 12, 420, SKYBLUE);
        drawFittedCredit(Loc("Môn học: Fundamentals of Programming", "Course: Fundamentals of Programming"), 265, startY + 25, 11, 420, RAYWHITE);
        drawFittedCredit(Loc("Ngôn ngữ: C++ / Visual Studio", "Language: C++ / Visual Studio"), 265, startY + 47, 11, 420, RAYWHITE);
        drawFittedCredit(Loc("Đồ họa: Raylib 6.0", "Graphics: Raylib 6.0"), 265, startY + 69, 11, 420, RAYWHITE);
        drawFittedCredit(Loc("TÍNH NĂNG", "FEATURES"), 265, startY + 99, 12, 420, GOLD);
        drawFittedCredit(Loc("- PvP và đấu Bot", "- PvP and Bot matches"), 280, startY + 123, 10, 405, LIGHTGRAY);
        drawFittedCredit(Loc("- Chọn nhân vật, nhạc Retro", "- Character selection, retro music"), 280, startY + 144, 10, 405, LIGHTGRAY);
        drawFittedCredit(Loc("- Lưu / tải ván đấu", "- Save / load matches"), 280, startY + 165, 10, 405, LIGHTGRAY);
        drawFittedCredit(Loc("- Đi lại và giới hạn thời gian", "- Undo and turn timer"), 280, startY + 186, 10, 405, LIGHTGRAY);
        drawFittedCredit(Loc("Font chữ: VT323 (SIL Open Font License)", "Font: VT323 (SIL Open Font License)"), 265, startY + 216, 10, 420, Color{ 180, 160, 140, 255 });
        EndScissorMode();

        Rectangle btnBack = { 326, 410, 300, 46 };
        bool hBack = CheckCollisionPointRec(mouse, btnBack);
        DrawRectangleRounded(btnBack, 0.15f, 4, hBack ? Color{ 180, 60, 40, 255 } : Color{ 60, 40, 30, 255 });
        DrawRectangleRoundedLinesEx(btnBack, 0.15f, 4, 1.5f, Color{ 211, 176, 131, 255 });
        const char* backLabel = Loc("QUAY LẠI MENU", "BACK TO MENU");
        int backFontSize = FitTextFontSize(backLabel, 16, 9, (int)btnBack.width - 20);
        DrawText(backLabel, (int)btnBack.x + ((int)btnBack.width - MeasureText(backLabel, backFontSize)) / 2,
                 (int)btnBack.y + ((int)btnBack.height - backFontSize) / 2, backFontSize, GOLD);

        GameEndDrawing();

        if (IsKeyPressed(KEY_ESCAPE)) { PlaySfxClick(); return; }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hBack) { PlaySfxClick(); return; }
    }
}

// ---------------------------------------------------------------------------
// CÀI ĐẶT: 3 tab (Chung / Âm thanh / Hiển thị), công tắc + thanh trượt pixel
// ---------------------------------------------------------------------------
static void DrawSettingLabel(const char* label, const char* sub, int y) {
    DrawText(label, 290, y + 4, 14, RAYWHITE);
    if (sub) DrawText(sub, 290, y + 24, 9, Color{ 190, 160, 130, 255 });
}

int gSettingsTab = 0;
void settingscreen() {
    int& tab = gSettingsTab;
    bool mouseReady = false;
    int dirtyFrames = 0; // gom nhiều thay đổi (kéo thanh trượt) rồi mới ghi file
    while (!WindowShouldClose()) {
        if (!mouseReady && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) mouseReady = true;
        Vector2 mouse = GetGameMousePosition();
        bool click = mouseReady && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        bool changed = false;

        GameBeginDrawing();
        DrawBackgroundCover(texMainBackground);

        Rectangle panel = { 250, 24, 460, 492 };
        PixelPanel(panel, Color{ 48, 30, 22, 255 }, Color{ 211, 176, 131, 255 });
        const char* title = Loc("CÀI ĐẶT GAME", "SETTINGS");
        DrawText(title, 250 + (460 - MeasureText(title, 22)) / 2, 44, 22, GOLD);

        const char* tabs[3] = { Loc("CHUNG", "GENERAL"), Loc("ÂM THANH", "AUDIO"), Loc("HIỂN THỊ", "DISPLAY") };
        int newTab = PixelTabs({ 275, 84, 410, 34 }, tabs, 3, tab);
        if (newTab != tab) tab = newTab;

        Rectangle content = { 275, 130, 410, 292 };
        PixelPanel(content, Color{ 35, 20, 15, 255 }, Color{ 140, 100, 75, 255 }, 4);

        const int ctrlX = 545;
        if (tab == 0) {
            DrawSettingLabel(Loc("Ngôn ngữ", "Language"), Loc("Tiếng Việt / English", "Vietnamese / English"), 148);
            if (PixelButton({ (float)ctrlX, 148, 120, 34 }, _lang == LANG_VI ? "VI" : "EN", 14, PB_PRIMARY)) { ToggleLanguage(); changed = true; }

            DrawSettingLabel(Loc("Luật chặn 2 đầu", "Block both ends"), Loc("5 quân bị chặn 2 đầu không thắng", "Blocked five does not win"), 206);
            if (PixelToggle({ (float)ctrlX, 208, 84, 30 }, _block2ends) && click) { PlaySfxClick(); _block2ends = !_block2ends; changed = true; }

            DrawSettingLabel(Loc("Giờ mỗi lượt", "Turn timer"), Loc("0 = không giới hạn", "0 = unlimited"), 264);
            const int times[6] = { 0, 10, 15, 20, 30, 60 };
            for (int i = 0; i < 6; i++) {
                Rectangle b = { 290.0f + i * 62.0f, 300, 56, 30 };
                const char* lb = times[i] == 0 ? Loc("KHÔNG", "OFF") : TextFormat("%ds", times[i]);
                if (PixelButton(b, lb, 12, PB_NORMAL, true, _turnTimeLimit == times[i])) { _turnTimeLimit = times[i]; changed = true; }
            }
            DrawSettingLabel(Loc("Phím tắt", "Shortcuts"), nullptr, 350);
            const char* k1 = Loc("WASD/mũi tên: di chuyển   Enter/Space: đánh", "WASD/arrows: move   Enter/Space: place");
            const char* k2 = Loc("U: đi lại   R: đi tới   ESC: tạm dừng", "U: undo   R: redo   ESC: pause");
            const char* k3 = Loc("Có hỗ trợ tay cầm (D-pad, A, Start)", "Gamepad supported (D-pad, A, Start)");
            DrawText(k1, 290, 372, FitTextFontSize(k1, 10, 7, 380), Color{ 220, 200, 170, 255 });
            DrawText(k2, 290, 388, FitTextFontSize(k2, 10, 7, 380), Color{ 220, 200, 170, 255 });
            DrawText(k3, 290, 404, FitTextFontSize(k3, 10, 7, 380), Color{ 160, 200, 150, 255 });
        }
        else if (tab == 1) {
            DrawSettingLabel(Loc("Âm thanh", "Sound"), Loc("Tắt toàn bộ nhạc và hiệu ứng", "Mute everything"), 148);
            if (PixelToggle({ (float)ctrlX, 150, 84, 30 }, _sound) && click) { PlaySfxClick(); _sound = !_sound; changed = true; }

            DrawSettingLabel(Loc("Nhạc nền", "Music"), TextFormat("%d%%", gMusicVol), 210);
            int mv = PixelSlider({ 430, 222, 235, 14 }, gMusicVol, 101);
            if (mv != gMusicVol) { gMusicVol = mv; changed = true; }

            DrawSettingLabel(Loc("Hiệu ứng", "Effects"), TextFormat("%d%%", gSfxVol), 272);
            int sv = PixelSlider({ 430, 284, 235, 14 }, gSfxVol, 102);
            if (sv != gSfxVol) { gSfxVol = sv; changed = true; }
            if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, { 424, 270, 247, 40 })) PlaySfxPlace(); // nghe thử

            DrawText(Loc("Nhạc phát từ mục Âm Nhạc ở menu chính.", "Pick songs from Music in the main menu."), 290, 350, 10, Color{ 200, 175, 145, 255 });
            if (!_sound) DrawText(Loc("Đang tắt tiếng - bật Âm thanh để nghe.", "Muted - turn Sound on to hear."), 290, 372, 10, Color{ 255, 150, 120, 255 });
        }
        else {
            DrawSettingLabel(Loc("Toàn màn hình", "Fullscreen"), Loc("Hoặc kéo giãn cửa sổ tùy ý", "Or resize the window freely"), 148);
            if (PixelToggle({ (float)ctrlX, 150, 84, 30 }, _fullscreen) && click) { PlaySfxClick(); ToggleGameFullscreen(); changed = true; }

            DrawSettingLabel(Loc("Rung màn hình", "Screen shake"), Loc("Khi thắng / đầu hàng", "On win / resign"), 204);
            if (PixelToggle({ (float)ctrlX, 206, 84, 30 }, gShakeOn) && click) { PlaySfxClick(); gShakeOn = !gShakeOn; changed = true; if (gShakeOn) FxShake(0.4f); }

            DrawSettingLabel(Loc("Hạt hiệu ứng", "Particles"), Loc("Bụi, tia lửa, pháo giấy", "Dust, sparks, confetti"), 260);
            if (PixelToggle({ (float)ctrlX, 262, 84, 30 }, gParticlesOn) && click) { PlaySfxClick(); gParticlesOn = !gParticlesOn; changed = true; if (!gParticlesOn) FxClear(); }

            DrawSettingLabel(Loc("Hiện FPS", "Show FPS"), Loc("Góc dưới bên trái", "Bottom-left corner"), 316);
            if (PixelToggle({ (float)ctrlX, 318, 84, 30 }, gShowFps) && click) { PlaySfxClick(); gShowFps = !gShowFps; changed = true; }
        }

        bool back = PixelButton({ 330, 440, 300, 46 }, Loc("QUAY LẠI", "BACK"), 16, PB_NORMAL);
        DrawText(Loc("TAB: đổi mục", "TAB: switch tab"), 250 + (460 - MeasureText(Loc("TAB: đổi mục", "TAB: switch tab"), 9)) / 2, 496, 9, Color{ 190, 160, 130, 255 });

        GameEndDrawing();

        if (IsKeyPressed(KEY_TAB)) { PlaySfxClick(); tab = (tab + 1) % 3; }
        if (changed) dirtyFrames = 20;
        if (dirtyFrames > 0 && --dirtyFrames == 0) SaveSettings();
        if (InputPressed(KEY_ESCAPE)) { PlaySfxClick(); back = true; }
        if (back) { SaveSettings(); return; }
    }
    SaveSettings();
}

// Cúp / ổ khóa pixel cho danh sách thành tích
static void DrawAchIcon(int x, int y, bool unlocked) {
    if (unlocked) {
        DrawRectangle(x + 4, y + 2, 20, 12, GOLD);
        DrawRectangle(x, y + 4, 4, 7, GOLD);
        DrawRectangle(x + 24, y + 4, 4, 7, GOLD);
        DrawRectangle(x + 10, y + 14, 8, 6, GOLD);
        DrawRectangle(x + 6, y + 20, 16, 4, Color{ 200, 150, 40, 255 });
        DrawRectangle(x + 7, y + 4, 3, 6, Color{ 255, 240, 170, 255 });
    }
    else {
        Color g = { 110, 96, 88, 255 };
        DrawRectangle(x + 8, y + 2, 12, 3, g);
        DrawRectangle(x + 6, y + 4, 3, 8, g);
        DrawRectangle(x + 19, y + 4, 3, 8, g);
        DrawRectangle(x + 4, y + 11, 20, 13, g);
        DrawRectangle(x + 13, y + 15, 3, 5, Color{ 40, 30, 26, 255 });
    }
}

int gStatsTab = 0;
void statsscreen() {
    int& tab = gStatsTab;
    bool mouseReady = false;
    while (!WindowShouldClose()) {
        if (!mouseReady && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) mouseReady = true;
        Vector2 mouse = GetGameMousePosition();

        GameBeginDrawing();
        DrawBackgroundCover(texMainBackground);

        Rectangle panel = { 200, 20, 560, 500 };
        PixelPanel(panel, Color{ 48, 30, 22, 255 }, Color{ 211, 176, 131, 255 });

        const char* title = Loc("THỐNG KÊ & THÀNH TÍCH", "STATS & ACHIEVEMENTS");
        int ts = FitTextFontSize(title, 20, 10, 520);
        DrawText(title, 200 + (560 - MeasureText(title, ts)) / 2, 38, ts, GOLD);

        const char* tabs[3] = { Loc("THẮNG / THUA", "WIN / LOSS"),
                                TextFormat(Loc("THÀNH TÍCH %d/%d", "ACHIEVEMENTS %d/%d"), AchCount(), (int)ACH_COUNT),
                                Loc("NHÂN VẬT", "CHARACTERS") };
        // TextFormat dùng bộ đệm xoay vòng nên chép nhãn tab 2 ra trước khi gọi tiếp
        string tab1 = tabs[1];
        tabs[1] = tab1.c_str();
        tab = PixelTabs({ 225, 72, 510, 34 }, tabs, 3, tab);

        Rectangle frame = { 225, 116, 510, 312 };
        PixelPanel(frame, Color{ 35, 20, 15, 255 }, Color{ 140, 100, 75, 255 }, 4);

        if (tab == 0) {
            // Bảng: cột Thắng / Thua / Hòa / Tỉ lệ thắng
            const int colX[5] = { 245, 440, 515, 590, 660 };
            int y = 132;
            DrawText(Loc("CHẾ ĐỘ", "MODE"), colX[0], y, 11, SKYBLUE);
            DrawText(Loc("THẮNG", "WIN"), colX[1], y, 11, SKYBLUE);
            DrawText(Loc("THUA", "LOSS"), colX[2], y, 11, SKYBLUE);
            DrawText(Loc("HÒA", "DRAW"), colX[3], y, 11, SKYBLUE);
            DrawText("%", colX[4], y, 11, SKYBLUE);
            DrawRectangle(240, y + 18, 480, 2, Color{ 140, 100, 75, 255 });

            auto row = [&](const char* name, int w, int l, int d, int yy) {
                int total = w + l + d;
                DrawText(name, colX[0], yy, 11, RAYWHITE);
                DrawText(TextFormat("%d", w), colX[1], yy, 11, GREEN);
                DrawText(TextFormat("%d", l), colX[2], yy, 11, Color{ 255, 130, 110, 255 });
                DrawText(TextFormat("%d", d), colX[3], yy, 11, LIGHTGRAY);
                DrawText(total > 0 ? TextFormat("%d", w * 100 / total) : "-", colX[4], yy, 11, GOLD);
                // thanh tỉ lệ thắng dạng khối nhỏ
                if (total > 0) {
                    int seg = w * 10 / total;
                    for (int s = 0; s < 10; s++)
                        DrawRectangle(colX[0] + 120 + s * 6, yy + 4, 5, 6, s < seg ? Color{ 120, 220, 120, 255 } : Color{ 60, 46, 40, 255 });
                }
            };
            row(Loc("Bot Dễ", "Bot Easy"), gStats.pvb[0][0], gStats.pvb[0][1], gStats.pvb[0][2], 162);
            row(Loc("Bot Trung Bình", "Bot Medium"), gStats.pvb[1][0], gStats.pvb[1][1], gStats.pvb[1][2], 188);
            row(Loc("Bot Khó", "Bot Hard"), gStats.pvb[2][0], gStats.pvb[2][1], gStats.pvb[2][2], 214);
            row(Loc("2 Người (X thắng)", "PvP (X wins)"), gStats.pvp[0], gStats.pvp[1], gStats.pvp[2], 240);

            DrawRectangle(240, 266, 480, 2, Color{ 140, 100, 75, 255 });
            DrawText(Loc("SỐ VÁN THẮNG THEO NHÂN VẬT", "WINS BY CHARACTER"), 245, 278, 11, SKYBLUE);
            int best = 0;
            for (int i = 1; i < TOTAL_CHARS; i++) if (gStats.charWins[i] > gStats.charWins[best]) best = i;
            for (int i = 0; i < TOTAL_CHARS; i++) {
                int cx = 245 + (i % 2) * 240;
                int cy = 304 + (i / 2) * 26;
                Color c = (gStats.charWins[i] > 0 && i == best) ? GOLD : RAYWHITE;
                DrawText(TextFormat("%s: %d", GetCharName(i), gStats.charWins[i]), cx, cy, 11, c);
            }
            DrawText(TextFormat(Loc("Tổng số ván: %d   |   Chuỗi thắng Bot dài nhất: %d", "Games played: %d   |   Best bot streak: %d"),
                                AchGamesPlayed(), AchBestStreak()), 245, 392, 11, GOLD);
        }
        else if (tab == 1) {
            for (int i = 0; i < ACH_COUNT; i++) {
                int col = i % 2, rowi = i / 2;
                Rectangle cell = { 235.0f + col * 248, 124.0f + rowi * 50, 240, 44 };
                bool un = AchUnlocked(i);
                PixelPanel(cell, un ? Color{ 70, 46, 28, 255 } : Color{ 42, 30, 26, 255 }, un ? Color{ 211, 176, 131, 255 } : Color{ 80, 66, 60, 255 }, 4);
                DrawAchIcon((int)cell.x + 8, (int)cell.y + 9, un);
                const AchInfo& a = AchGet(i);
                const char* nm = Loc(a.nameVI, a.nameEN);
                const char* ds = Loc(a.descVI, a.descEN);
                DrawText(nm, (int)cell.x + 44, (int)cell.y + 7, FitTextFontSize(nm, 13, 9, 186), un ? GOLD : Color{ 160, 145, 135, 255 });
                DrawText(ds, (int)cell.x + 44, (int)cell.y + 26, FitTextFontSize(ds, 9, 7, 186), un ? RAYWHITE : Color{ 130, 118, 110, 255 });
            }
        }
        else {
            for (int i = 0; i < TOTAL_CHARS; i++) {
                int col = i % 3, rowi = i / 3;
                Rectangle card = { 237.0f + col * 164, 126.0f + rowi * 148, 156, 140 };
                bool hv = CheckCollisionPointRec(mouse, card);
                PixelPanel(card, hv ? Color{ 66, 42, 30, 255 } : Color{ 48, 32, 25, 255 }, hv ? GOLD : Color{ 120, 90, 70, 255 }, 4);
                Rectangle av = { card.x + 8, card.y + 8, 56, 56 };
                DrawTexturePro(texCharAvas[i], { 0, 0, (float)texCharAvas[i].width, (float)texCharAvas[i].height }, av, { 0, 0 }, 0, WHITE);
                DrawRectangleLinesEx(av, 2, Color{ 140, 100, 75, 255 });
                const char* nm = GetCharName(i);
                DrawText(nm, (int)card.x + 70, (int)card.y + 12, FitTextFontSize(nm, 12, 8, 80), RAYWHITE);
                DrawText(TextFormat(Loc("Thắng: %d", "Wins: %d"), gStats.charWins[i]), (int)card.x + 70, (int)card.y + 34, 10, Color{ 200, 175, 145, 255 });
                DrawLevelBadge(i, (int)card.x + 8, (int)card.y + 76, 140, GOLD);
                DrawText(TextFormat("%d EXP", CharExp(i)), (int)card.x + 8, (int)card.y + 100, 10, Color{ 140, 210, 255, 255 });
                const char* t = GetCharTitle(i);
                DrawText(t, (int)card.x + 8, (int)card.y + 118, FitTextFontSize(t, 9, 7, 140), Color{ 170, 150, 130, 255 });
            }
        }

        bool reset = PixelButton({ 235, 448, 220, 46 }, tab == 0 ? Loc("XÓA THỐNG KÊ", "RESET STATS") : Loc("XÓA TIẾN TRÌNH", "RESET PROGRESS"), 13, PB_DANGER);
        bool back = PixelButton({ 505, 448, 220, 46 }, Loc("QUAY LẠI MENU", "BACK TO MENU"), 13, PB_NORMAL);

        GameEndDrawing();

        if (IsKeyPressed(KEY_TAB)) { PlaySfxClick(); tab = (tab + 1) % 3; }
        if (InputPressed(KEY_ESCAPE) || back) { if (!back) PlaySfxClick(); return; }
        if (reset && mouseReady) {
            // Bấm 2 lần trong 3 giây mới xóa, tránh xóa nhầm
            static double armedUntil = 0.0;
            if (GetTime() < armedUntil) {
                if (tab == 1 || tab == 2) AchReset();
                else { ResetStats(); SaveStats(); }
                armedUntil = 0.0;
                ShowToast(Loc("Đã xóa", "Cleared"));
            }
            else {
                armedUntil = GetTime() + 3.0;
                ShowToast(Loc("Bấm lần nữa để xác nhận xóa", "Click again to confirm"));
            }
        }
    }
}
