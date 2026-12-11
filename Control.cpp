#include "Control.h"
#include "Model.h"
#include "View.h"
#include "Timer.h"
#include "Bot.h"
#include "MusicPlayer.h"
#include "Replay.h"
#include "SoundEffect.h"
#include "PixelFx.h"
#include <cmath>

bool gUsedUndo = false; // ván hiện tại có dùng Đi lại không (thành tích "Không hối tiếc")

// Hiệu ứng khi đặt quân: tia lửa pixel theo màu phe + tự lưu ván dở
static void OnStonePlaced(int r, int c, bool isX) {
    Vector2 center = { (float)BOARD_OFFSET_X + c * CELL_SIZE + CELL_SIZE * 0.5f,
                       (float)BOARD_OFFSET_Y + r * CELL_SIZE + CELL_SIZE * 0.5f };
    FxEmitBurst(center, isX ? Color{ 255, 120, 60, 255 } : Color{ 90, 170, 255, 255 }, 10, 120.0f, 3.0f);
    FxShake(0.08f);
}

static void AutoSave() {
    if (_winner == 2) {
        if (!saveGameData("autosave.txt")) TraceLog(LOG_WARNING, "Tu luu that bai");
    }
}

static bool HandleGameOverFlow() {
    while (true) {
        int choice = askcontinue();
        if (choice == 'R') {
            RunReplayMatch(_moveHistory, _winner, winCells, _player1Char, _player2Char);
            StartScreenFade();
            continue; // Sau khi xem Replay xong, mở lại popup hỏi chơi tiếp hay thoát
        }
        else if (choice == 'Y') {
            startgame();
            StartScreenFade();
            return true;
        }
        else {
            exitgame();
            return false;
        }
    }
}

void startgame() {
    BotCancel();
    gBotThinking = false;
    resetdata();
    ResetGameClock();
    gUsedUndo = false;
    FxClear();
}

void exitgame() {
    BotCancel();
    gBotThinking = false;
    resetdata();
}

void moveright() {
    if (_X < boardsize - 1) _X++;
}

void moveleft() {
    if (_X > 0) _X--;
}

void moveup() {
    if (_Y > 0) _Y--;
}

void movedown() {
    if (_Y < boardsize - 1) _Y++;
}

void moveto(int direction) {
    if (direction == KEY_A || direction == KEY_LEFT) moveleft();
    else if (direction == KEY_D || direction == KEY_RIGHT) moveright();
    else if (direction == KEY_W || direction == KEY_UP) moveup();
    else if (direction == KEY_S || direction == KEY_DOWN) movedown();
}

// Ô bàn cờ dưới con chuột (dùng floor để vùng ngoài mép trái/trên không bị tính là ô 0)
static bool MouseCell(Vector2 mouse, int& row, int& col) {
    col = (int)floorf((mouse.x - BOARD_OFFSET_X) / (float)CELL_SIZE);
    row = (int)floorf((mouse.y - BOARD_OFFSET_Y) / (float)CELL_SIZE);
    return col >= 0 && col < boardsize && row >= 0 && row < boardsize;
}

// Vòng lặp chung cho cả 2 chế độ
// botMode = true: Người (X) đấu Bot (O)
static void RunMatch(bool botMode, bool resume) {
    if (!resume) {
        startgame();
    }
    else {
        BotCancel();
        gBotThinking = false;
        ResetGameClock(); // Đặt lại đồng hồ ván và đồng hồ lượt khi tải ván đã lưu
        gUsedUndo = false;
        FxClear();
    }
    StartScreenFade();
    ShowToast(Loc("U: Đi lại | R: Đi tới | ESC: Tạm dừng",
                  "U: Undo | R: Redo | ESC: Pause"));

    // Ván đã lưu đã kết thúc sẵn -> hỏi luôn chơi tiếp / xem lại
    if (resume && _winner != 2) {
        if (!HandleGameOverFlow()) return;
    }

    bool mouseReady = false;
    double botStartTime = 0.0;

    while (!WindowShouldClose()) {
        bool humanTurn = !(botMode && !_turn);

        if (humanTurn) UpdateClock();
        else UpdateMatchClockOnly(); // Không trừ giờ lượt trong lúc Bot nghĩ

        Vector2 mouse = GetGameMousePosition();

        // Đợi người dùng nhả chuột sau khi bấm vào menu thì mới cho phép click đánh cờ
        if (!mouseReady && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            mouseReady = true;
        }
        bool click = mouseReady && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

        // Bấm ESC để mở màn hình tạm dừng
        if (InputPressed(KEY_ESCAPE)) {
            int choice = pausescreen();
            mouseReady = false;
            if (choice == 2 && exitconfirmscreen()) {
                BotCancel();
                gBotThinking = false;
                remove(SAVE_DIR "/autosave.txt"); // thoát có chủ đích (đã được hỏi lưu)
                exitgame();
                return;
            }
            continue;
        }

        int gameEnd = 2; // != 2 khi ván vừa kết thúc trong khung hình này

        if (humanTurn) {
            // Hết giờ lượt -> bên còn lại thắng
            if (gTurnOn && gTurnLeftSec <= 0.0f) {
                _winner = _turn ? -1 : 1;
                winCells.clear();
                ShowToast(Loc("Hết giờ!", "Time's up!"));
                gameEnd = finish(_winner);
            }

            int mouseRow = -1, mouseCol = -1;
            bool onBoard = MouseCell(mouse, mouseRow, mouseCol);

            // Chỉ cập nhật con trỏ theo chuột khi chuột thực sự di chuyển,
            // để phím mũi tên / WASD không bị chuột "kéo ngược" lại mỗi khung hình
            Vector2 md = GetMouseDelta();
            if (onBoard && (md.x != 0.0f || md.y != 0.0f)) {
                _X = mouseCol;
                _Y = mouseRow;
            }

            // Giữ phím để di chuyển liên tục; tay cầm dùng D-pad
            if (InputPressed(KEY_W) || InputPressed(KEY_UP)) moveup();
            if (InputPressed(KEY_S) || InputPressed(KEY_DOWN)) movedown();
            if (InputPressed(KEY_A) || InputPressed(KEY_LEFT)) moveleft();
            if (InputPressed(KEY_D) || InputPressed(KEY_RIGHT)) moveright();

            if (gameEnd == 2) {
                // ĐI LẠI (U)
                if (InputPressed(KEY_U) || (click && CheckCollisionPointRec(mouse, GetGameButtonRect(0)))) {
                    if (undoMove(botMode)) { PlaySfxClick(); ResetTurnTimer(); gUsedUndo = true; AutoSave(); }
                    else { PlaySfxError(); ShowToast(Loc("Không còn nước để đi lại", "Nothing to undo")); }
                }
                // ĐI TỚI (R)
                else if (InputPressed(KEY_R) || (click && CheckCollisionPointRec(mouse, GetGameButtonRect(1)))) {
                    if (redoMove(botMode)) { PlaySfxClick(); PlaySfxPlace(); ResetTurnTimer(); AutoSave(); }
                    else { PlaySfxError(); ShowToast(Loc("Không có nước để đi tới", "Nothing to redo")); }
                }
                // ĐẦU HÀNG (có hỏi xác nhận)
                else if (click && CheckCollisionPointRec(mouse, GetGameButtonRect(2))) {
                    PlaySfxClick();
                    if (confirmdialog("BẠN CHẮC CHẮN ĐẦU HÀNG?", "REALLY RESIGN?")) {
                        _winner = _turn ? -1 : 1; // Bên đang đến lượt đầu hàng -> Đối phương thắng
                        winCells.clear();
                        gameEnd = finish(_winner);
                    }
                    mouseReady = false;
                }
                // ĐÁNH CỜ: Enter/Space hoặc click trái lên bàn cờ
                else if (InputPressed(KEY_ENTER) || InputPressed(KEY_SPACE) || (click && onBoard)) {
                    int r = (click && onBoard) ? mouseRow : _Y;
                    int c = (click && onBoard) ? mouseCol : _X;
                    bool isX = _turn;
                    if (checkboard(r, c) != 0) {
                        _X = c;
                        _Y = r;
                        PlaySfxPlace();
                        OnStonePlaced(r, c, isX);
                        ResetTurnTimer();
                        gameEnd = finish(testboard());
                        if (gameEnd == 2) AutoSave();
                        if (gameEnd == 2 && botMode) botStartTime = GetTime();
                    }
                    else if (_a[r][c].c != 0) {
                        PlaySfxError(); // ô đã có quân
                    }
                }
            }
        }
        else {
            // LƯỢT CỦA BOT: tính trên luồng riêng, cửa sổ vẫn mượt
            if (!gBotThinking) {
                gBotThinking = true;
                botStartTime = GetTime();
                BotStart(-1, _botDiff);
            }
            else {
                int r, c;
                // Giữ tối thiểu 0.35s để nước Bot không "giật" ngay lập tức
                if (GetTime() - botStartTime >= 0.35 && BotPoll(r, c)) {
                    gBotThinking = false;
                    if (r < 0 || r >= boardsize || c < 0 || c >= boardsize || _a[r][c].c != 0) {
                        // Dự phòng: chọn ô trống đầu tiên
                        r = -1;
                        for (int i = 0; i < boardsize && r < 0; i++)
                            for (int j = 0; j < boardsize; j++)
                                if (_a[i][j].c == 0) { r = i; c = j; break; }
                    }
                    if (r >= 0 && checkboard(r, c) != 0) {
                        _X = c;
                        _Y = r;
                        PlaySfxPlace();
                        OnStonePlaced(r, c, false);
                        ResetTurnTimer();
                        gameEnd = finish(testboard());
                        if (gameEnd == 2) AutoSave();
                    }
                }
            }
        }

        if (gameEnd != 2) {
            gBotThinking = false;
            if (!HandleGameOverFlow()) return;
            mouseReady = false;
            continue;
        }

        GameBeginDrawing();
        drawboard(boardsize);
        GameEndDrawing();
    }
    BotCancel();
}

void PvP(bool resume) {
    _botDiff = -1; // Đánh dấu đang ở chế độ PvP để hiển thị đúng nhãn NGUOI CHOI 2
    RunMatch(false, resume);
}

void PvB(int diff, bool resume) {
    _botDiff = diff;
    RunMatch(true, resume);
}
