#include "CharacterSelect.h"
#include "View.h"
#include "MusicPlayer.h"
#include "SoundEffect.h"
#include "Settings.h"

int characterselectscreen(bool isBotMode) {
    const int TIME_PRESETS[] = { 10, 15, 20, 30, 60, 0 };
    const int PRESET_COUNT = 6;
    int timeIdx = 1; // Mặc định 15s
    for (int i = 0; i < PRESET_COUNT; i++) {
        if (TIME_PRESETS[i] == _turnTimeLimit) { timeIdx = i; break; }
    }

    int activePicker = 1; // 1: Chọn cho 1P, 2: Chọn cho 2P/Bot
    bool mouseReady = false;

    while (!WindowShouldClose()) {
        Vector2 mouse = GetGameMousePosition();

        if (!mouseReady && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            mouseReady = true;
        }
        const bool leftClick = mouseReady && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        const bool rightClick = mouseReady && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);

        GameBeginDrawing();
        DrawBackgroundCover(texMainBackground);

        // 1. Tiêu đề chính căn giữa
        Rectangle titleBox = { (SCREEN_WIDTH - 300) / 2.0f, 10, 300, 40 };
        DrawRectangleRounded(titleBox, 0.18f, 4, Color{ 45, 28, 20, 255 });
        DrawRectangleRoundedLinesEx(titleBox, 0.18f, 4, 1.5f, Color{ 211, 176, 131, 255 });
        const char* titleStr = Loc("CHỌN NHÂN VẬT", "CHARACTER SELECT");
        DrawText(titleStr, (SCREEN_WIDTH - MeasureText(titleStr, 16)) / 2, 23, 16, GOLD);

        // 2. Khung thiết lập THỜI GIAN LƯỢT ở giữa phía trên
        Rectangle timeBox = { 360, 62, 240, 56 };
        DrawRectangleRounded(timeBox, 0.15f, 4, Color{ 45, 28, 20, 240 });
        DrawRectangleRoundedLinesEx(timeBox, 0.15f, 4, 1.5f, Color{ 211, 176, 131, 255 });
        DrawText(Loc("THỜI GIAN LƯỢT", "TURN TIME"), (int)timeBox.x + (240 - MeasureText(Loc("THỜI GIAN LƯỢT", "TURN TIME"), 12)) / 2, (int)timeBox.y + 8, 12, Color{ 255, 185, 60, 255 });

        Rectangle btnTimePrev = { timeBox.x + 8, timeBox.y + 24, 26, 24 };
        Rectangle btnTimeNext = { timeBox.x + timeBox.width - 34, timeBox.y + 24, 26, 24 };
        bool hTPrev = CheckCollisionPointRec(mouse, btnTimePrev);
        bool hTNext = CheckCollisionPointRec(mouse, btnTimeNext);

        DrawRectangleRounded(btnTimePrev, 0.2f, 4, hTPrev ? Color{ 220, 110, 45, 255 } : Color{ 70, 45, 35, 255 });
        DrawText("<", (int)btnTimePrev.x + 9, (int)btnTimePrev.y + 4, 16, WHITE);

        DrawRectangleRounded(btnTimeNext, 0.2f, 4, hTNext ? Color{ 220, 110, 45, 255 } : Color{ 70, 45, 35, 255 });
        DrawText(">", (int)btnTimeNext.x + 10, (int)btnTimeNext.y + 4, 16, WHITE);

        string timeStr = (_turnTimeLimit > 0) ? (to_string(_turnTimeLimit) + Loc(" GIÂY", " SEC")) : Loc("VÔ HẠN", "INFINITE");
        DrawText(timeStr.c_str(), (int)timeBox.x + (240 - MeasureText(timeStr.c_str(), 15)) / 2, (int)timeBox.y + 28, 15, WHITE);

        // 3. Hai nút chọn phe đang chọn (1P hoặc 2P)
        Rectangle btnPick1P = { 360, timeBox.y + timeBox.height + 8, 115, 34 };
        Rectangle btnPick2P = { 485, btnPick1P.y, 115, 34 };
        bool hPick1P = CheckCollisionPointRec(mouse, btnPick1P);
        bool hPick2P = CheckCollisionPointRec(mouse, btnPick2P);
        auto drawPickerLabel = [](const char* text, Rectangle button, Color color) {
            int fontSize = 13;
            while (fontSize > 8 && MeasureText(text, fontSize) > (int)button.width - 12) {
                --fontSize;
            }
            DrawText(text, (int)(button.x + (button.width - MeasureText(text, fontSize)) / 2),
                     (int)(button.y + (button.height - fontSize) / 2), fontSize, color);
        };

        DrawRectangleRounded(btnPick1P, 0.2f, 4, (activePicker == 1) ? Color{ 220, 110, 45, 255 } : Color{ 60, 42, 32, 255 });
        DrawRectangleRoundedLinesEx(btnPick1P, 0.2f, 4, 1.5f, (activePicker == 1) ? GOLD : Color{ 140, 100, 75, 255 });
        drawPickerLabel(Loc("CHỌN 1P", "SELECT 1P"), btnPick1P, (activePicker == 1) ? WHITE : LIGHTGRAY);

        DrawRectangleRounded(btnPick2P, 0.2f, 4, (activePicker == 2) ? Color{ 40, 120, 200, 255 } : Color{ 35, 45, 60, 255 });
        DrawRectangleRoundedLinesEx(btnPick2P, 0.2f, 4, 1.5f, (activePicker == 2) ? SKYBLUE : Color{ 100, 120, 140, 255 });
        const char* p2PickTxt = isBotMode ? Loc("CHỌN BOT", "SELECT BOT") : Loc("CHỌN 2P", "SELECT 2P");
        drawPickerLabel(p2PickTxt, btnPick2P, (activePicker == 2) ? WHITE : LIGHTGRAY);

        // 4. THẺ 1PLAYER SIDE (Bên trái) - Sử dụng ảnh charX.png lớn
        Rectangle p1Card = { 45, 52, 230, 240 };
        DrawRectangleRounded({ p1Card.x + 3, p1Card.y + 3, p1Card.width, p1Card.height }, 0.08f, 6, Fade(BLACK, 0.45f));
        DrawRectangleRounded(p1Card, 0.08f, 6, Color{ 52, 28, 20, 255 });
        DrawRectangleRoundedLinesEx(p1Card, 0.08f, 6, (activePicker == 1) ? 2.5f : 1.5f, (activePicker == 1) ? GOLD : Color{ 140, 100, 75, 255 });

        const char* p1Title = Loc("NGƯỜI CHƠI 1 [X]", "PLAYER 1 [X]");
        DrawText(p1Title, (int)p1Card.x + (int)(p1Card.width - MeasureText(p1Title, 10)) / 2, 62, 10, GOLD);
        Rectangle p1Pic = { p1Card.x + 41, 84, 148, 148 };
        DrawRectangleRec(p1Pic, Color{ 25, 15, 12, 255 });
        if (texChars[_player1Char].id > 0) {
            DrawTexturePro(texChars[_player1Char], { 0.0f, 0.0f, (float)texChars[_player1Char].width, (float)texChars[_player1Char].height }, p1Pic, { 0.0f, 0.0f }, 0.0f, WHITE);
        }
        DrawRectangleLinesEx(p1Pic, 2.0f, (activePicker == 1) ? GOLD : Color{ 140, 100, 75, 255 });

        DrawText(GetCharName(_player1Char), (int)p1Card.x + (int)(p1Card.width - MeasureText(GetCharName(_player1Char), 12)) / 2, 247, 12, Color{ 255, 185, 60, 255 });
        DrawText(GetCharTitle(_player1Char), (int)p1Card.x + (int)(p1Card.width - MeasureText(GetCharTitle(_player1Char), 9)) / 2, 269, 9, Color{ 220, 195, 165, 255 });

        // 5. THẺ 2PLAYER / BOT SIDE (Bên phải) - Sử dụng ảnh charX.png lớn
        Rectangle p2Card = { SCREEN_WIDTH - 275, 52, 230, 240 };
        DrawRectangleRounded({ p2Card.x + 3, p2Card.y + 3, p2Card.width, p2Card.height }, 0.08f, 6, Fade(BLACK, 0.45f));
        DrawRectangleRounded(p2Card, 0.08f, 6, Color{ 30, 38, 52, 255 });
        DrawRectangleRoundedLinesEx(p2Card, 0.08f, 6, (activePicker == 2) ? 2.5f : 1.5f, (activePicker == 2) ? SKYBLUE : Color{ 140, 100, 75, 255 });

        const char* p2Title = isBotMode ? Loc("MÁY (BOT) [O]", "BOT (CPU) [O]") : Loc("NGƯỜI CHƠI 2 [O]", "PLAYER 2 [O]");
        DrawText(p2Title, (int)p2Card.x + (int)(p2Card.width - MeasureText(p2Title, 10)) / 2, 62, 10, SKYBLUE);
        Rectangle p2Pic = { p2Card.x + 41, 84, 148, 148 };
        DrawRectangleRec(p2Pic, Color{ 15, 22, 32, 255 });
        if (texChars[_player2Char].id > 0) {
            DrawTexturePro(texChars[_player2Char], { 0.0f, 0.0f, (float)texChars[_player2Char].width, (float)texChars[_player2Char].height }, p2Pic, { 0.0f, 0.0f }, 0.0f, WHITE);
        }
        DrawRectangleLinesEx(p2Pic, 2.0f, (activePicker == 2) ? SKYBLUE : Color{ 140, 100, 75, 255 });

        DrawText(GetCharName(_player2Char), (int)p2Card.x + (int)(p2Card.width - MeasureText(GetCharName(_player2Char), 12)) / 2, 247, 12, SKYBLUE);
        DrawText(GetCharTitle(_player2Char), (int)p2Card.x + (int)(p2Card.width - MeasureText(GetCharTitle(_player2Char), 9)) / 2, 269, 9, Color{ 180, 215, 235, 255 });

        // 6. DÒNG BANNER HƯỚNG DẪN THAO TÁC (Tách biệt hoàn toàn, không bị đè lên bất kỳ thành phần nào)
        Rectangle guideBar = { 210, 308, 540, 28 };
        DrawRectangleRounded(guideBar, 0.35f, 4, Color{ 35, 20, 15, 240 });
        DrawRectangleRoundedLinesEx(guideBar, 0.35f, 4, 1.2f, Color{ 160, 115, 85, 220 });
        const char* secondSide = isBotMode ? "Bot" : "2P";
        const char* guideTxt = TextFormat(Loc("CHUỘT TRÁI: %s  |  CHUỘT PHẢI: %s", "LEFT CLICK: %s  |  RIGHT CLICK: %s"),
                                          activePicker == 1 ? "1P" : secondSide,
                                          activePicker == 1 ? secondSide : "1P");
        DrawText(guideTxt, (int)guideBar.x + (540 - MeasureText(guideTxt, 9)) / 2, (int)guideBar.y + 9, 9, Color{ 250, 230, 200, 255 });

        // 7. KHAY 6 Ô AVATAR HÀNG NGANG BÊN DƯỚI - SỬ DỤNG texCharAvas[i]
        float boxSize = 62.0f;
        float gap = 12.0f;
        float totalRowW = TOTAL_CHARS * boxSize + (TOTAL_CHARS - 1) * gap;
        float startX = (SCREEN_WIDTH - totalRowW) / 2.0f;
        float rowY = 348.0f;

        // Khay nhung nền sẫm sang trọng bao bọc 6 avatar
        Rectangle rowPlate = { startX - 10, rowY - 6, totalRowW + 20, boxSize + 12 };
        DrawRectangleRounded(rowPlate, 0.15f, 4, Color{ 38, 22, 16, 240 });
        DrawRectangleRoundedLinesEx(rowPlate, 0.15f, 4, 1.5f, Color{ 140, 95, 70, 255 });

        int hoveredChar = -1;
        for (int i = 0; i < TOTAL_CHARS; i++) {
            Rectangle rBox = { startX + i * (boxSize + gap), rowY, boxSize, boxSize };
            bool h = CheckCollisionPointRec(mouse, rBox);
            if (h) hoveredChar = i;

            DrawRectangleRec(rBox, Color{ 20, 12, 10, 255 });

            // Vẽ avatar nhỏ
            if (texCharAvas[i].id > 0) {
                DrawTexturePro(texCharAvas[i], { 0.0f, 0.0f, (float)texCharAvas[i].width, (float)texCharAvas[i].height }, rBox, { 0.0f, 0.0f }, 0.0f, WHITE);
            }

            // Viền và nhãn 1P / 2P
            if (i == _player1Char && i == _player2Char) {
                DrawRectangleLinesEx(rBox, 3.0f, GOLD);
                DrawRectangle((int)rBox.x, (int)rBox.y, 22, 14, Fade(BLACK, 0.8f));
                DrawText("1P", (int)rBox.x + 3, (int)rBox.y + 2, 10, GOLD);
                DrawRectangle((int)rBox.x + (int)rBox.width - 26, (int)rBox.y + (int)rBox.height - 14, 26, 14, Fade(BLACK, 0.8f));
                DrawText(isBotMode ? "CPU" : "2P", (int)rBox.x + (int)rBox.width - 24, (int)rBox.y + (int)rBox.height - 12, 10, SKYBLUE);
            }
            else if (i == _player1Char) {
                DrawRectangleLinesEx(rBox, 3.0f, GOLD);
                DrawRectangle((int)rBox.x, (int)rBox.y, 22, 14, Color{ 220, 110, 45, 255 });
                DrawText("1P", (int)rBox.x + 3, (int)rBox.y + 2, 10, WHITE);
            }
            else if (i == _player2Char) {
                DrawRectangleLinesEx(rBox, 3.0f, SKYBLUE);
                DrawRectangle((int)rBox.x, (int)rBox.y, 26, 14, Color{ 40, 120, 200, 255 });
                DrawText(isBotMode ? "CPU" : "2P", (int)rBox.x + 3, (int)rBox.y + 2, 10, WHITE);
            }
            else if (h) {
                DrawRectangleLinesEx(rBox, 2.5f, RAYWHITE);
            }
            else {
                DrawRectangleLinesEx(rBox, 1.2f, Color{ 110, 80, 65, 255 });
            }
        }

        // 8. HÀNG NÚT DƯỚI: VÀO VÁN ĐẤU và QUAY LẠI
        Rectangle btnFight = { (SCREEN_WIDTH - 240) / 2.0f, 440, 240, 48 };
        Rectangle btnBack  = { 45, 444, 140, 44 };

        bool hFight = CheckCollisionPointRec(mouse, btnFight);
        bool hBack  = CheckCollisionPointRec(mouse, btnBack);

        DrawRectangleRounded(btnFight, 0.2f, 4, hFight ? Color{ 230, 80, 40, 255 } : Color{ 180, 50, 30, 255 });
        DrawRectangleRoundedLinesEx(btnFight, 0.2f, 4, 2.0f, GOLD);
        DrawText(Loc("VÀO VÁN ĐẤU", "START MATCH"), (int)btnFight.x + (240 - MeasureText(Loc("VÀO VÁN ĐẤU", "START MATCH"), 14)) / 2, (int)btnFight.y + 17, 14, GOLD);

        DrawRectangleRounded(btnBack, 0.2f, 4, hBack ? Color{ 180, 60, 40, 255 } : Color{ 60, 40, 30, 255 });
        DrawRectangleRoundedLinesEx(btnBack, 0.2f, 4, 1.5f, Color{ 211, 176, 131, 255 });
        DrawText(Loc("QUAY LẠI", "BACK"), (int)btnBack.x + (140 - MeasureText(Loc("QUAY LẠI", "BACK"), 11)) / 2, (int)btnBack.y + 16, 11, GOLD);

        GameEndDrawing();

        if (IsKeyPressed(KEY_ESCAPE)) {
            PlaySfxClick();
            return 0;
        }

        // Xử lý click đổi Time Limit & chọn nhân vật
        if (leftClick) {
            if (hTPrev) {
                PlaySfxClick();
                timeIdx = (timeIdx == 0) ? (PRESET_COUNT - 1) : (timeIdx - 1);
                _turnTimeLimit = TIME_PRESETS[timeIdx];
            }
            else if (hTNext || CheckCollisionPointRec(mouse, timeBox)) {
                PlaySfxClick();
                timeIdx = (timeIdx + 1) % PRESET_COUNT;
                _turnTimeLimit = TIME_PRESETS[timeIdx];
            }
            else if (hPick1P) {
                PlaySfxClick();
                activePicker = 1;
            }
            else if (hPick2P) {
                PlaySfxClick();
                activePicker = 2;
            }
            else if (hoveredChar >= 0) {
                PlaySfxClick();
                (activePicker == 1 ? _player1Char : _player2Char) = hoveredChar;
            }
            else if (hFight) {
                PlaySfxClick();
                SaveSettings();
                return 1;
            }
            else if (hBack) {
                PlaySfxClick();
                return 0;
            }
        }

        // Chuột phải chọn cho phe còn lại.
        if (rightClick && hoveredChar >= 0) {
            PlaySfxClick();
            (activePicker == 1 ? _player2Char : _player1Char) = hoveredChar;
        }

        int direction = IsKeyPressed(KEY_RIGHT) - IsKeyPressed(KEY_LEFT);
        if (direction != 0) {
            int& selectedChar = (activePicker == 1) ? _player1Char : _player2Char;
            selectedChar = (selectedChar + direction + TOTAL_CHARS) % TOTAL_CHARS;
            PlaySfxClick();
        }

        if (IsKeyPressed(KEY_ENTER)) {
            PlaySfxClick();
            SaveSettings();
            return 1;
        }
    }
    return 0;
}
