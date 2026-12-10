#include "Replay.h"
#include "View.h"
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

void RunReplayMatch(const vector<CellPos>& historyMoves, int winner, const vector<CellPos>& winLine, int p1Char, int p2Char) {
    int totalMoves = (int)historyMoves.size();
    int currentStep = 0; // Bắt đầu xem từ đầu ván đấu
    bool autoPlay = true; // Mặc định tự động phát các nước đi
    float playTimer = 0.0f;
    float stepInterval = 0.8f; // 0.8s mỗi nước đi ở tốc độ x1
    int speedMode = 1; // 1: x1, 2: x2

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
            float currentInterval = (speedMode == 2) ? 0.35f : 0.8f;
            if (playTimer >= currentInterval) {
                playTimer = 0.0f;
                if (currentStep < totalMoves) {
                    currentStep++;
                    PlaySfxPlace();
                }
                else {
                    autoPlay = false; // Đã chạy đến hết ván
                }
            }
        }

        // Phím tắt điều khiển
        if (IsKeyPressed(KEY_SPACE)) {
            autoPlay = !autoPlay;
            playTimer = 0.0f;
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
                tempBoard[r][c] = 0;
            }
        }
        for (int i = 0; i < currentStep; i++) {
            int r = historyMoves[i].r;
            int c = historyMoves[i].c;
            if (r >= 0 && r < boardsize && c >= 0 && c < boardsize) {
                tempBoard[r][c] = (i % 2 == 0) ? 1 : -1;
            }
        }

        int lastR = (currentStep > 0) ? historyMoves[currentStep - 1].r : -1;
        int lastC = (currentStep > 0) ? historyMoves[currentStep - 1].c : -1;

        // BẮT ĐẦU VẼ GIAO DIỆN REPLAY
        GameBeginDrawing();
        DrawBackgroundCover(texBackground);

        // Tiêu đề nhỏ trên cùng
        const char* titleStr = Loc("Xem lại trận đấu", "Match replay");
        float tw = (float)MeasureText(titleStr, 13);
        GlassPanel({ 480.0f - tw * 0.5f - 22.0f, 4.0f, tw + 44.0f, 28.0f }, 14.0f, GLASS_CLEAR);
        UIText(titleStr, 480, 11, 13, WHITE, 1);

        // Thẻ hai người chơi (giống màn chơi)
        auto drawCard = [&](Rectangle card, const char* header, int ch, bool active, bool won, Color accent) {
            GlassPanel(card, 26.0f, GLASS_CLEAR);
            float lift = GlassSpring(GlassRectId(card, 9), active ? 1.0f : 0.0f, 260.0f, 20.0f);
            if (lift > 0.01f) GlassStroke(card, 26.0f, 2.0f, Fade(accent, 0.85f * fminf(lift, 1.0f)));
            UIText(header, card.x + card.width * 0.5f, card.y + 13, 12, active ? accent : UI_TEXT2, 1, card.width - 24);
            Rectangle art = { card.x + 20, card.y + 40, card.width - 40, card.width - 40 };
            if (ch >= 0 && ch < TOTAL_CHARS && texChars[ch].id > 0) {
                DrawImageRounded(texChars[ch], art, 18.0f);
                GlassStroke(art, 18.0f, 1.2f, Color{ 255, 255, 255, 60 });
            }
            UIText(GetCharName(ch), card.x + card.width * 0.5f, art.y + art.height + 10, 19, WHITE, 1, card.width - 24);
            UIText(GetCharTitle(ch), card.x + card.width * 0.5f, art.y + art.height + 38, 12, UI_TEXT2, 1, card.width - 24);
            if (won) {
                Rectangle pill = { card.x + 44, card.y + card.height - 46, card.width - 88, 30 };
                GlassFill(pill, 15.0f, Fade(accent, 0.85f));
                UIText(Loc("Thắng", "Winner"), pill.x + pill.width * 0.5f, pill.y + 8, 13, WHITE, 1);
            }
        };
        Rectangle p1Card = { 14, 34, 208, 330 };
        Rectangle p2Card = { 738, 34, 208, 330 };
        bool isP1Active = (currentStep < totalMoves && currentStep % 2 == 0);
        bool isP2Active = (currentStep < totalMoves && currentStep % 2 == 1);
        drawCard(p1Card, Loc("Người chơi 1 · X", "Player 1 · X"), p1Char, isP1Active, winner == 1, UI_PINK);
        drawCard(p2Card, (_botDiff >= 0) ? Loc("Máy (Bot) · O", "Bot · O") : Loc("Người chơi 2 · O", "Player 2 · O"), p2Char, isP2Active, winner == -1, UI_CYAN);

        // BÀN CỜ
        Rectangle boardPlate = {
            (float)BOARD_OFFSET_X - 22.0f,
            (float)BOARD_OFFSET_Y - 22.0f,
            (float)(boardsize * CELL_SIZE) + 36.0f,
            (float)(boardsize * CELL_SIZE) + 36.0f
        };
        GlassPanel(boardPlate, 24.0f, GLASS_DARK);
        for (int i = 0; i <= boardsize; i++) {
            Color lc = (i == 0 || i == boardsize) ? Color{ 255, 255, 255, 70 } : Color{ 255, 255, 255, 34 };
            DrawLineEx({ (float)BOARD_OFFSET_X, (float)(BOARD_OFFSET_Y + i * CELL_SIZE) }, { (float)(BOARD_OFFSET_X + boardsize * CELL_SIZE), (float)(BOARD_OFFSET_Y + i * CELL_SIZE) }, 1.0f, lc);
            DrawLineEx({ (float)(BOARD_OFFSET_X + i * CELL_SIZE), (float)BOARD_OFFSET_Y }, { (float)(BOARD_OFFSET_X + i * CELL_SIZE), (float)(BOARD_OFFSET_Y + boardsize * CELL_SIZE) }, 1.0f, lc);
        }
        for (int i = 0; i < boardsize; i++) {
            for (int j = 0; j < boardsize; j++) {
                int val = tempBoard[i][j];
                if (val == 0) continue;
                DrawStone({ (float)BOARD_OFFSET_X + j * CELL_SIZE + 2, (float)BOARD_OFFSET_Y + i * CELL_SIZE + 2, (float)CELL_SIZE - 4, (float)CELL_SIZE - 4 }, val);
            }
        }
        if (lastR >= 0 && lastC >= 0) {
            GlassStroke({ (float)BOARD_OFFSET_X + lastC * CELL_SIZE + 2, (float)BOARD_OFFSET_Y + lastR * CELL_SIZE + 2, (float)CELL_SIZE - 4, (float)CELL_SIZE - 4 }, 8.0f, 1.8f, UI_YELLOW);
        }
        if (currentStep == totalMoves && winLine.size() >= 5) {
            CellPos firstCell = winLine.front();
            CellPos lastCell = winLine.back();
            Vector2 pStart = { (float)BOARD_OFFSET_X + firstCell.c * CELL_SIZE + CELL_SIZE * 0.5f, (float)BOARD_OFFSET_Y + firstCell.r * CELL_SIZE + CELL_SIZE * 0.5f };
            Vector2 pEnd   = { (float)BOARD_OFFSET_X + lastCell.c * CELL_SIZE + CELL_SIZE * 0.5f,   (float)BOARD_OFFSET_Y + lastCell.r * CELL_SIZE + CELL_SIZE * 0.5f };
            Color wc = (winner == 1) ? UI_PINK : UI_CYAN;
            for (const auto& pos : winLine) {
                float cx = (float)BOARD_OFFSET_X + pos.c * CELL_SIZE + CELL_SIZE * 0.5f;
                float cy = (float)BOARD_OFFSET_Y + pos.r * CELL_SIZE + CELL_SIZE * 0.5f;
                DrawCircleGradient(Vector2{ cx, cy }, (float)CELL_SIZE * 0.75f, Fade(wc, 0.4f), Fade(wc, 0.0f));
            }
            DrawLineEx(pStart, pEnd, 5.0f, Fade(wc, 0.9f));
            DrawLineEx(pStart, pEnd, 2.0f, WHITE);
        }

        // BẢNG ĐIỀU KHIỂN: cột trái (bước + tua), cột phải (phát, tốc độ, thoát)
        Rectangle stepBox  = { 14, 378, 208, 52 };
        Rectangle btnFirst = { 14, 442, 46, 52 };
        Rectangle btnPrev  = { 68, 442, 46, 52 };
        Rectangle btnNext  = { 122, 442, 46, 52 };
        Rectangle btnLast  = { 176, 442, 46, 52 };
        Rectangle btnPlay  = { 738, 378, 208, 52 };
        Rectangle btnSpeed = { 738, 442, 100, 52 };
        Rectangle btnExit  = { 846, 442, 100, 52 };

        bool hFirst = CheckCollisionPointRec(mouse, btnFirst);
        bool hPrev  = CheckCollisionPointRec(mouse, btnPrev);
        bool hPlay  = CheckCollisionPointRec(mouse, btnPlay);
        bool hNext  = CheckCollisionPointRec(mouse, btnNext);
        bool hLast  = CheckCollisionPointRec(mouse, btnLast);
        bool hSpeed = CheckCollisionPointRec(mouse, btnSpeed);
        bool hExit  = CheckCollisionPointRec(mouse, btnExit);

        GlassPanel(stepBox, 26.0f, GLASS_CLEAR);
        UIText(TextFormat(Loc("Nước %d / %d", "Move %d / %d"), currentStep, totalMoves), stepBox.x + stepBox.width * 0.5f, stepBox.y + 9, 15, WHITE, 1);
        Rectangle prog = { stepBox.x + 24, stepBox.y + 36, stepBox.width - 48, 5 };
        GlassFill(prog, 2.5f, Color{ 255, 255, 255, 40 });
        float pr = totalMoves > 0 ? (float)currentStep / (float)totalMoves : 0.0f;
        float prs = GlassSpring(0x9E91A7u, pr, 260.0f, 26.0f);
        if (prs > 0.001f) GlassFill({ prog.x, prog.y, prog.width * fminf(prs, 1.0f), prog.height }, 2.5f, UI_BLUE);

        GlassButton(btnFirst, "|<", 15, hFirst);
        GlassButton(btnPrev, "<", 15, hPrev);
        GlassButton(btnNext, ">", 15, hNext);
        GlassButton(btnLast, ">|", 15, hLast);
        GlassButton(btnPlay, autoPlay ? Loc("Tạm dừng  (Space)", "Pause  (Space)") : Loc("Phát  (Space)", "Play  (Space)"), 15, hPlay, GLASS_ACCENT);
        GlassButton(btnSpeed, (speedMode == 2) ? "2x" : "1x", 15, hSpeed, speedMode == 2 ? GLASS_LIGHT : GLASS_CLEAR);
        GlassButton(btnExit, Loc("Thoát", "Exit"), 15, hExit, hExit ? GLASS_DANGER : GLASS_CLEAR, hExit ? WHITE : Color{ 255, 130, 120, 255 });

        Rectangle hotR = { 0, 0, 0, 0 };
        Rectangle all[7] = { btnFirst, btnPrev, btnNext, btnLast, btnPlay, btnSpeed, btnExit };
        for (auto& r : all) if (CheckCollisionPointRec(mouse, r)) hotR = r;
        GlassSelection(0x9E91A8u, hotR.width > 0 ? hotR : btnPlay, 26.0f, hotR.width > 0);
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
                autoPlay = !autoPlay;
                playTimer = 0.0f;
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
