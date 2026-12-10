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
    double t0 = GetTime();

    while (!WindowShouldClose()) {
        cursorBlink++;
        Vector2 mouse = GetGameMousePosition();

        if (!mouseReady && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            mouseReady = true;
        }

        Rectangle panel     = { 280, 130, 400, 290 };
        Rectangle inputBox  = { 320, 236, 260, 56 };
        Rectangle btnSave   = { 310, 340, 165, 56 };
        Rectangle btnCancel = { 485, 340, 165, 56 };
        bool canSave = !fileName.empty();
        bool hSave = canSave && CheckCollisionPointRec(mouse, btnSave);
        bool hCancel = CheckCollisionPointRec(mouse, btnCancel);

        GameBeginDrawing();
        drawboard(boardsize);
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(Color{ 6, 6, 18, 255 }, 0.32f));
        GlassPanel(UIScaleRect(panel, UIPopScale(t0)), 30.0f, GLASS_CLEAR);

        if (savedSuccess) {
            DrawCircleV({ 480, 220 }, 30, Fade(UI_GREEN, 0.9f));
            DrawLineEx({ 466, 221 }, { 476, 231 }, 5.0f, WHITE);
            DrawLineEx({ 476, 231 }, { 495, 210 }, 5.0f, WHITE);
            UIText(Loc("Đã lưu ván đấu", "Game saved"), 480, 268, 22, WHITE, 1);
            string fullSaved = "saves/" + fileName + ".txt";
            UIText(fullSaved.c_str(), 480, 306, 14, UI_TEXT2, 1);
            GameEndDrawing();
            successTimer += GetFrameTime();
            if (successTimer >= 1.0f) return true;
            continue;
        }

        UIText(Loc("Lưu ván đấu", "Save game"), 480, 154, 24, WHITE, 1);
        UIText(Loc("Đặt tên file (tối đa 5 ký tự)", "File name (up to 5 characters)"), 480, 198, 13, UI_TEXT2, 1);

        GlassPanel(inputBox, 22.0f, GLASS_DARK);
        GlassStroke(inputBox, 22.0f, 2.0f, Fade(UI_BLUE, 0.9f));
        string displayText = fileName;
        if ((cursorBlink / 30) % 2 == 0) displayText += "|";
        UIText(displayText.c_str(), inputBox.x + 20, inputBox.y + 16, 20, WHITE);
        UIText(".txt", inputBox.x + inputBox.width + 12, inputBox.y + 18, 16, UI_TEXT2);
        UIText(TextFormat("%d/5", (int)fileName.length()), inputBox.x + inputBox.width - 16, inputBox.y + 20, 12,
               (fileName.length() == 5) ? UI_ORANGE : UI_TEXT2, 2);

        GlassButton(btnSave, Loc("Lưu  (Enter)", "Save  (Enter)"), 16, hSave, canSave ? GLASS_ACCENT : GLASS_CLEAR, canSave ? UI_TEXT : Color{ 255, 255, 255, 110 });
        GlassButton(btnCancel, Loc("Hủy  (Esc)", "Cancel  (Esc)"), 16, hCancel);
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
