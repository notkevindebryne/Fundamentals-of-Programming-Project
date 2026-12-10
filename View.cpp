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
    // Mờ dần khi vào màn hình mới
    float ft = (float)(now - gFadeStart);
    if (ft >= 0.0f && ft < 0.25f) {
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 1.0f - ft / 0.25f));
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
    BeginDrawing();
    ClearBackground(BLACK);
    BeginMode2D(gameCam);
}

void GameEndDrawing() {
    DrawOverlays();
    EndMode2D();
    EndDrawing();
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

    // Nạp font VT323 kèm đầy đủ chữ cái tiếng Việt có dấu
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
            // Dự phòng nếu thiếu file font mới
            fontPixel = LoadFontEx("assets/PressStart2P-Regular.ttf", 16, 0, 0);
        }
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
        DrawRectangleLinesEx(cur, 2.0f, Fade(_turn ? Color{ 200, 60, 40, 255 } : Color{ 40, 110, 190, 255 }, 0.85f));
    }

    redrawchess();

    // 3 nút dưới bàn cờ: Đi lại, Đi tới, Đầu hàng
    Vector2 mouse = GetGameMousePosition();
    const char* labels[3] = {
        Loc("ĐI LẠI", "UNDO"), Loc("ĐI TỚI", "REDO"), Loc("ĐẦU HÀNG", "RESIGN")
    };
    for (int b = 0; b < 3; b++) {
        Rectangle r = GetGameButtonRect(b);
        bool h = CheckCollisionPointRec(mouse, r);
        bool danger = (b == 2);
        Color fill = danger ? (h ? Color{ 200, 45, 35, 255 } : Color{ 95, 30, 25, 255 })
                            : (h ? Color{ 220, 110, 45, 255 } : Color{ 85, 60, 48, 255 });
        Color border = danger ? Color{ 230, 120, 100, 255 } : Color{ 211, 176, 131, 255 };
        Color text = h ? WHITE : (danger ? Color{ 255, 200, 200, 255 } : GOLD);
        DrawRectangleRounded(r, 0.2f, 4, fill);
        DrawRectangleRoundedLinesEx(r, 0.2f, 4, 1.5f, border);
        int fs = FitTextFontSize(labels[b], 12, 7, (int)r.width - 12);
        DrawText(labels[b], (int)r.x + ((int)r.width - MeasureText(labels[b], fs)) / 2, (int)r.y + ((int)r.height - fs) / 2, fs, text);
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

        Rectangle shadow = { 364, 204, 280, 260 };
        Rectangle panel  = { 360, 200, 280, 260 };
        DrawRectangleRounded(shadow, 0.08f, 6, Fade(BLACK, 0.45f));
        DrawRectangleRounded(panel, 0.08f, 6, Color{ 48, 30, 22, 255 });
        DrawRectangleRoundedLinesEx(panel, 0.08f, 6, 2.5f, Color{ 211, 176, 131, 255 });

        const char* pauseTitle = Loc("TẠM DỪNG", "PAUSE GAME");
        int pauseTitleSize = FitTextFontSize(pauseTitle, 24, 10, (int)panel.width - 24);
        DrawText(pauseTitle, (int)panel.x + ((int)panel.width - MeasureText(pauseTitle, pauseTitleSize)) / 2, 230 + (24 - pauseTitleSize) / 2, pauseTitleSize, GOLD);

        Rectangle btnContinue = { 385, 290, 230, 45 };
        Rectangle btnExit     = { 385, 355, 230, 45 };
        Vector2 mouse = GetGameMousePosition();

        if (CheckCollisionPointRec(mouse, btnContinue)) option = 1;
        if (CheckCollisionPointRec(mouse, btnExit)) option = 2;

        DrawRectangleRounded(btnContinue, 0.15f, 4, (option == 1) ? Color{ 220, 110, 45, 255 } : Color{ 80, 60, 50, 255 });
        DrawRectangleRoundedLinesEx(btnContinue, 0.15f, 4, 1.5f, RAYWHITE);
        DrawText(Loc("Tiếp Tục", "Continue"), 385 + (230 - MeasureText(Loc("Tiếp Tục", "Continue"), 18)) / 2, 303, 18, WHITE);

        DrawRectangleRounded(btnExit, 0.15f, 4, (option == 2) ? Color{ 220, 110, 45, 255 } : Color{ 80, 60, 50, 255 });
        DrawRectangleRoundedLinesEx(btnExit, 0.15f, 4, 1.5f, RAYWHITE);
        DrawText(Loc("Thoát", "Exit"), 385 + (230 - MeasureText(Loc("Thoát", "Exit"), 18)) / 2, 368, 18, WHITE);

        GameEndDrawing();

        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) option = 1;
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) option = 2;
        if (IsKeyPressed(KEY_ENTER)) {
            PlaySfxClick();
            gTurnPause = false;
            return option;
        }
        if (IsKeyPressed(KEY_ESCAPE)) {
            PlaySfxClick();
            gTurnPause = false;
            return 1;
        }

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (CheckCollisionPointRec(mouse, btnContinue)) {
                PlaySfxClick();
                gTurnPause = false;
                return 1;
            }
            if (CheckCollisionPointRec(mouse, btnExit)) {
                PlaySfxClick();
                gTurnPause = false;
                return 2;
            }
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

    // Vẽ Logo căn giữa (330x145)
    Rectangle srcLogo = { 0.0f, 0.0f, (float)texLogo.width, (float)texLogo.height };
    Rectangle dstLogo = { ((float)SCREEN_WIDTH - 330.0f) / 2.0f, 10.0f, 330.0f, 145.0f };
    DrawTexturePro(texLogo, srcLogo, dstLogo, { 0.0f, 0.0f }, 0.0f, WHITE);

    Vector2 mouse = GetGameMousePosition();
    for (int i = 0; i < TOTAL_MAIN_OPTIONS; i++) {
        Rectangle r = GetMainButtonRect(i);
        bool hovered = CheckCollisionPointRec(mouse, r);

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
        for (int i = 0; i < TOTAL_MAIN_OPTIONS; i++) {
            if (CheckCollisionPointRec(mouse, GetMainButtonRect(i))) option = i;
        }

        GameBeginDrawing();
        drawmainscreen();
        GameEndDrawing();

        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
            option = (option == 0) ? TOTAL_MAIN_OPTIONS - 1 : option - 1;
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
            option = (option == TOTAL_MAIN_OPTIONS - 1) ? 0 : option + 1;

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

void settingscreen() {
    while (!WindowShouldClose()) {
        Vector2 mouse = GetGameMousePosition();

        GameBeginDrawing();
        DrawBackgroundCover(texMainBackground);

        Rectangle panelShadow = { 274, 39, 432, 445 };
        Rectangle panel       = { 270, 35, 432, 445 };
        DrawRectangleRounded(panelShadow, 0.08f, 6, Fade(BLACK, 0.45f));
        DrawRectangleRounded(panel, 0.08f, 6, Color{ 48, 30, 22, 255 });
        DrawRectangleRoundedLinesEx(panel, 0.08f, 6, 2.5f, Color{ 211, 176, 131, 255 });

        DrawText(Loc("CÀI ĐẶT GAME", "SETTINGS"), 270 + (432 - MeasureText(Loc("CÀI ĐẶT GAME", "SETTINGS"), 24)) / 2, 60, 24, GOLD);

        Rectangle btnLang       = { 316, 105, 340, 46 };
        Rectangle btnSound      = { 316, 163, 340, 46 };
        Rectangle btnBlock      = { 316, 221, 340, 46 };
        Rectangle btnFullscreen = { 316, 279, 340, 46 };
        Rectangle btnBack       = { 316, 355, 340, 48 };

        bool hLang       = CheckCollisionPointRec(mouse, btnLang);
        bool hSound      = CheckCollisionPointRec(mouse, btnSound);
        bool hBlock      = CheckCollisionPointRec(mouse, btnBlock);
        bool hFullscreen = CheckCollisionPointRec(mouse, btnFullscreen);
        bool hBack       = CheckCollisionPointRec(mouse, btnBack);

        auto drawFittedLabel = [](const string& text, Rectangle button, int maxFontSize, Color color) {
            int fontSize = maxFontSize;
            while (fontSize > 8 && MeasureText(text.c_str(), fontSize) > (int)button.width - 24) {
                --fontSize;
            }
            DrawText(text.c_str(), (int)(button.x + (button.width - MeasureText(text.c_str(), fontSize)) / 2),
                     (int)(button.y + (button.height - fontSize) / 2), fontSize, color);
        };

        // Nút Language
        DrawRectangleRounded(btnLang, 0.15f, 4, hLang ? Color{ 220, 110, 45, 255 } : Color{ 80, 60, 50, 255 });
        DrawRectangleRoundedLinesEx(btnLang, 0.15f, 4, 1.5f, GOLD);
        string langStr = string(Loc("Ngôn ngữ:", "Language: ")) + (_lang == LANG_VI ? "TIENG VIET (VI)" : "ENGLISH (EN)");
        drawFittedLabel(langStr, btnLang, 16, WHITE);

        // Nút Sound
        DrawRectangleRounded(btnSound, 0.15f, 4, hSound ? Color{ 220, 110, 45, 255 } : Color{ 80, 60, 50, 255 });
        DrawRectangleRoundedLinesEx(btnSound, 0.15f, 4, 1.5f, RAYWHITE);
        string soundStr = string(Loc("Âm thanh:", "Sound: ")) + (_sound ? Loc("BẬT", "ON") : Loc("TẮT", "OFF"));
        drawFittedLabel(soundStr, btnSound, 16, WHITE);

        // Nút Block 2 ends
        DrawRectangleRounded(btnBlock, 0.15f, 4, hBlock ? Color{ 220, 110, 45, 255 } : Color{ 80, 60, 50, 255 });
        DrawRectangleRoundedLinesEx(btnBlock, 0.15f, 4, 1.5f, RAYWHITE);
        string blockStr = string(Loc("Luật chặn 2 đầu:", "Block 2 ends: ")) + (_block2ends ? Loc("BẬT", "ON") : Loc("TẮT", "OFF"));
        drawFittedLabel(blockStr, btnBlock, 16, WHITE);

        // Nút Fullscreen
        DrawRectangleRounded(btnFullscreen, 0.15f, 4, hFullscreen ? Color{ 220, 110, 45, 255 } : Color{ 80, 60, 50, 255 });
        DrawRectangleRoundedLinesEx(btnFullscreen, 0.15f, 4, 1.5f, RAYWHITE);
        string fsStr = string(Loc("Màn hình:", "Screen: ")) + (_fullscreen ? Loc("TOÀN MÀN HÌNH", "FULLSCREEN") : Loc("CỬA SỔ (960x540)", "WINDOWED (960x540)"));
        drawFittedLabel(fsStr, btnFullscreen, 16, WHITE);

        // Nút Quay lại
        DrawRectangleRounded(btnBack, 0.15f, 4, hBack ? Color{ 180, 60, 40, 255 } : Color{ 60, 40, 30, 255 });
        DrawRectangleRoundedLinesEx(btnBack, 0.15f, 4, 1.5f, Color{ 211, 176, 131, 255 });
        DrawText(Loc("QUAY LẠI MENU", "BACK TO MENU"), 316 + (340 - MeasureText(Loc("QUAY LẠI MENU", "BACK TO MENU"), 16)) / 2, 370, 16, GOLD);

        GameEndDrawing();

        if (IsKeyPressed(KEY_ESCAPE)) { PlaySfxClick(); SaveSettings(); return; }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            bool changed = false;
            if (hLang) { PlaySfxClick(); ToggleLanguage(); changed = true; }
            if (hSound) { PlaySfxClick(); _sound = !_sound; changed = true; }
            if (hBlock) { PlaySfxClick(); _block2ends = !_block2ends; changed = true; }
            if (hFullscreen) { PlaySfxClick(); ToggleGameFullscreen(); changed = true; }
            if (changed) SaveSettings();
            if (hBack) { PlaySfxClick(); SaveSettings(); return; }
        }
    }
}

void statsscreen() {
    bool mouseReady = false;
    while (!WindowShouldClose()) {
        if (!mouseReady && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) mouseReady = true;
        Vector2 mouse = GetGameMousePosition();

        GameBeginDrawing();
        DrawBackgroundCover(texMainBackground);

        Rectangle panel = { 200, 30, 560, 480 };
        DrawRectangleRounded({ panel.x + 4, panel.y + 4, panel.width, panel.height }, 0.08f, 6, Fade(BLACK, 0.45f));
        DrawRectangleRounded(panel, 0.08f, 6, Color{ 48, 30, 22, 255 });
        DrawRectangleRoundedLinesEx(panel, 0.08f, 6, 2.5f, Color{ 211, 176, 131, 255 });

        const char* title = Loc("THỐNG KÊ THẮNG / THUA", "WIN / LOSS STATISTICS");
        int ts = FitTextFontSize(title, 20, 10, 520);
        DrawText(title, 200 + (560 - MeasureText(title, ts)) / 2, 52, ts, GOLD);

        Rectangle frame = { 225, 90, 510, 330 };
        DrawRectangleRounded(frame, 0.05f, 4, Color{ 35, 20, 15, 255 });
        DrawRectangleRoundedLinesEx(frame, 0.05f, 4, 1.5f, Color{ 140, 100, 75, 255 });

        // Bảng: cột Thắng / Thua / Hòa / Tỉ lệ thắng
        const int colX[5] = { 245, 440, 515, 590, 660 };
        int y = 106;
        DrawText(Loc("CHẾ ĐỘ", "MODE"), colX[0], y, 11, SKYBLUE);
        DrawText(Loc("THẮNG", "WIN"), colX[1], y, 11, SKYBLUE);
        DrawText(Loc("THUA", "LOSS"), colX[2], y, 11, SKYBLUE);
        DrawText(Loc("HÒA", "DRAW"), colX[3], y, 11, SKYBLUE);
        DrawText("%", colX[4], y, 11, SKYBLUE);
        DrawLine(240, y + 18, 720, y + 18, Color{ 140, 100, 75, 255 });

        auto row = [&](const char* name, int w, int l, int d, int yy) {
            int total = w + l + d;
            DrawText(name, colX[0], yy, 11, RAYWHITE);
            DrawText(TextFormat("%d", w), colX[1], yy, 11, GREEN);
            DrawText(TextFormat("%d", l), colX[2], yy, 11, Color{ 255, 130, 110, 255 });
            DrawText(TextFormat("%d", d), colX[3], yy, 11, LIGHTGRAY);
            DrawText(total > 0 ? TextFormat("%d", w * 100 / total) : "-", colX[4], yy, 11, GOLD);
        };
        row(Loc("Bot Dễ", "Bot Easy"), gStats.pvb[0][0], gStats.pvb[0][1], gStats.pvb[0][2], 136);
        row(Loc("Bot Trung Bình", "Bot Medium"), gStats.pvb[1][0], gStats.pvb[1][1], gStats.pvb[1][2], 162);
        row(Loc("Bot Khó", "Bot Hard"), gStats.pvb[2][0], gStats.pvb[2][1], gStats.pvb[2][2], 188);
        row(Loc("2 Người (X thắng)", "PvP (X wins)"), gStats.pvp[0], gStats.pvp[1], gStats.pvp[2], 214);

        DrawLine(240, 240, 720, 240, Color{ 140, 100, 75, 255 });
        DrawText(Loc("SỐ VÁN THẮNG THEO NHÂN VẬT", "WINS BY CHARACTER"), 245, 252, 11, SKYBLUE);
        int best = 0;
        for (int i = 1; i < TOTAL_CHARS; i++) if (gStats.charWins[i] > gStats.charWins[best]) best = i;
        for (int i = 0; i < TOTAL_CHARS; i++) {
            int cx = 245 + (i % 2) * 240;
            int cy = 278 + (i / 2) * 26;
            Color c = (gStats.charWins[i] > 0 && i == best) ? GOLD : RAYWHITE;
            DrawText(TextFormat("%s: %d", GetCharName(i), gStats.charWins[i]), cx, cy, 11, c);
        }
        if (gStats.charWins[best] > 0) {
            const char* top = TextFormat(Loc("Mạnh nhất: %s", "Top: %s"), GetCharName(best));
            DrawText(top, 245, 365, 11, GOLD);
        }

        Rectangle btnReset = { 235, 440, 220, 46 };
        Rectangle btnBack  = { 505, 440, 220, 46 };
        bool hReset = CheckCollisionPointRec(mouse, btnReset);
        bool hBack = CheckCollisionPointRec(mouse, btnBack);
        DrawRectangleRounded(btnReset, 0.15f, 4, hReset ? Color{ 200, 45, 35, 255 } : Color{ 90, 35, 30, 255 });
        DrawRectangleRoundedLinesEx(btnReset, 0.15f, 4, 1.5f, Color{ 230, 120, 100, 255 });
        const char* resetLabel = Loc("XÓA THỐNG KÊ", "RESET STATS");
        DrawText(resetLabel, (int)btnReset.x + ((int)btnReset.width - MeasureText(resetLabel, 13)) / 2, (int)btnReset.y + 17, 13, WHITE);
        DrawRectangleRounded(btnBack, 0.15f, 4, hBack ? Color{ 180, 60, 40, 255 } : Color{ 60, 40, 30, 255 });
        DrawRectangleRoundedLinesEx(btnBack, 0.15f, 4, 1.5f, Color{ 211, 176, 131, 255 });
        const char* backLabel = Loc("QUAY LẠI MENU", "BACK TO MENU");
        DrawText(backLabel, (int)btnBack.x + ((int)btnBack.width - MeasureText(backLabel, 13)) / 2, (int)btnBack.y + 17, 13, GOLD);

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
                }
                else {
                    armedUntil = GetTime() + 3.0;
                    ShowToast(Loc("Bấm lần nữa để xác nhận xóa", "Click again to confirm"));
                }
            }
        }
    }
}
