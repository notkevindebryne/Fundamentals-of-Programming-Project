#include "View.h"
#include "Model.h"
#include "Control.h"
#include "Timer.h"
#include "MusicPlayer.h"
#include "SoundEffect.h"
#include "Settings.h"
#include <cmath>

bool gBotThinking = false;

static string gToastText;
static double gToastUntil = 0.0;
static double gFadeStart = -10.0;

void ShowToast(const char* text) {
    gToastText = text;
    gToastUntil = GetTime() + 2.2;
}

void StartScreenFade() {
    gFadeStart = GetTime();
}

static void DrawOverlays() {
    // Thông báo nhỏ (toast): viên kính trượt xuống, nảy nhẹ
    double now = GetTime();
    if (now < gToastUntil && !gToastText.empty()) {
        float left = (float)(gToastUntil - now);
        float age = 2.2f - left;
        float alpha = (left < 0.35f) ? left / 0.35f : 1.0f;
        float t = fminf(age / 0.4f, 1.0f);
        const float c1 = 1.70158f, c3 = c1 + 1.0f;
        float drop = 1.0f + c3 * powf(t - 1.0f, 3.0f) + c1 * powf(t - 1.0f, 2.0f); // easeOutBack
        int fs = 13;
        int tw = MeasureText(gToastText.c_str(), fs);
        Rectangle box = { (SCREEN_WIDTH - tw) / 2.0f - 22.0f, 14.0f + 30.0f * drop, (float)tw + 44.0f, 38.0f };
        GlassPanel(box, 19.0f, GLASS_DARK, alpha);
        DrawText(gToastText.c_str(), (int)box.x + 22, (int)box.y + 12, fs, Fade(RAYWHITE, alpha));
    }
    // Chuyển màn hình: mờ dần từ tối
    float ft = (float)(now - gFadeStart);
    if (ft >= 0.0f && ft < 0.3f) {
        float k = 1.0f - ft / 0.3f;
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(Color{ 5, 6, 20, 255 }, k * k));
    }
}

// Nút trong trận: Đi lại / Đi tới dưới thẻ trái, Đầu hàng dưới thẻ phải
Rectangle GetGameButtonRect(int index) {
    if (index == 0) return { 14.0f, 378.0f, 208.0f, 52.0f };
    if (index == 1) return { 14.0f, 442.0f, 208.0f, 52.0f };
    return { 738.0f, 378.0f, 208.0f, 52.0f };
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
float gFontScale = 1.95f;   // cỡ chữ lớn hơn
float gFontYOff = 0.68f;    // bù vị trí dọc theo cỡ chữ mới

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

    gameCam.offset = { offX, offY };
    gameCam.target = { 0.0f, 0.0f };
    gameCam.rotation = 0.0f;
    gameCam.zoom = scale;
}

Vector2 GetGameMousePosition() {
    UpdateGameCamera();
    return GetScreenToWorld2D(GetMousePosition(), gameCam);
}

void GameBeginDrawing() {
    UpdateMusicPlayer();
    UpdateGameCamera();
    GlassBeginFrame(gameCam.zoom);
}

void GameEndDrawing() {
    DrawOverlays();
    Rectangle dest = { gameCam.offset.x, gameCam.offset.y, SCREEN_WIDTH * gameCam.zoom, SCREEN_HEIGHT * gameCam.zoom };
    GlassEndFrame(dest);
}

void LoadGameAssets() {
    texBackground = LoadTexture("assets/background.png");
    if (texBackground.id > 0) {
        GenTextureMipmaps(&texBackground);
        SetTextureFilter(texBackground, TEXTURE_FILTER_TRILINEAR);
    }

    texX = LoadTexture("assets/X.png");
    if (texX.id > 0) {
        GenTextureMipmaps(&texX);
        SetTextureFilter(texX, TEXTURE_FILTER_TRILINEAR);
    }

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

    // Font giao diện: Segoe UI Semibold của Windows (có đủ chữ tiếng Việt).
    // Không có thì dùng lại VT323 đi kèm game.
    {
        string chars;
        for (int c = 32; c < 127; c++) chars += (char)c;
        chars += "àáảãạăằắẳẵặâầấẩẫậèéẻẽẹêềếểễệìíỉĩịòóỏõọôồốổỗộơờớởỡợùúủũụưừứửữựỳýỷỹỵđ"
                 "ÀÁẢÃẠĂẰẮẲẴẶÂẦẤẨẪẬÈÉẺẼẸÊỀẾỂỄỆÌÍỈĨỊÒÓỎÕỌÔỒỐỔỖỘƠỜỚỞỠỢÙÚỦŨỤƯỪỨỬỮỰỲÝỶỸỴĐ–—…•·←→↑↓";
        int count = 0;
        int* cps = LoadCodepoints(chars.c_str(), &count);
        const char* sysFont = "C:/Windows/Fonts/seguisb.ttf";
        if (FileExists(sysFont)) fontPixel = LoadFontEx(sysFont, 96, cps, count);
        if (fontPixel.texture.id == 0 || fontPixel.glyphCount <= 1) {
            fontPixel = LoadFontEx("assets/VT323-Regular.ttf", 64, cps, count);
            gFontScale = 2.15f;
            gFontYOff = 0.60f;
        }
        UnloadCodepoints(cps);
        GenTextureMipmaps(&fontPixel.texture);
        SetTextureFilter(fontPixel.texture, TEXTURE_FILTER_TRILINEAR);
    }

    LoadMusicPlayer();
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

            // Làm nổi bật nước đi vừa đánh: ô kính sáng mờ
            float scale = 1.0f;
            if (i == _lastRow && j == _lastCol) {
                GlassFill(destRect, 8.0f, Color{ 255, 255, 255, 34 });
                GlassStroke(destRect, 8.0f, 1.5f, Color{ 255, 214, 10, 200 });

                // Hiệu ứng "bật" khi vừa đặt quân: phóng từ 0 lên hơi quá cỡ rồi về 1
                float t = (float)((GetTime() - _lastPlaceTime) / 0.22);
                if (t >= 0.0f && t < 1.0f) {
                    const float c1 = 1.70158f, c3 = c1 + 1.0f;
                    scale = 1.0f + c3 * powf(t - 1.0f, 3.0f) + c1 * powf(t - 1.0f, 2.0f);
                }
            }
            DrawStone(destRect, _a[i][j].c, 1.0f, scale);
        }
    }
}

// Ảnh nền chủ đề học sinh gốc (giữ đúng tỉ lệ, cắt giữa); kính phía trên sẽ khúc xạ ảnh này
void DrawBackgroundCover(Texture2D tex) {
    if (tex.id <= 0 || tex.width <= 0 || tex.height <= 0) {
        DrawWallpaper();
        return;
    }
    float scale = (float)SCREEN_WIDTH / (float)tex.width;
    if ((float)SCREEN_HEIGHT / (float)tex.height > scale) {
        scale = (float)SCREEN_HEIGHT / (float)tex.height;
    }
    float srcW = (float)SCREEN_WIDTH / scale;
    float srcH = (float)SCREEN_HEIGHT / scale;
    Rectangle sourceBg = { ((float)tex.width - srcW) / 2.0f, ((float)tex.height - srcH) / 2.0f, srcW, srcH };
    Rectangle destBg = { 0.0f, 0.0f, (float)SCREEN_WIDTH, (float)SCREEN_HEIGHT };
    DrawTexturePro(tex, sourceBg, destBg, { 0.0f, 0.0f }, 0.0f, WHITE);
}

// Thẻ người chơi bằng kính: ảnh bo góc, tên, danh hiệu
static void DrawPlayerCard(Rectangle card, const char* label, int charIdx, bool active, Color accent) {
    float lift = GlassSpring(GlassRectId(card, 5), active ? 1.0f : 0.0f, 260.0f, 20.0f);
    GlassPanel(card, 26.0f, GLASS_CLEAR);
    if (lift > 0.01f) {
        GlassStroke(card, 26.0f, 2.0f, Fade(accent, 0.85f * fminf(lift, 1.0f)));
    }

    UIText(label, card.x + card.width * 0.5f, card.y + 13, 12, active ? accent : UI_TEXT2, 1, card.width - 24);

    Rectangle art = { card.x + 20, card.y + 40, card.width - 40, card.width - 40 };
    DrawImageRounded(texChars[charIdx], art, 18.0f);
    GlassStroke(art, 18.0f, 1.2f, Color{ 255, 255, 255, 60 });

    const char* name = GetCharName(charIdx);
    UIText(name, card.x + card.width * 0.5f, art.y + art.height + 10, 19, WHITE, 1, card.width - 24);
    UIText(GetCharTitle(charIdx), card.x + card.width * 0.5f, art.y + art.height + 38, 12, UI_TEXT2, 1, card.width - 24);
}

void drawboard(int psize) {
    DrawBackgroundCover(texBackground);

    // Thời gian tổng ở chính giữa màn hình
    DrawTotalTimeUI(8);

    // Thẻ người chơi 1 (trái) và 2 / Bot (phải)
    Rectangle p1Card = { 14, 34, 208, 330 };
    Rectangle p2Card = { 738, 34, 208, 330 };
    bool isP1Turn = (_turn && _winner == 2);
    bool isP2Turn = (!_turn && _winner == 2);
    DrawPlayerCard(p1Card, Loc("NGƯỜI CHƠI 1 · X", "PLAYER 1 · X"), _player1Char, isP1Turn, UI_PINK);
    DrawPlayerCard(p2Card, (_botDiff >= 0) ? Loc("MÁY (BOT) · O", "BOT (CPU) · O") : Loc("NGƯỜI CHƠI 2 · O", "PLAYER 2 · O"),
                   _player2Char, isP2Turn, UI_CYAN);

    // Thanh đếm giờ dưới thẻ của lượt hiện tại
    if (isP1Turn) {
        DrawTurnTimerBar((int)p1Card.x + 20, (int)p1Card.y + (int)p1Card.height - 40, (int)p1Card.width - 40);
    }
    if (isP2Turn) {
        if (_botDiff >= 0) {
            // Ba chấm nhấp nhô kiểu "đang soạn tin"
            float cx = p2Card.x + p2Card.width * 0.5f;
            float cy = p2Card.y + p2Card.height - 24.0f;
            const char* thinking = Loc("Đang suy nghĩ", "Thinking");
            UIText(thinking, cx, cy - 20, 13, UI_CYAN, 1);
            for (int k = 0; k < 3; k++) {
                float ph = (float)GetTime() * 6.0f - k * 0.9f;
                float a = 0.35f + 0.65f * (0.5f + 0.5f * sinf(ph));
                DrawCircleV({ cx - 12.0f + k * 12.0f, cy + 6.0f - 3.0f * fmaxf(sinf(ph), 0.0f) }, 3.2f, Fade(UI_CYAN, a));
            }
        }
        else {
            DrawTurnTimerBar((int)p2Card.x + 20, (int)p2Card.y + (int)p2Card.height - 40, (int)p2Card.width - 40);
        }
    }

    const int offX = BOARD_OFFSET_X;
    const int offY = BOARD_OFFSET_Y;
    const int cell = CELL_SIZE;

    // Tấm kính bàn cờ (lề trái/trên rộng hơn để ghi tọa độ)
    Rectangle boardPlate = {
        (float)offX - 28.0f,
        (float)offY - 22.0f,
        (float)(psize * cell) + 42.0f,
        (float)(psize * cell) + 36.0f
    };
    GlassPanel(boardPlate, 24.0f, GLASS_DARK);

    // Tọa độ: chữ cái theo cột, số theo hàng
    const Color coordCol = Color{ 240, 240, 248, 150 };
    for (int j = 0; j < psize; j++) {
        char letter[2] = { (char)('A' + j), 0 };
        int w = MeasureText(letter, 9);
        DrawText(letter, offX + j * cell + (cell - w) / 2, offY - 17, 9, coordCol);
    }
    for (int i = 0; i < psize; i++) {
        const char* num = TextFormat("%d", i + 1);
        int w = MeasureText(num, 9);
        DrawText(num, offX - 8 - w, offY + i * cell + (cell - 9) / 2, 9, coordCol);
    }

    // Lưới mảnh, viền ngoài sáng hơn
    for (int i = 0; i <= psize; i++) {
        Color lc = (i == 0 || i == psize) ? Color{ 255, 255, 255, 70 } : Color{ 255, 255, 255, 34 };
        DrawLineEx({ (float)offX, (float)(offY + i * cell) }, { (float)(offX + psize * cell), (float)(offY + i * cell) }, 1.0f, lc);
        DrawLineEx({ (float)(offX + i * cell), (float)offY }, { (float)(offX + i * cell), (float)(offY + psize * cell) }, 1.0f, lc);
    }

    // Con trỏ bàn cờ trượt mượt tới ô đang chọn + quân cờ mờ xem trước
    bool humanTurn = (_winner == 2) && !(_botDiff >= 0 && !_turn);
    if (_X >= 0 && _X < boardsize && _Y >= 0 && _Y < boardsize) {
        float cxp = GlassSpring(0xC0450001u, (float)(offX + _X * cell), 520.0f, 32.0f);
        float cyp = GlassSpring(0xC0450002u, (float)(offY + _Y * cell), 520.0f, 32.0f);
        Rectangle cur = { cxp + 1.5f, cyp + 1.5f, (float)cell - 3.0f, (float)cell - 3.0f };
        Rectangle tgt = { (float)offX + _X * cell + 2.0f, (float)offY + _Y * cell + 2.0f, (float)cell - 4.0f, (float)cell - 4.0f };
        if (humanTurn && _a[_Y][_X].c == 0) {
            DrawStone(tgt, _turn ? 1 : -1, 0.35f, 0.92f);
        }
        GlassFill(cur, 9.0f, Color{ 255, 255, 255, 18 });
        GlassStroke(cur, 9.0f, 1.6f, _turn ? Fade(UI_PINK, 0.9f) : Fade(UI_CYAN, 0.9f));
    }

    redrawchess();

    // 3 nút kính dưới bàn cờ: Đi lại, Đi tới, Đầu hàng
    Vector2 mouse = GetGameMousePosition();
    const char* labels[3] = {
        Loc("Đi lại  (U)", "Undo  (U)"), Loc("Đi tới  (R)", "Redo  (R)"), Loc("Đầu hàng", "Resign")
    };
    int hot = -1;
    for (int b = 0; b < 3; b++) {
        Rectangle r = GetGameButtonRect(b);
        bool h = CheckCollisionPointRec(mouse, r);
        if (h) hot = b;
        GlassButton(r, labels[b], 15, h, (b == 2) ? (h ? GLASS_DANGER : GLASS_CLEAR) : GLASS_CLEAR,
                    (b == 2 && !h) ? Color{ 255, 130, 120, 255 } : UI_TEXT);
    }
    GlassSelection(0xB0A7Du, hot >= 0 ? GetGameButtonRect(hot) : GetGameButtonRect(0), 26.0f, hot >= 0);

    // Ô gợi ý phím tắt dưới thẻ phải
    Rectangle keys = { 738.0f, 442.0f, 208.0f, 52.0f };
    GlassPanel(keys, 26.0f, GLASS_CLEAR);
    UIText(Loc("ESC  Tạm dừng", "ESC  Pause"), keys.x + keys.width * 0.5f, keys.y + 10, 12, UI_TEXT2, 1, keys.width - 24);
    UIText(Loc("Chuột / phím mũi tên để đi", "Mouse / arrows to move"), keys.x + keys.width * 0.5f, keys.y + 29, 10, UI_TEXT2, 1, keys.width - 24);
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

        GameBeginDrawing();
        drawboard(boardsize);

        // 1. Quầng sáng mềm quanh 5 ô thắng, màu theo quân thắng
        Color winCol = (winner == 1) ? UI_PINK : UI_CYAN;
        float pulse = (float)sin(frame * 0.12f) * 3.0f + 4.0f;
        for (auto cell : winCells) {
            float cx = (float)BOARD_OFFSET_X + cell.c * CELL_SIZE + CELL_SIZE * 0.5f;
            float cy = (float)BOARD_OFFSET_Y + cell.r * CELL_SIZE + CELL_SIZE * 0.5f;
            DrawCircleGradient(Vector2{ cx, cy }, (float)CELL_SIZE * 0.75f + pulse, Fade(winCol, 0.40f), Fade(winCol, 0.0f));
            GlassStroke({ (float)BOARD_OFFSET_X + cell.c * CELL_SIZE + 2, (float)BOARD_OFFSET_Y + cell.r * CELL_SIZE + 2, (float)CELL_SIZE - 4, (float)CELL_SIZE - 4 }, 9.0f, 1.8f, Fade(WHITE, 0.8f));
        }

        // 2. Tia sáng nối 5 quân, chạy dần từ đầu tới cuối
        float lt = fminf(frame / 30.0f, 1.0f);
        lt = 1.0f - powf(1.0f - lt, 3.0f);
        Vector2 pCur = { pStart.x + (pEnd.x - pStart.x) * lt, pStart.y + (pEnd.y - pStart.y) * lt };
        DrawLineEx(pStart, pCur, 12.0f, Fade(winCol, 0.25f));
        DrawLineEx(pStart, pCur, 5.0f, Fade(winCol, 0.9f));
        DrawLineEx(pStart, pCur, 2.0f, WHITE);
        DrawCircleV(pStart, 2.5f, WHITE);
        DrawCircleV(pCur, 2.5f, WHITE);

        // 3. Bảng chiến thắng bằng kính: sau 3 giây mới xuất hiện, phóng to có nảy
        if (frame >= 180) {
            float bannerAlpha = (frame < 196) ? ((float)(frame - 180) / 16.0f) : 1.0f;
            float bt = fminf((frame - 180) / 24.0f, 1.0f);
            const float c1 = 1.70158f, c3 = c1 + 1.0f;
            float bs = 0.9f + 0.1f * (1.0f + c3 * powf(bt - 1.0f, 3.0f) + c1 * powf(bt - 1.0f, 2.0f));
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(Color{ 5, 6, 20, 255 }, 0.35f * bannerAlpha));
            Rectangle base = { 250, 140, 452, 252 };
            Rectangle panel = { base.x + base.width * (1 - bs) * 0.5f, base.y + base.height * (1 - bs) * 0.5f, base.width * bs, base.height * bs };
            GlassPanel(panel, 30.0f, GLASS_CLEAR, bannerAlpha);
            GlassStroke(panel, 30.0f, 1.5f, Fade(winCol, 0.7f * bannerAlpha));

            const char* victoryTitle = Loc("Chiến thắng!", "Victory!");
            int victoryTitleSize = FitTextFontSize(victoryTitle, 22, 10, (int)base.width - 32);
            DrawText(victoryTitle, (int)base.x + ((int)base.width - MeasureText(victoryTitle, victoryTitleSize)) / 2, 160, victoryTitleSize, Fade(WHITE, bannerAlpha));

            // Ảnh nhân vật chiến thắng
            Rectangle artBox = { 275, 205, 140, 140 };
            DrawImageRounded(texChars[winCharIdx], artBox, 22.0f, Fade(WHITE, bannerAlpha));
            // Tên vinh danh
            const int detailsX = 435;
            const int detailsWidth = 245;
            int nameSize = FitTextFontSize(winName, 20, 9, detailsWidth);
            const char* charTitle = GetCharTitle(winCharIdx);
            int charTitleSize = FitTextFontSize(charTitle, 14, 9, detailsWidth);
            const char* stoneLabel = (winner == 1 ? Loc("Quân cờ: X", "Stone: X") : Loc("Quân cờ: O", "Stone: O"));
            int stoneSize = FitTextFontSize(stoneLabel, 15, 9, detailsWidth);
            const char* victoryLabel = Loc("Xuất sắc thắng ván!", "Splendid victory!");
            int victoryLabelSize = FitTextFontSize(victoryLabel, 15, 9, detailsWidth);
            DrawText(winName, detailsX, 225, nameSize, Fade(winCol, bannerAlpha));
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
    PlaySfxWin();
    wineffect(winner);
    return winner;
}

// =====================================================================
// HỘP THOẠI (kính, hiện ra có nảy)
// =====================================================================
static void DimScreen(float a = 0.32f) {
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(Color{ 6, 6, 18, 255 }, a));
}

// Tấm kính hộp thoại: phóng nhẹ khi mới hiện. Trả về độ hiện (0..1) cho nội dung
static float DialogPanel(Rectangle panel, double t0) {
    float s = UIPopScale(t0);
    float a = fminf((float)((GetTime() - t0) / 0.18), 1.0f);
    GlassPanel(UIScaleRect(panel, s), 30.0f, GLASS_CLEAR, a);
    return a;
}

bool confirmdialog(const char* vi, const char* en) {
    gTurnPause = true;
    bool mouseReady = false;
    int option = 2; // 1: Có, 2: Không (mặc định an toàn)
    bool result = false;
    double t0 = GetTime();
    while (!WindowShouldClose()) {
        if (!mouseReady && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) mouseReady = true;
        Vector2 mouse = GetGameMousePosition();

        Rectangle panel = { 290, 170, 380, 200 };
        Rectangle btnYes = { 318, 284, 154, 54 };
        Rectangle btnNo  = { 488, 284, 154, 54 };
        if (CheckCollisionPointRec(mouse, btnYes)) option = 1;
        if (CheckCollisionPointRec(mouse, btnNo)) option = 2;

        GameBeginDrawing();
        drawboard(boardsize);
        DimScreen();
        float a = DialogPanel(panel, t0);
        UIText(Loc(vi, en), 480, 208, 17, Fade(WHITE, a), 1, 340);
        UIText(Loc("Đối thủ sẽ được tính thắng ván này", "Your opponent will win this game"), 480, 242, 11, Fade(UI_TEXT2, a), 1, 340);
        GlassButton(btnYes, Loc("Đầu hàng", "Resign"), 15, option == 1, GLASS_DANGER);
        GlassButton(btnNo, Loc("Chơi tiếp", "Keep playing"), 15, option == 2, GLASS_CLEAR);
        GlassSelection(0xD1A10u, option == 1 ? btnYes : btnNo, 27.0f);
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
    int option = 0; // 0: Có, 1: Không, 2: Xem lại
    double t0 = GetTime();
    while (!WindowShouldClose()) {
        if (!mouseReady && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) mouseReady = true;
        Vector2 mouse = GetGameMousePosition();

        Rectangle panel     = { 270, 150, 420, 300 };
        Rectangle btnYes    = { 300, 290, 172, 54 };
        Rectangle btnNo     = { 488, 290, 172, 54 };
        Rectangle btnReplay = { 300, 360, 360, 54 };
        bool hYes = CheckCollisionPointRec(mouse, btnYes);
        bool hNo = CheckCollisionPointRec(mouse, btnNo);
        bool hReplay = CheckCollisionPointRec(mouse, btnReplay);
        if (hYes) option = 0;
        if (hNo) option = 1;
        if (hReplay) option = 2;

        GameBeginDrawing();
        drawboard(boardsize);
        DimScreen();
        float a = DialogPanel(panel, t0);

        const char* winTitle;
        Color winColor;
        if (_winner == 1) { winTitle = Loc("Người chơi 1 thắng!", "Player 1 wins!"); winColor = UI_PINK; }
        else if (_winner == -1) {
            winTitle = (_botDiff >= 0) ? Loc("Máy (Bot) thắng!", "The bot wins!") : Loc("Người chơi 2 thắng!", "Player 2 wins!");
            winColor = UI_CYAN;
        }
        else { winTitle = Loc("Hai bên hòa nhau", "It's a draw"); winColor = WHITE; }

        // Quân cờ của bên thắng ở đầu hộp thoại
        if (_winner == 1 || _winner == -1) DrawStone({ 456, 168, 48, 48 }, _winner, a);
        UIText(winTitle, 480, 222, 22, Fade(winColor, a), 1, 380);
        UIText(Loc("Chơi tiếp ván mới?", "Play another game?"), 480, 258, 13, Fade(UI_TEXT2, a), 1, 380);

        GlassButton(btnYes, Loc("Chơi tiếp  [Y]", "Play  [Y]"), 15, hYes, GLASS_ACCENT);
        GlassButton(btnNo, Loc("Về menu  [N]", "Menu  [N]"), 15, hNo, GLASS_CLEAR);
        GlassButton(btnReplay, Loc("Xem lại trận đấu  [R]", "Watch replay  [R]"), 15, hReplay, GLASS_CLEAR);
        GlassSelection(0xA5C0u, option == 0 ? btnYes : (option == 1 ? btnNo : btnReplay), 27.0f);
        GameEndDrawing();

        if (IsKeyPressed(KEY_Y)) return 'Y';
        if (IsKeyPressed(KEY_N) || IsKeyPressed(KEY_ESCAPE)) return 'N';
        if (IsKeyPressed(KEY_R)) return 'R';
        if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) option = (option == 1) ? 0 : option;
        if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) option = (option == 0) ? 1 : option;
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) option = 2;
        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) option = (option == 2) ? 0 : option;
        if (IsKeyPressed(KEY_ENTER)) return option == 0 ? 'Y' : (option == 1 ? 'N' : 'R');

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
    double t0 = GetTime();
    while (!WindowShouldClose()) {
        Vector2 mouse = GetGameMousePosition();
        Rectangle panel       = { 300, 140, 360, 270 };
        Rectangle btnContinue = { 335, 222, 290, 56 };
        Rectangle btnExit     = { 335, 292, 290, 56 };
        if (CheckCollisionPointRec(mouse, btnContinue)) option = 1;
        if (CheckCollisionPointRec(mouse, btnExit)) option = 2;

        GameBeginDrawing();
        drawboard(boardsize);
        DimScreen();
        float a = DialogPanel(panel, t0);
        UIText(Loc("Tạm dừng", "Paused"), 480, 170, 24, Fade(WHITE, a), 1);
        GlassButton(btnContinue, Loc("Tiếp tục", "Continue"), 16, option == 1, GLASS_ACCENT);
        GlassButton(btnExit, Loc("Thoát ván", "Quit game"), 16, option == 2, GLASS_CLEAR);
        GlassSelection(0xA0E5u, option == 1 ? btnContinue : btnExit, 28.0f);
        UIText(Loc("ESC để chơi tiếp", "ESC to resume"), 480, 368, 11, Fade(UI_TEXT2, a), 1);
        GameEndDrawing();

        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) option = 1;
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) option = 2;
        if (IsKeyPressed(KEY_ENTER)) { PlaySfxClick(); gTurnPause = false; return option; }
        if (IsKeyPressed(KEY_ESCAPE)) { PlaySfxClick(); gTurnPause = false; return 1; }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (CheckCollisionPointRec(mouse, btnContinue)) { PlaySfxClick(); gTurnPause = false; return 1; }
            if (CheckCollisionPointRec(mouse, btnExit)) { PlaySfxClick(); gTurnPause = false; return 2; }
        }
    }
    gTurnPause = false;
    return 1;
}

void exitconfirmscreen() {
    gTurnPause = true;
    int option = 1;
    double t0 = GetTime();
    while (!WindowShouldClose()) {
        Vector2 mouse = GetGameMousePosition();
        Rectangle panel       = { 290, 130, 380, 290 };
        Rectangle btnSave     = { 325, 250, 310, 56 };
        Rectangle btnDontSave = { 325, 320, 310, 56 };
        if (CheckCollisionPointRec(mouse, btnSave)) option = 1;
        if (CheckCollisionPointRec(mouse, btnDontSave)) option = 2;

        GameBeginDrawing();
        drawboard(boardsize);
        DimScreen();
        float a = DialogPanel(panel, t0);
        UIText(Loc("Lưu ván đấu?", "Save this game?"), 480, 162, 22, Fade(WHITE, a), 1);
        UIText(Loc("Ván đang chơi sẽ mất nếu không lưu", "Unsaved progress will be lost"), 480, 204, 12, Fade(UI_TEXT2, a), 1, 340);
        GlassButton(btnSave, Loc("Lưu ván đấu", "Save game"), 16, option == 1, GLASS_ACCENT);
        GlassButton(btnDontSave, Loc("Không lưu", "Don't save"), 16, option == 2, GLASS_CLEAR);
        GlassSelection(0xE817u, option == 1 ? btnSave : btnDontSave, 28.0f);
        GameEndDrawing();

        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) option = 1;
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) option = 2;
        if (IsKeyPressed(KEY_ESCAPE)) { PlaySfxClick(); gTurnPause = false; return; }

        bool doSave = false, doExit = false;
        if (IsKeyPressed(KEY_ENTER)) {
            PlaySfxClick();
            if (option == 1) doSave = true; else doExit = true;
        }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (CheckCollisionPointRec(mouse, btnSave)) { PlaySfxClick(); doSave = true; }
            if (CheckCollisionPointRec(mouse, btnDontSave)) { PlaySfxClick(); doExit = true; }
        }
        if (doSave) {
            bool saved = OpenSaveGameDialog();
            gTurnPause = false;
            if (saved) return;
            gTurnPause = true;
            t0 = GetTime();
            continue;
        }
        if (doExit) { gTurnPause = false; return; }
    }
    gTurnPause = false;
}

// =====================================================================
// BIỂU TƯỢNG VẼ BẰNG HÌNH HỌC (không dùng ảnh)
// =====================================================================
static void DrawIcon(int kind, Vector2 c, float s, Color col) {
    switch (kind) {
    case 1: { // Tải game: tài liệu + mũi tên xuống
        DrawLineEx({ c.x, c.y - s * 0.55f }, { c.x, c.y + s * 0.25f }, s * 0.14f, col);
        DrawTriangle({ c.x - s * 0.32f, c.y }, { c.x, c.y + s * 0.38f }, { c.x + s * 0.32f, c.y }, col);
        DrawLineEx({ c.x - s * 0.5f, c.y + s * 0.55f }, { c.x + s * 0.5f, c.y + s * 0.55f }, s * 0.12f, col);
        break;
    }
    case 2: { // Cài đặt: bánh răng
        for (int k = 0; k < 8; k++) {
            float ang = k * PI / 4.0f;
            Vector2 p = { c.x + cosf(ang) * s * 0.48f, c.y + sinf(ang) * s * 0.48f };
            DrawCircleV(p, s * 0.12f, col);
        }
        DrawRing(c, s * 0.16f, s * 0.42f, 0, 360, 32, col);
        break;
    }
    case 3: { // Âm nhạc: nốt nhạc
        DrawCircleV({ c.x - s * 0.18f, c.y + s * 0.36f }, s * 0.2f, col);
        DrawLineEx({ c.x, c.y + s * 0.36f }, { c.x, c.y - s * 0.55f }, s * 0.11f, col);
        DrawLineEx({ c.x, c.y - s * 0.52f }, { c.x + s * 0.38f, c.y - s * 0.32f }, s * 0.14f, col);
        break;
    }
    case 4: { // Thống kê: cột
        float bw = s * 0.22f;
        float hs[3] = { 0.45f, 0.8f, 1.1f };
        for (int k = 0; k < 3; k++) {
            Rectangle b = { c.x - s * 0.5f + k * (bw + s * 0.17f), c.y + s * 0.55f - s * hs[k], bw, s * hs[k] };
            GlassFill(b, bw * 0.4f, col);
        }
        break;
    }
    case 5: { // Thông tin: chữ i trong vòng tròn
        DrawRing(c, s * 0.46f, s * 0.56f, 0, 360, 40, col);
        DrawCircleV({ c.x, c.y - s * 0.24f }, s * 0.08f, col);
        DrawLineEx({ c.x, c.y - s * 0.06f }, { c.x, c.y + s * 0.3f }, s * 0.12f, col);
        break;
    }
    case 6: { // Thoát: nút nguồn
        DrawRing(c, s * 0.38f, s * 0.5f, 210, 510, 40, col);
        DrawLineEx({ c.x, c.y - s * 0.6f }, { c.x, c.y - s * 0.05f }, s * 0.12f, col);
        break;
    }
    }
}

// =====================================================================
// MENU CHÍNH: nút lớn "Chơi mới" + lưới 6 ô
// =====================================================================
static const int TOTAL_MAIN_OPTIONS = 7;
static int gMenuOption = 0;

Rectangle GetMainButtonRect(int index) {
    if (index == 0) return { 330.0f, 150.0f, 300.0f, 64.0f };
    int k = index - 1;
    const float w = 196.0f, h = 92.0f, gap = 16.0f;
    float startX = ((float)SCREEN_WIDTH - (3 * w + 2 * gap)) / 2.0f;
    return { startX + (k % 3) * (w + gap), 238.0f + (k / 3) * (h + gap), w, h };
}

void drawmainscreen() {
    DrawBackgroundCover(texMainBackground);

    const char* title = "Caro";
    UIText(title, 480, 30, 46, WHITE, 1);
    const char* sub = Loc("Cờ caro · Liquid Glass", "Gomoku · Liquid Glass");
    int sw = MeasureText(sub, 11);
    GlassPanel({ (SCREEN_WIDTH - sw) / 2.0f - 16.0f, 100.0f, (float)sw + 32.0f, 28.0f }, 14.0f, GLASS_CLEAR);
    UIText(sub, 480, 108, 11, WHITE, 1);

    const char* labelsVI[TOTAL_MAIN_OPTIONS] = { "Chơi mới", "Tải game", "Cài đặt", "Âm nhạc", "Thống kê", "Thông tin", "Thoát" };
    const char* labelsEN[TOTAL_MAIN_OPTIONS] = { "New Game", "Load Game", "Settings", "Music", "Statistics", "Credits", "Exit" };

    Vector2 mouse = GetGameMousePosition();
    for (int i = 0; i < TOTAL_MAIN_OPTIONS; i++) {
        Rectangle r = GetMainButtonRect(i);
        bool hovered = CheckCollisionPointRec(mouse, r);
        const char* label = (_lang == LANG_VI) ? labelsVI[i] : labelsEN[i];
        if (i == 0) {
            GlassButton(r, label, 20, hovered, GLASS_ACCENT);
            continue;
        }
        // Ô kính lớn: biểu tượng + chữ, phóng nhẹ khi rê chuột
        bool down = hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
        float s = GlassSpring(GlassRectId(r, 77), hovered ? (down ? 0.96f : 1.05f) : 1.0f);
        Rectangle q = UIScaleRect(r, s);
        GlassPanel(q, 26.0f, hovered ? GLASS_LIGHT : GLASS_CLEAR);
        Color ic = (i == 6) ? Color{ 255, 130, 120, 255 } : WHITE;
        DrawIcon(i, { q.x + q.width * 0.5f, q.y + 34.0f * s }, 26.0f * s, ic);
        UIText(label, q.x + q.width * 0.5f, q.y + 60.0f * s, 14, ic, 1, q.width - 20);
    }
    GlassSelection(0x3E7Au, GetMainButtonRect(gMenuOption), gMenuOption == 0 ? 32.0f : 26.0f);
    const char* hint = Loc("Phím mũi tên để chọn · Enter để mở", "Arrow keys to move · Enter to open");
    float hw = (float)MeasureText(hint, 11);
    GlassPanel({ 480.0f - hw * 0.5f - 18.0f, 462.0f, hw + 36.0f, 28.0f }, 14.0f, GLASS_CLEAR);
    UIText(hint, 480, 470, 11, WHITE, 1);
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
            if (IsKeyPressed(KEY_ESCAPE)) CloseMusicPlayer();
            continue;
        }

        Vector2 mouse = GetGameMousePosition();
        for (int i = 0; i < TOTAL_MAIN_OPTIONS; i++) {
            if (CheckCollisionPointRec(mouse, GetMainButtonRect(i))) option = i;
        }
        gMenuOption = option;

        GameBeginDrawing();
        drawmainscreen();
        GameEndDrawing();

        // Điều hướng: hàng trên là "Chơi mới", lưới 3x2 bên dưới
        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
            if (option == 0) option = 5;
            else if (option <= 3) option = 0;
            else option -= 3;
        }
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
            if (option == 0) option = 2;
            else if (option <= 3) option += 3;
            else option = 0;
        }
        if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) option = (option == 0) ? TOTAL_MAIN_OPTIONS - 1 : option - 1;
        if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) option = (option == TOTAL_MAIN_OPTIONS - 1) ? 0 : option + 1;
        gMenuOption = option;

        if (IsKeyPressed(KEY_ENTER) || (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, GetMainButtonRect(option)))) {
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

// Thẻ lựa chọn lớn (chế độ chơi, độ khó)
static void ChoiceCard(Rectangle r, bool hovered, bool selected, GlassTone tone) {
    bool down = hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    float s = GlassSpring(GlassRectId(r, 78), hovered ? (down ? 0.97f : 1.04f) : 1.0f);
    GlassPanel(UIScaleRect(r, s), 30.0f, selected ? tone : GLASS_CLEAR);
}

static void BackButton(Rectangle r, bool hovered) {
    GlassButton(r, Loc("Quay lại", "Back"), 15, hovered, GLASS_CLEAR);
}

void newgamescreen() {
    int option = 0;
    bool mouseReady = false;
    while (!WindowShouldClose()) {
        if (!mouseReady && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) mouseReady = true;
        Vector2 mouse = GetGameMousePosition();
        Rectangle cards[2] = { { 160, 116, 300, 270 }, { 500, 116, 300, 270 } };
        Rectangle btnBack = { 390, 420, 180, 52 };
        for (int i = 0; i < 2; i++) if (CheckCollisionPointRec(mouse, cards[i])) option = i;
        bool hBack = CheckCollisionPointRec(mouse, btnBack);

        GameBeginDrawing();
        DrawBackgroundCover(texMainBackground);
        UIText(Loc("Chọn chế độ chơi", "Choose a mode"), 480, 40, 28, WHITE, 1);

        const char* names[2] = { Loc("Chơi với bạn", "Play with a friend"), Loc("Chơi với máy", "Play with the bot") };
        const char* desc1[2] = { Loc("Hai người chơi", "Two players"), Loc("Ba mức độ khó", "Three difficulty levels") };
        const char* desc2[2] = { Loc("trên cùng một máy", "on one computer"), Loc("Dễ · Trung bình · Khó", "Easy · Medium · Hard") };
        for (int i = 0; i < 2; i++) {
            Rectangle r = cards[i];
            bool h = CheckCollisionPointRec(mouse, r);
            ChoiceCard(r, h, option == i, GLASS_DARK);
            float cx = r.x + r.width * 0.5f;
            // Hình minh họa: hai quân X và O / quân X và chip "CPU"
            DrawStone({ cx - 74, r.y + 34, 64, 64 }, 1);
            if (i == 0) {
                DrawStone({ cx + 10, r.y + 34, 64, 64 }, -1);
            } else {
                Rectangle chip = { cx + 14, r.y + 46, 60, 40 };
                GlassFill(chip, 12.0f, Color{ 100, 210, 255, 60 });
                GlassStroke(chip, 12.0f, 2.0f, UI_CYAN);
                UIText("CPU", chip.x + chip.width * 0.5f, chip.y + 13, 13, UI_CYAN, 1);
            }
            UIText(names[i], cx, r.y + 128, 20, WHITE, 1, r.width - 30);
            UIText(desc1[i], cx, r.y + 176, 13, Color{ 255, 255, 255, 225 }, 1, r.width - 30);
            UIText(desc2[i], cx, r.y + 200, 13, Color{ 255, 255, 255, 225 }, 1, r.width - 30);
        }
        GlassSelection(0x4E61u, cards[option], 30.0f);
        BackButton(btnBack, hBack);
        GameEndDrawing();

        if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A) || IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) option = 0;
        if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) option = 1;
        if (IsKeyPressed(KEY_ESCAPE)) { PlaySfxClick(); return; }

        bool go = IsKeyPressed(KEY_ENTER);
        if (mouseReady && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (hBack) { PlaySfxClick(); return; }
            for (int i = 0; i < 2; i++) if (CheckCollisionPointRec(mouse, cards[i])) { option = i; go = true; }
        }
        if (go) {
            PlaySfxClick();
            if (option == 0) {
                if (characterselectscreen(false) == 1) { PvP(); return; }
                mouseReady = false;
            } else {
                PvBscreen();
                return;
            }
        }
    }
}

void PvBscreen() {
    int option = (_botDiff >= 0 && _botDiff <= 2) ? _botDiff : 1;
    bool mouseReady = false;
    while (!WindowShouldClose()) {
        if (!mouseReady && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) mouseReady = true;
        Vector2 mouse = GetGameMousePosition();
        Rectangle cards[3] = { { 100, 116, 240, 270 }, { 360, 116, 240, 270 }, { 620, 116, 240, 270 } };
        Rectangle btnBack = { 390, 420, 180, 52 };
        for (int i = 0; i < 3; i++) if (CheckCollisionPointRec(mouse, cards[i])) option = i;
        bool hBack = CheckCollisionPointRec(mouse, btnBack);

        GameBeginDrawing();
        DrawBackgroundCover(texMainBackground);
        UIText(Loc("Độ khó của máy", "Bot difficulty"), 480, 40, 28, WHITE, 1);

        const char* names[3] = { Loc("Dễ", "Easy"), Loc("Trung bình", "Medium"), Loc("Khó", "Hard") };
        const char* d1[3] = { Loc("Đi khá ngẫu nhiên", "Plays loosely"), Loc("Biết chặn và tấn công", "Blocks and attacks"), Loc("Tính trước nhiều nước", "Thinks many moves ahead") };
        const char* d2[3] = { Loc("hợp để làm quen", "good for learning"), Loc("đối thủ vừa sức", "a fair opponent"), Loc("rất khó thắng", "very hard to beat") };
        Color dotCol[3] = { UI_GREEN, UI_ORANGE, UI_RED };
        for (int i = 0; i < 3; i++) {
            Rectangle r = cards[i];
            bool h = CheckCollisionPointRec(mouse, r);
            ChoiceCard(r, h, option == i, GLASS_DARK);
            float cx = r.x + r.width * 0.5f;
            for (int k = 0; k < 3; k++) {
                Vector2 p = { cx - 30.0f + k * 30.0f, r.y + 62.0f };
                if (k <= i) {
                    DrawCircleV(p, 15.0f, Fade(dotCol[i], 0.25f));
                    DrawCircleV(p, 10.0f, dotCol[i]);
                } else {
                    DrawRing(p, 8.5f, 10.0f, 0, 360, 32, Color{ 255, 255, 255, 90 });
                }
            }
            UIText(names[i], cx, r.y + 112, 22, WHITE, 1, r.width - 24);
            UIText(d1[i], cx, r.y + 170, 13, Color{ 255, 255, 255, 225 }, 1, r.width - 24);
            UIText(d2[i], cx, r.y + 194, 13, Color{ 255, 255, 255, 225 }, 1, r.width - 24);
        }
        GlassSelection(0x9B0Du, cards[option], 30.0f);
        BackButton(btnBack, hBack);
        GameEndDrawing();

        if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A) || IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) option = (option == 0) ? 2 : option - 1;
        if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) option = (option == 2) ? 0 : option + 1;
        if (IsKeyPressed(KEY_ESCAPE)) { PlaySfxClick(); return; }

        bool go = IsKeyPressed(KEY_ENTER);
        if (mouseReady && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (hBack) { PlaySfxClick(); return; }
            for (int i = 0; i < 3; i++) if (CheckCollisionPointRec(mouse, cards[i])) { option = i; go = true; }
        }
        if (go) {
            PlaySfxClick();
            _botDiff = option;
            if (characterselectscreen(true) == 1) { PvB(option); return; }
            mouseReady = false;
        }
    }
}

void loadgamescreen() {
    OpenLoadGameScreen();
}

// =====================================================================
// THÔNG TIN (nội dung dài -> có thanh cuộn)
// =====================================================================
void creditscreen() {
    struct Line { const char* vi; const char* en; int size; Color col; float gap; };
    const Line lines[] = {
        { "Đồ án: Caro (Gomoku)", "Project: Caro (Gomoku)", 18, WHITE, 34 },
        { "Môn học: Fundamentals of Programming", "Course: Fundamentals of Programming", 13, UI_TEXT2, 28 },
        { "Ngôn ngữ: C++20 / Visual Studio", "Language: C++20 / Visual Studio", 13, UI_TEXT2, 28 },
        { "Đồ họa: Raylib 6.0 + shader kính lỏng", "Graphics: Raylib 6.0 + liquid glass shader", 13, UI_TEXT2, 40 },
        { "Tính năng", "Features", 16, UI_CYAN, 32 },
        { "•  Chơi 2 người hoặc đấu máy (3 mức độ)", "•  Two players or versus the bot (3 levels)", 13, WHITE, 28 },
        { "•  Bot suy nghĩ ở luồng riêng, không giật hình", "•  Bot thinks on its own thread, no stutter", 13, WHITE, 28 },
        { "•  Chọn nhân vật, nhạc nền", "•  Character select, background music", 13, WHITE, 28 },
        { "•  Lưu / tải ván, xem lại trận đấu", "•  Save / load games, match replay", 13, WHITE, 28 },
        { "•  Đi lại, đi tới, giới hạn thời gian lượt", "•  Undo, redo, turn timer", 13, WHITE, 28 },
        { "•  Thống kê thắng / thua theo chế độ", "•  Win / loss statistics per mode", 13, WHITE, 40 },
        { "Giao diện", "Interface", 16, UI_CYAN, 32 },
        { "•  Kính lỏng: làm mờ, khúc xạ ở mép, viền sáng", "•  Liquid glass: blur, edge refraction, rim light", 13, WHITE, 28 },
        { "•  Chuyển động lò xo khi rê chuột và bấm", "•  Spring animation on hover and press", 13, WHITE, 28 },
        { "•  Font chữ: Segoe UI (Windows)", "•  Font: Segoe UI (Windows)", 13, WHITE, 28 },
        { "•  Ảnh nền và nhân vật: chủ đề học đường", "•  Backgrounds and characters: school theme", 13, WHITE, 28 },
    };
    const int N = (int)(sizeof(lines) / sizeof(lines[0]));
    float contentH = 16.0f;
    for (int i = 0; i < N; i++) contentH += lines[i].gap;

    bool mouseReady = false;
    double t0 = GetTime();
    while (!WindowShouldClose()) {
        if (!mouseReady && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) mouseReady = true;
        Vector2 mouse = GetGameMousePosition();
        Rectangle panel = { 190, 24, 580, 492 };
        Rectangle view = { 214, 86, 532, 326 };
        Rectangle btnBack = { 390, 438, 180, 52 };
        bool hBack = CheckCollisionPointRec(mouse, btnBack);

        GameBeginDrawing();
        DrawBackgroundCover(texMainBackground);
        GlassPanel(UIScaleRect(panel, UIPopScale(t0)), 32.0f, GLASS_CLEAR);
        UIText(Loc("Thông tin", "Credits"), 480, 40, 26, WHITE, 1);
        GlassPanel(view, 22.0f, GLASS_DARK);

        float off = GlassScrollBegin(0xC4ED175u, view, contentH);
        float y = view.y + 16.0f - off;
        for (int i = 0; i < N; i++) {
            UIText(Loc(lines[i].vi, lines[i].en), view.x + 24, y, lines[i].size, lines[i].col, 0, view.width - 60);
            y += lines[i].gap;
        }
        GlassScrollEnd(0xC4ED175u, view, contentH);

        BackButton(btnBack, hBack);
        GameEndDrawing();

        if (IsKeyPressed(KEY_ESCAPE)) { PlaySfxClick(); return; }
        if (IsKeyPressed(KEY_DOWN)) GlassScrollTo(0xC4ED175u, 1e6f);
        if (IsKeyPressed(KEY_UP)) GlassScrollTo(0xC4ED175u, 0.0f);
        if (mouseReady && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hBack) { PlaySfxClick(); return; }
    }
}

// =====================================================================
// CÀI ĐẶT: hàng kính + công tắc kiểu iOS
// =====================================================================
void settingscreen() {
    bool mouseReady = false;
    int option = 0;
    double t0 = GetTime();
    while (!WindowShouldClose()) {
        if (!mouseReady && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) mouseReady = true;
        Vector2 mouse = GetGameMousePosition();

        Rectangle panel = { 220, 24, 520, 492 };
        Rectangle rows[4];
        for (int i = 0; i < 4; i++) rows[i] = { 252, 96.0f + i * 76.0f, 456, 64 };
        Rectangle btnBack = { 390, 436, 180, 52 };
        bool hRow[4];
        for (int i = 0; i < 4; i++) {
            hRow[i] = CheckCollisionPointRec(mouse, rows[i]);
            if (hRow[i]) option = i;
        }
        bool hBack = CheckCollisionPointRec(mouse, btnBack);
        if (hBack) option = 4;

        GameBeginDrawing();
        DrawBackgroundCover(texMainBackground);
        GlassPanel(UIScaleRect(panel, UIPopScale(t0)), 32.0f, GLASS_CLEAR);
        UIText(Loc("Cài đặt", "Settings"), 480, 40, 26, WHITE, 1);

        const char* names[4] = { Loc("Ngôn ngữ", "Language"), Loc("Âm thanh", "Sound"),
                                 Loc("Luật chặn 2 đầu", "Block both ends rule"), Loc("Toàn màn hình", "Fullscreen") };
        const char* subs[4] = { Loc("Tiếng Việt hoặc tiếng Anh", "Vietnamese or English"), Loc("Nhạc và hiệu ứng âm thanh", "Music and sound effects"),
                                Loc("5 quân bị chặn 2 đầu không tính thắng", "Five blocked at both ends doesn't win"), Loc("Không viền, phủ kín màn hình", "Borderless, fills the screen") };
        bool vals[4] = { _lang == LANG_EN, _sound, _block2ends, _fullscreen };
        for (int i = 0; i < 4; i++) {
            Rectangle r = rows[i];
            GlassPanel(r, 22.0f, hRow[i] ? GLASS_LIGHT : GLASS_DARK);
            UIText(names[i], r.x + 22, r.y + 12, 15, WHITE, 0, 270);
            UIText(subs[i], r.x + 22, r.y + 38, 10, UI_TEXT2, 0, 290);
            if (i == 0) {
                // Nút phân đoạn VI | EN với khối chọn trượt
                Rectangle seg = { r.x + r.width - 136, r.y + 15, 118, 34 };
                GlassFill(seg, 17.0f, Color{ 255, 255, 255, 36 });
                float k = GlassSpring(0x5E6Au, vals[0] ? 1.0f : 0.0f, 300.0f, 26.0f);
                Rectangle knob = { seg.x + 3 + k * 56.0f, seg.y + 3, 56, 28 };
                GlassFill(knob, 14.0f, Color{ 255, 255, 255, 230 });
                UIText("VI", seg.x + 31, seg.y + 11, 12, vals[0] ? WHITE : UI_BLUE, 1);
                UIText("EN", seg.x + 87, seg.y + 11, 12, vals[0] ? UI_BLUE : WHITE, 1);
            } else {
                UISwitch({ r.x + r.width - 82, r.y + 16, 62, 32 }, vals[i], 0x5A170u + i);
            }
        }
        GlassSelection(0x5E77u, option < 4 ? rows[option] : btnBack, option < 4 ? 22.0f : 26.0f);
        BackButton(btnBack, hBack);
        GameEndDrawing();

        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) option = (option == 0) ? 4 : option - 1;
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) option = (option == 4) ? 0 : option + 1;
        if (IsKeyPressed(KEY_ESCAPE)) { PlaySfxClick(); SaveSettings(); return; }

        int act = -1;
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) act = option;
        if (mouseReady && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            for (int i = 0; i < 4; i++) if (hRow[i]) act = i;
            if (hBack) act = 4;
        }
        if (act >= 0) {
            PlaySfxClick();
            switch (act) {
            case 0: ToggleLanguage(); break;
            case 1: _sound = !_sound; break;
            case 2: _block2ends = !_block2ends; break;
            case 3: ToggleGameFullscreen(); break;
            case 4: SaveSettings(); return;
            }
            SaveSettings();
        }
    }
}

// =====================================================================
// THỐNG KÊ: bảng kính + danh sách nhân vật có thanh cuộn
// =====================================================================
void statsscreen() {
    bool mouseReady = false;
    double t0 = GetTime();
    while (!WindowShouldClose()) {
        if (!mouseReady && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) mouseReady = true;
        Vector2 mouse = GetGameMousePosition();

        Rectangle panel = { 120, 16, 720, 508 };
        Rectangle table = { 150, 78, 660, 200 };
        Rectangle view = { 150, 318, 660, 112 };
        Rectangle btnReset = { 250, 448, 220, 52 };
        Rectangle btnBack = { 490, 448, 220, 52 };
        bool hReset = CheckCollisionPointRec(mouse, btnReset);
        bool hBack = CheckCollisionPointRec(mouse, btnBack);

        GameBeginDrawing();
        DrawBackgroundCover(texMainBackground);
        GlassPanel(UIScaleRect(panel, UIPopScale(t0)), 32.0f, GLASS_CLEAR);
        UIText(Loc("Thống kê", "Statistics"), 480, 30, 26, WHITE, 1);

        GlassPanel(table, 22.0f, GLASS_DARK);
        const float colX[5] = { 176, 410, 490, 570, 650 };
        float y = 94;
        UIText(Loc("Chế độ", "Mode"), colX[0], y, 11, UI_TEXT2);
        UIText(Loc("Thắng", "Win"), colX[1], y, 11, UI_TEXT2, 1);
        UIText(Loc("Thua", "Loss"), colX[2], y, 11, UI_TEXT2, 1);
        UIText(Loc("Hòa", "Draw"), colX[3], y, 11, UI_TEXT2, 1);
        UIText(Loc("Tỉ lệ thắng", "Win rate"), colX[4] + 66, y, 11, UI_TEXT2, 1);
        DrawLineEx({ 170, y + 24 }, { 790, y + 24 }, 1.0f, Color{ 255, 255, 255, 40 });

        auto row = [&](const char* name, int w, int l, int d, float yy) {
            int total = w + l + d;
            UIText(name, colX[0], yy, 14, WHITE, 0, 230);
            UIText(TextFormat("%d", w), colX[1], yy, 14, UI_GREEN, 1);
            UIText(TextFormat("%d", l), colX[2], yy, 14, Color{ 255, 120, 110, 255 }, 1);
            UIText(TextFormat("%d", d), colX[3], yy, 14, UI_TEXT2, 1);
            float rate = total > 0 ? (float)w / (float)total : 0.0f;
            Rectangle bar = { colX[4] - 10, yy + 8, 100, 8 };
            // nhãn % đặt ngay sau thanh, vẫn nằm trong bảng
            GlassFill(bar, 4.0f, Color{ 255, 255, 255, 36 });
            if (rate > 0.0f) GlassFill({ bar.x, bar.y, bar.width * rate, bar.height }, 4.0f, UI_GREEN);
            UIText(total > 0 ? TextFormat("%d%%", w * 100 / total) : "-", bar.x + bar.width + 26, yy, 12, WHITE, 1);
        };
        row(Loc("Máy · Dễ", "Bot · Easy"), gStats.pvb[0][0], gStats.pvb[0][1], gStats.pvb[0][2], 130);
        row(Loc("Máy · Trung bình", "Bot · Medium"), gStats.pvb[1][0], gStats.pvb[1][1], gStats.pvb[1][2], 166);
        row(Loc("Máy · Khó", "Bot · Hard"), gStats.pvb[2][0], gStats.pvb[2][1], gStats.pvb[2][2], 202);
        row(Loc("2 người (X thắng)", "PvP (X wins)"), gStats.pvp[0], gStats.pvp[1], gStats.pvp[2], 238);

        UIText(Loc("Thắng theo nhân vật", "Wins by character"), 160, 292, 13, UI_CYAN);
        GlassPanel(view, 22.0f, GLASS_DARK);
        int best = 0;
        for (int i = 1; i < TOTAL_CHARS; i++) if (gStats.charWins[i] > gStats.charWins[best]) best = i;
        const float rowH = 52.0f;
        float contentH = 8.0f + ((TOTAL_CHARS + 1) / 2) * rowH;
        float off = GlassScrollBegin(0x57A75u, view, contentH);
        for (int i = 0; i < TOTAL_CHARS; i++) {
            float cx = view.x + 14 + (i % 2) * 318.0f;
            float cy = view.y + 8 + (i / 2) * rowH - off;
            Rectangle chip = { cx, cy, 304, rowH - 8 };
            bool top = gStats.charWins[i] > 0 && i == best;
            GlassFill(chip, 14.0f, top ? Color{ 255, 214, 10, 50 } : Color{ 255, 255, 255, 22 });
            DrawImageRounded(texCharAvas[i], { chip.x + 6, chip.y + 5, 34, 34 }, 10.0f);
            UIText(GetCharName(i), chip.x + 52, chip.y + 12, 13, WHITE, 0, 170);
            UIText(TextFormat(Loc("%d thắng", "%d wins"), gStats.charWins[i]), chip.x + chip.width - 16, chip.y + 12, 13, top ? UI_YELLOW : UI_TEXT2, 2);
        }
        GlassScrollEnd(0x57A75u, view, contentH);

        GlassButton(btnReset, Loc("Xóa thống kê", "Reset stats"), 15, hReset, hReset ? GLASS_DANGER : GLASS_CLEAR,
                    hReset ? WHITE : Color{ 255, 130, 120, 255 });
        BackButton(btnBack, hBack);
        GameEndDrawing();

        if (IsKeyPressed(KEY_ESCAPE)) { PlaySfxClick(); return; }
        if (mouseReady && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (hBack) { PlaySfxClick(); return; }
            if (hReset) {
                PlaySfxClick();
                // Bấm 2 lần trong 3 giây mới xóa, tránh xóa nhầm
                static double armedUntil = 0.0;
                if (GetTime() < armedUntil) {
                    ResetStats();
                    SaveStats();
                    armedUntil = 0.0;
                    ShowToast(Loc("Đã xóa thống kê", "Statistics cleared"));
                } else {
                    armedUntil = GetTime() + 3.0;
                    ShowToast(Loc("Bấm lần nữa để xác nhận xóa", "Click again to confirm"));
                }
            }
        }
    }
}
