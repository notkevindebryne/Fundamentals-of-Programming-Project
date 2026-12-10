#include "SaveGame.h"
#include "Model.h"
#include "View.h"
#include "SoundEffect.h"
#include <string>

bool OpenSaveGameDialog() {
    string fileName = "";
    int maxLen = 5; // Yêu cầu người dùng: Đặt tên tối đa 5 ký tự
    bool savedSuccess = false;
    float successTimer = 0.0f;
    int cursorBlink = 0;

    bool mouseReady = false;

    while (!WindowShouldClose()) {
        cursorBlink++;
        Vector2 mouse = GetGameMousePosition();

        if (!mouseReady && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            mouseReady = true;
        }

        // BẮT ĐẦU VẼ DIALOG LƯU GAME
        GameBeginDrawing();
        drawboard(boardsize);
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.65f));

        Rectangle shadow = { 294, 154, 380, 240 };
        Rectangle panel  = { 290, 150, 380, 240 };
        DrawRectangleRounded(shadow, 0.08f, 6, Fade(BLACK, 0.5f));
        DrawRectangleRounded(panel, 0.08f, 6, Color{ 48, 30, 22, 255 });
        DrawRectangleRoundedLinesEx(panel, 0.08f, 6, 2.5f, Color{ 211, 176, 131, 255 });

        if (savedSuccess) {
            DrawText(Loc("ĐÃ LƯU THÀNH CÔNG!", "SAVED SUCCESSFULLY!"), 290 + (380 - MeasureText(Loc("ĐÃ LƯU THÀNH CÔNG!", "SAVED SUCCESSFULLY!"), 20)) / 2, 210, 20, GREEN);
            string fullSaved = "File: saves/" + fileName + ".txt";
            DrawText(fullSaved.c_str(), 290 + (380 - MeasureText(fullSaved.c_str(), 16)) / 2, 255, 16, RAYWHITE);
            GameEndDrawing();

            successTimer += GetFrameTime();
            if (successTimer >= 1.0f) {
                return true;
            }
            continue;
        }

        // Tiêu đề
        DrawText(Loc("LƯU VÁN ĐẤU", "SAVE MATCH"), 290 + (380 - MeasureText(Loc("LƯU VÁN ĐẤU", "SAVE MATCH"), 22)) / 2, 175, 22, GOLD);
        DrawText(Loc("Nhập tên file (Tối đa 5 ký tự):", "Enter file name (Max 5 chars):"), 290 + (380 - MeasureText(Loc("Nhập tên file (Tối đa 5 ký tự):", "Enter file name (Max 5 chars):"), 14)) / 2, 212, 14, LIGHTGRAY);

        // Khung nhập văn bản
        Rectangle inputBox = { 340, 240, 210, 44 };
        DrawRectangleRounded(inputBox, 0.15f, 4, Color{ 25, 15, 10, 255 });
        DrawRectangleRoundedLinesEx(inputBox, 0.15f, 4, 1.5f, GOLD);

        // Chuỗi đang gõ + con trỏ nhấp nháy
        string displayText = fileName;
        if ((cursorBlink / 30) % 2 == 0) {
            displayText += "_";
        }
        DrawText(displayText.c_str(), (int)inputBox.x + 15, (int)inputBox.y + 13, 20, WHITE);

        // Đuôi mở rộng ".txt"
        DrawText(".txt", (int)inputBox.x + (int)inputBox.width + 10, (int)inputBox.y + 15, 18, Color{ 180, 150, 120, 255 });

        // Bộ đếm ký tự
        char countStr[32];
        sprintf(countStr, "%d/5", (int)fileName.length());
        DrawText(countStr, 290 + (380 - MeasureText(countStr, 13)) / 2, 292, 13, (fileName.length() == 5) ? Color{ 255, 160, 50, 255 } : DARKGRAY);

        // Nút Lưu và Hủy
        Rectangle btnSave   = { 320, 325, 150, 42 };
        Rectangle btnCancel = { 490, 325, 150, 42 };

        bool canSave = !fileName.empty();
        bool hSave = canSave && CheckCollisionPointRec(mouse, btnSave);
        bool hCancel = CheckCollisionPointRec(mouse, btnCancel);

        DrawRectangleRounded(btnSave, 0.15f, 4, canSave ? (hSave ? Color{ 220, 110, 45, 255 } : Color{ 75, 50, 40, 255 }) : Color{ 50, 40, 35, 255 });
        DrawRectangleRoundedLinesEx(btnSave, 0.15f, 4, 1.5f, canSave ? GOLD : GRAY);
        DrawText(Loc("LƯU [ENTER]", "SAVE [ENTER]"), (int)btnSave.x + (150 - MeasureText(Loc("LƯU [ENTER]", "SAVE [ENTER]"), 15)) / 2, (int)btnSave.y + 14, 15, canSave ? WHITE : GRAY);

        DrawRectangleRounded(btnCancel, 0.15f, 4, hCancel ? Color{ 180, 60, 40, 255 } : Color{ 60, 40, 30, 255 });
        DrawRectangleRoundedLinesEx(btnCancel, 0.15f, 4, 1.5f, Color{ 211, 176, 131, 255 });
        DrawText(Loc("HỦY [ESC]", "CANCEL [ESC]"), (int)btnCancel.x + (150 - MeasureText(Loc("HỦY [ESC]", "CANCEL [ESC]"), 15)) / 2, (int)btnCancel.y + 14, 15, GOLD);

        GameEndDrawing();

        // XỬ LÝ NHẬP PHÍM KÝ TỰ BÀN PHÍM
        int key = GetCharPressed();
        while (key > 0) {
            // Chỉ nhận chữ cái thường/hoa, chữ số hoặc dấu gạch dưới
            if (((key >= 'a' && key <= 'z') || (key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9') || key == '_') && (int)fileName.length() < maxLen) {
                fileName += (char)key;
            }
            key = GetCharPressed();
        }

        // Phím Backspace để xóa ký tự
        if (IsKeyPressed(KEY_BACKSPACE)) {
            if (!fileName.empty()) {
                fileName.pop_back();
            }
        }

        // Phím Enter để lưu
        if (IsKeyPressed(KEY_ENTER) && canSave) {
            PlaySfxClick();
            if (saveGameData(fileName + ".txt")) {
                savedSuccess = true;
            }
        }

        // Phím Escape để hủy
        if (IsKeyPressed(KEY_ESCAPE)) {
            PlaySfxClick();
            return false;
        }

        // Click chuột
        if (mouseReady && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (hSave && canSave) {
                PlaySfxClick();
                if (saveGameData(fileName + ".txt")) {
                    savedSuccess = true;
                }
            }
            if (hCancel) {
                PlaySfxClick();
                return false;
            }
        }
    }
    return false;
}
