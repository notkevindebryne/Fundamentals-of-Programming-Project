#include "Replay.h"
#include "View.h"
#include "Model.h"
#include "MusicPlayer.h"
#include "SoundEffect.h"
#include <cmath>

static int FitReplayFontSize(const char* text, int maxSize, int minSize, int maxWidth) {
    int fontSize = maxSize;
    while (fontSize > minSize && MeasureText(text, fontSize) > maxWidth) {
        --fontSize;
    }
    return fontSize;
}

static void DrawReplayPortrait(Texture2D texture, Rectangle frame, Color border) {
    if (texture.id == 0) return;
    DrawRectangleRec(frame, BLACK);
    const float scale = fminf(frame.width / texture.width, frame.height / texture.height);
    Rectangle art = { frame.x, frame.y, texture.width * scale, texture.height * scale };
    art.x += (frame.width - art.width) / 2;
    art.y += (frame.height - art.height) / 2;
    DrawTexturePro(texture, { 0, 0, (float)texture.width, (float)texture.height }, art, {}, 0, WHITE);
    DrawRectangleLinesEx(frame, 2, border);
}

void RunReplayMatch(const vector<CellPos>& historyMoves, int winner, const vector<CellPos>& winLine, int p1Char, int p2Char) {
    int totalMoves = (int)historyMoves.size();
    const MatchStart& start = GetMatchStart();
    int currentStep = 0; // Bắt đầu xem từ đầu ván đấu
    bool autoPlay = totalMoves > 0;
    float playTimer = 0.0f;
    int speedMode = 1; // 1: x1, 2: x2
    auto togglePlayback = [&]() {
        if (totalMoves == 0) return;
        if (currentStep == totalMoves) {
            currentStep = 0;
            autoPlay = true;
        } else {
            autoPlay = !autoPlay;
        }
        playTimer = 0;
    };

    bool mouseReady = false;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        Vector2 mouse = GetGameMousePosition();

        if (!mouseReady) {
            if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                mouseReady = true;
            }
        }

        // Tự động phát nước đi
        if (autoPlay) {
            playTimer += dt;
            float currentInterval = (speedMode == 2) ? 0.4f : 0.8f;
            if (playTimer >= currentInterval) {
                playTimer = 0.0f;
                if (currentStep < totalMoves) {
                    currentStep++;
                    PlaySfxPlace();
                }
                if (currentStep == totalMoves) autoPlay = false;
            }
        }

        // Phím tắt điều khiển
        if (IsKeyPressed(KEY_SPACE)) {
            togglePlayback();
        }
        if (IsKeyPressed(KEY_LEFT)) {
            autoPlay = false;
            if (currentStep > 0) currentStep--;
        }
        if (IsKeyPressed(KEY_RIGHT)) {
            autoPlay = false;
            if (currentStep < totalMoves) currentStep++;
        }
        if (IsKeyPressed(KEY_HOME)) {
            autoPlay = false;
            currentStep = 0;
        }
        if (IsKeyPressed(KEY_END)) {
            autoPlay = false;
            currentStep = totalMoves;
        }
        if (IsKeyPressed(KEY_ESCAPE)) {
            break; // Thoát Replay
        }

        // Tái tạo ma trận bàn cờ tại bước hiện tại
        int tempBoard[MAX_BOARD][MAX_BOARD];
        for (int r = 0; r < boardsize; r++) {
            for (int c = 0; c < boardsize; c++) {
                tempBoard[r][c] = start.board[r][c];
            }
        }
        for (int i = 0; i < currentStep; i++) {
            int r = historyMoves[i].r;
            int c = historyMoves[i].c;
            if (r >= 0 && r < boardsize && c >= 0 && c < boardsize) {
                tempBoard[r][c] = StoneForMove(i);
            }
        }

        const CellPos lastMove = currentStep > 0 ? historyMoves[currentStep - 1] : start.lastMove;
        int lastR = lastMove.r;
        int lastC = lastMove.c;
        const bool xNext = StoneForMove(currentStep) == 1;

        // BẮT ĐẦU VẼ GIAO DIỆN REPLAY
        GameBeginDrawing();
        DrawBackgroundCover(texBackground);

        // Header trên cùng: TIÊU ĐỀ REPLAY VÀ THÔNG TIN BƯỚC ĐI
        Rectangle headerBox = { 240, 4, 480, 44 };
        DrawRectangleRounded(headerBox, 0.25f, 4, Color{ 35, 22, 16, 240 });
        DrawRectangleRoundedLinesEx(headerBox, 0.25f, 4, 1.5f, GOLD);

        const char* title = Loc("XEM LẠI TRẬN ĐẤU", "MATCH REPLAY");
        const int titleSize = 11;
        DrawText(title, 240 + (480 - MeasureText(title, titleSize)) / 2, 14, titleSize, GOLD);

        char stepText[128];
        if (currentStep == 0) {
            const char* startLabel = start.hasSnapshot ? Loc("Thế cờ đã lưu", "Saved position")
                                                       : Loc("Bắt đầu ván cờ", "Match start");
            sprintf(stepText, "%s - %s: %d", startLabel, Loc("Tổng số nước", "Total moves"), totalMoves);
        }
        else if (currentStep == totalMoves) {
            sprintf(stepText, "%s %d / %d (%s)", Loc("Nước", "Move"), currentStep, totalMoves, Loc("Nước cờ kết thúc", "Final move"));
        }
        else {
            const char* turnWho = xNext ? GetCharName(p1Char) : GetCharName(p2Char);
            sprintf(stepText, "%s %d / %d | %s: %s", Loc("Nước", "Move"), currentStep, totalMoves, Loc("Lượt kế", "Next"), turnWho);
        }
        int stepFontSize = FitReplayFontSize(stepText, 10, 8, 456);
        DrawText(stepText, 240 + (480 - MeasureText(stepText, stepFontSize)) / 2, 33, stepFontSize, RAYWHITE);

        // Hồ sơ Player 1 (Bên trái)
        Rectangle p1Card = { 25, 60, 215, 330 };
        bool isP1Active = currentStep < totalMoves && xNext;
        DrawRectangleRounded(p1Card, 0.08f, 6, isP1Active ? Color{ 58, 30, 22, 255 } : Color{ 40, 28, 22, 230 });
        DrawRectangleRoundedLinesEx(p1Card, 0.08f, 6, isP1Active ? 2.5f : 1.5f, isP1Active ? GOLD : Color{ 140, 100, 75, 255 });
        const char* p1Header = Loc("NGƯỜI CHƠI 1 (X)", "PLAYER 1 (X)");
        int p1HeaderSize = FitReplayFontSize(p1Header, 10, 8, (int)p1Card.width - 16);
        DrawText(p1Header, (int)p1Card.x + ((int)p1Card.width - MeasureText(p1Header, p1HeaderSize)) / 2, (int)p1Card.y + 12, p1HeaderSize, GOLD);
        if (p1Char >= 0 && p1Char < TOTAL_CHARS)
            DrawReplayPortrait(texChars[p1Char], { p1Card.x + 20, p1Card.y + 35, 175, 175 },
                               isP1Active ? GOLD : Color{ 140, 100, 75, 255 });
        const char* p1Name = GetCharName(p1Char);
        int p1NameSize = FitReplayFontSize(p1Name, 16, 9, (int)p1Card.width - 20);
        DrawText(p1Name, (int)p1Card.x + ((int)p1Card.width - MeasureText(p1Name, p1NameSize)) / 2, (int)p1Card.y + 230 + (16 - p1NameSize) / 2, p1NameSize, WHITE);

        const char* p1Title = GetCharTitle(p1Char);
        int p1TitleSize = FitReplayFontSize(p1Title, 13, 8, (int)p1Card.width - 20);
        DrawText(p1Title, (int)p1Card.x + ((int)p1Card.width - MeasureText(p1Title, p1TitleSize)) / 2, (int)p1Card.y + 252 + (13 - p1TitleSize) / 2, p1TitleSize, Color{ 220, 190, 150, 255 });
        const char* victoryLabel = Loc("CHIẾN THẮNG", "VICTORIOUS");
        if (winner == 1 && currentStep == totalMoves) {
            DrawRectangleRounded({ p1Card.x + 30, p1Card.y + 280, 155, 30 }, 0.2f, 4, Color{ 180, 40, 30, 240 });
            DrawText(victoryLabel, (int)p1Card.x + ((int)p1Card.width - MeasureText(victoryLabel, 13)) / 2, (int)p1Card.y + 288, 13, GOLD);
        }

        // Hồ sơ Player 2 (Bên phải)
        Rectangle p2Card = { SCREEN_WIDTH - 240, 60, 215, 330 };
        bool isP2Active = currentStep < totalMoves && !xNext;
        DrawRectangleRounded(p2Card, 0.08f, 6, isP2Active ? Color{ 58, 30, 22, 255 } : Color{ 40, 28, 22, 230 });
        DrawRectangleRoundedLinesEx(p2Card, 0.08f, 6, isP2Active ? 2.5f : 1.5f, isP2Active ? SKYBLUE : Color{ 140, 100, 75, 255 });
        const char* p2Header = (_botDiff >= 0) ? Loc("MÁY (BOT) (O)", "BOT (CPU) (O)") : Loc("NGƯỜI CHƠI 2 (O)", "PLAYER 2 (O)");
        int p2HeaderSize = FitReplayFontSize(p2Header, 10, 8, (int)p2Card.width - 16);
        DrawText(p2Header, (int)p2Card.x + ((int)p2Card.width - MeasureText(p2Header, p2HeaderSize)) / 2, (int)p2Card.y + 12, p2HeaderSize, SKYBLUE);
        if (p2Char >= 0 && p2Char < TOTAL_CHARS)
            DrawReplayPortrait(texChars[p2Char], { p2Card.x + 20, p2Card.y + 35, 175, 175 },
                               isP2Active ? SKYBLUE : Color{ 140, 100, 75, 255 });
        const char* p2Name = GetCharName(p2Char);
        int p2NameSize = FitReplayFontSize(p2Name, 16, 9, (int)p2Card.width - 20);
        DrawText(p2Name, (int)p2Card.x + ((int)p2Card.width - MeasureText(p2Name, p2NameSize)) / 2, (int)p2Card.y + 230 + (16 - p2NameSize) / 2, p2NameSize, WHITE);

        const char* p2Title = GetCharTitle(p2Char);
        int p2TitleSize = FitReplayFontSize(p2Title, 13, 8, (int)p2Card.width - 20);
        DrawText(p2Title, (int)p2Card.x + ((int)p2Card.width - MeasureText(p2Title, p2TitleSize)) / 2, (int)p2Card.y + 252 + (13 - p2TitleSize) / 2, p2TitleSize, Color{ 180, 210, 230, 255 });
        if (winner == -1 && currentStep == totalMoves) {
            DrawRectangleRounded({ p2Card.x + 30, p2Card.y + 280, 155, 30 }, 0.2f, 4, Color{ 30, 80, 160, 240 });
            DrawText(victoryLabel, (int)p2Card.x + ((int)p2Card.width - MeasureText(victoryLabel, 13)) / 2, (int)p2Card.y + 288, 13, WHITE);
        }

        // BÀN CỜ
        Rectangle boardPlate = {
            (float)BOARD_OFFSET_X - 10.0f,
            (float)BOARD_OFFSET_Y - 10.0f,
            (float)(boardsize * CELL_SIZE) + 20.0f,
            (float)(boardsize * CELL_SIZE) + 20.0f
        };
        DrawRectangleRec(boardPlate, Color{ 250, 243, 227, 240 });
        DrawRectangleLinesEx(boardPlate, 3.0f, Color{ 92, 45, 38, 255 });

        // Lưới bàn cờ
        for (int i = 0; i <= boardsize; i++) {
            DrawLine(BOARD_OFFSET_X, BOARD_OFFSET_Y + i * CELL_SIZE,
                BOARD_OFFSET_X + boardsize * CELL_SIZE, BOARD_OFFSET_Y + i * CELL_SIZE, Color{ 70, 50, 40, 255 });
            DrawLine(BOARD_OFFSET_X + i * CELL_SIZE, BOARD_OFFSET_Y,
                BOARD_OFFSET_X + i * CELL_SIZE, BOARD_OFFSET_Y + boardsize * CELL_SIZE, Color{ 70, 50, 40, 255 });
        }

        // Vẽ các quân cờ
        for (int i = 0; i < boardsize; i++) {
            for (int j = 0; j < boardsize; j++) {
                int val = tempBoard[i][j];
                if (val == 0) continue;

                Rectangle destRect = {
                    (float)BOARD_OFFSET_X + j * CELL_SIZE + 2,
                    (float)BOARD_OFFSET_Y + i * CELL_SIZE + 2,
                    (float)CELL_SIZE - 4,
                    (float)CELL_SIZE - 4
                };

                if (val == 1) {
                    Rectangle sourceX = { 0.0f, 0.0f, (float)texX.width, (float)texX.height };
                    DrawTexturePro(texX, sourceX, destRect, { 0.0f, 0.0f }, 0.0f, WHITE);
                }
                else if (val == -1) {
                    Rectangle sourceO = { 0.0f, 0.0f, (float)texO.width, (float)texO.height };
                    DrawTexturePro(texO, sourceO, destRect, { 0.0f, 0.0f }, 0.0f, WHITE);
                }
            }
        }

        // Highlight nước cờ vừa đánh ở bước hiện tại
        if (lastR >= 0 && lastC >= 0) {
            Rectangle lastCellRect = {
                (float)BOARD_OFFSET_X + lastC * CELL_SIZE,
                (float)BOARD_OFFSET_Y + lastR * CELL_SIZE,
                (float)CELL_SIZE,
                (float)CELL_SIZE
            };
            DrawRectangleLinesEx(lastCellRect, 2.5f, GOLD);
            DrawCircle((int)(lastCellRect.x + CELL_SIZE * 0.5f), (int)(lastCellRect.y + CELL_SIZE * 0.5f), 3.0f, Fade(GOLD, 0.85f));
        }

        // Khi ở bước kết thúc: Vẽ đường nối 5 ô chiến thắng nếu có
        if (currentStep == totalMoves && winLine.size() >= 5) {
            CellPos firstCell = winLine.front();
            CellPos lastCell = winLine.back();
            Vector2 pStart = { (float)BOARD_OFFSET_X + firstCell.c * CELL_SIZE + CELL_SIZE * 0.5f, (float)BOARD_OFFSET_Y + firstCell.r * CELL_SIZE + CELL_SIZE * 0.5f };
            Vector2 pEnd   = { (float)BOARD_OFFSET_X + lastCell.c * CELL_SIZE + CELL_SIZE * 0.5f,   (float)BOARD_OFFSET_Y + lastCell.r * CELL_SIZE + CELL_SIZE * 0.5f };

            for (const auto& pos : winLine) {
                float cx = (float)BOARD_OFFSET_X + pos.c * CELL_SIZE + CELL_SIZE * 0.5f;
                float cy = (float)BOARD_OFFSET_Y + pos.r * CELL_SIZE + CELL_SIZE * 0.5f;
                DrawCircleGradient(Vector2{ cx, cy }, (float)CELL_SIZE * 0.7f, Fade(GOLD, 0.6f), Fade(GOLD, 0.0f));
            }
            DrawVictoryLine(pStart, pEnd);
        }

        // THANH ĐIỀU KHIỂN (CONTROL BAR) PHÍA DƯỚI BÀN CỜ
        // Vị trí: Căn giữa màn hình dưới bàn cờ
        float barY = (float)BOARD_OFFSET_Y + boardsize * CELL_SIZE + 10.0f;
        Rectangle ctrlPanel = { 210, barY, 540, 40 };
        DrawRectangleRounded(ctrlPanel, 0.25f, 4, Color{ 35, 22, 16, 240 });
        DrawRectangleRoundedLinesEx(ctrlPanel, 0.25f, 4, 1.5f, Color{ 211, 176, 131, 255 });

        // Định nghĩa các nút điều khiển
        Rectangle btnFirst = { 220, barY + 5, 40, 30 }; // |<
        Rectangle btnPrev  = { 268, barY + 5, 40, 30 }; // <
        Rectangle btnPlay  = { 316, barY + 5, 80, 30 }; // PLAY / PAUSE
        Rectangle btnNext  = { 404, barY + 5, 40, 30 }; // >
        Rectangle btnLast  = { 452, barY + 5, 40, 30 }; // >|
        Rectangle btnSpeed = { 500, barY + 5, 60, 30 }; // x1 / x2
        Rectangle btnExit  = { 568, barY + 5, 172, 30 }; // THOAT REPLAY

        bool hFirst = CheckCollisionPointRec(mouse, btnFirst);
        bool hPrev  = CheckCollisionPointRec(mouse, btnPrev);
        bool hPlay  = CheckCollisionPointRec(mouse, btnPlay);
        bool hNext  = CheckCollisionPointRec(mouse, btnNext);
        bool hLast  = CheckCollisionPointRec(mouse, btnLast);
        bool hSpeed = CheckCollisionPointRec(mouse, btnSpeed);
        bool hExit  = CheckCollisionPointRec(mouse, btnExit);

        // Vẽ các nút
        auto DrawBtn = [](Rectangle r, bool hover, const char* label, Color textColor) {
            DrawRectangleRounded(r, 0.2f, 4, hover ? Color{ 200, 95, 35, 255 } : Color{ 75, 50, 40, 255 });
            DrawRectangleRoundedLinesEx(r, 0.2f, 4, 1.0f, hover ? GOLD : Color{ 160, 120, 90, 255 });
            int fontSize = 13;
            float maxTextWidth = r.width - 12.0f;
            while (fontSize > 6 && MeasureTextFx(fontPixel, label, (float)fontSize, 1.0f).x > maxTextWidth) {
                --fontSize;
            }
            Vector2 textSize = MeasureTextFx(fontPixel, label, (float)fontSize, 1.0f);
            GameBeginScissor((int)r.x + 4, (int)r.y + 2, (int)r.width - 8, (int)r.height - 4);
            DrawTextFx(fontPixel, label,
                       { r.x + (r.width - textSize.x) / 2.0f, r.y + (r.height - textSize.y) / 2.0f },
                       (float)fontSize, 1.0f, hover ? WHITE : textColor);
            EndScissorMode();
        };

        DrawBtn(btnFirst, hFirst, "|<", RAYWHITE);
        DrawBtn(btnPrev, hPrev, "<", RAYWHITE);
        DrawBtn(btnPlay, hPlay, autoPlay ? Loc("DỪNG", "PAUSE") : Loc("PHÁT", "PLAY"), autoPlay ? GOLD : GREEN);
        DrawBtn(btnNext, hNext, ">", RAYWHITE);
        DrawBtn(btnLast, hLast, ">|", RAYWHITE);

        const char* speedLabel = speedMode == 2 ? "2X" : "1X";
        DrawBtn(btnSpeed, hSpeed, speedLabel, (speedMode == 2) ? GOLD : RAYWHITE);
        DrawBtn(btnExit, hExit, Loc("THOÁT XEM LẠI [ESC]", "EXIT REPLAY [ESC]"), Color{ 255, 180, 180, 255 });

        GameEndDrawing();

        // XỬ LÝ CLICK CHUỘT VÀO THANH ĐIỀU KHIỂN
        if (mouseReady && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (hFirst) {
                PlaySfxClick();
                autoPlay = false;
                currentStep = 0;
            }
            else if (hPrev) {
                PlaySfxClick();
                autoPlay = false;
                if (currentStep > 0) currentStep--;
            }
            else if (hPlay) {
                PlaySfxClick();
                togglePlayback();
            }
            else if (hNext) {
                PlaySfxClick();
                autoPlay = false;
                if (currentStep < totalMoves) {
                    currentStep++;
                    PlaySfxPlace();
                }
            }
            else if (hLast) {
                PlaySfxClick();
                autoPlay = false;
                currentStep = totalMoves;
            }
            else if (hSpeed) {
                PlaySfxClick();
                speedMode = (speedMode == 1) ? 2 : 1;
            }
            else if (hExit) {
                PlaySfxClick();
                break;
            }
        }
    }
}
