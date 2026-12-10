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

        GameBeginDrawing();
        DrawBackgroundCover(texMainBackground);

        // 1. Tiêu đề
        UIText(Loc("Chọn nhân vật", "Choose characters"), 480, 18, 26, WHITE, 1);

        // 2. Hai thẻ nhân vật lớn hai bên
        auto drawSide = [&](Rectangle card, const char* header, int ch, bool active, Color accent, unsigned id) {
            bool h = CheckCollisionPointRec(mouse, card);
            float s = GlassSpring(id, h ? 1.02f : 1.0f);
            Rectangle q = UIScaleRect(card, s);
            GlassPanel(q, 30.0f, GLASS_CLEAR);
            float lift = GlassSpring(id + 1u, active ? 1.0f : 0.0f, 260.0f, 22.0f);
            if (lift > 0.01f) GlassStroke(q, 30.0f, 2.5f, Fade(accent, 0.9f * fminf(lift, 1.0f)));
            UIText(header, q.x + q.width * 0.5f, q.y + 14, 13, active ? accent : UI_TEXT2, 1, q.width - 24);
            Rectangle pic = { q.x + 24, q.y + 42, q.width - 48, q.width - 48 };
            DrawImageRounded(texChars[ch], pic, 22.0f);
            GlassStroke(pic, 22.0f, 1.2f, Color{ 255, 255, 255, 60 });
            UIText(GetCharName(ch), q.x + q.width * 0.5f, pic.y + pic.height + 12, 20, WHITE, 1, q.width - 24);
            UIText(GetCharTitle(ch), q.x + q.width * 0.5f, pic.y + pic.height + 42, 13, UI_TEXT2, 1, q.width - 24);
        };
        Rectangle p1Card = { 24, 56, 250, 330 };
        Rectangle p2Card = { SCREEN_WIDTH - 274.0f, 56, 250, 330 };
        drawSide(p1Card, Loc("Người chơi 1 · X", "Player 1 · X"), _player1Char, activePicker == 1, UI_PINK, 0xC5A1u);
        drawSide(p2Card, isBotMode ? Loc("Máy (Bot) · O", "Bot · O") : Loc("Người chơi 2 · O", "Player 2 · O"), _player2Char, activePicker == 2, UI_CYAN, 0xC5A3u);

        // 3. Cột giữa: chọn phe (nút phân đoạn) + thời gian lượt
        Rectangle seg = { 300, 62, 360, 48 };
        Rectangle btnPick1P = { seg.x + 4, seg.y + 4, seg.width * 0.5f - 4, seg.height - 8 };
        Rectangle btnPick2P = { seg.x + seg.width * 0.5f, seg.y + 4, seg.width * 0.5f - 4, seg.height - 8 };
        bool hPick1P = CheckCollisionPointRec(mouse, btnPick1P);
        bool hPick2P = CheckCollisionPointRec(mouse, btnPick2P);
        GlassPanel(seg, 24.0f, GLASS_DARK);
        float kx = GlassSpring(0xC5B0u, activePicker == 1 ? btnPick1P.x : btnPick2P.x, 320.0f, 28.0f);
        Rectangle knob = { kx, btnPick1P.y, btnPick1P.width, btnPick1P.height };
        GlassFill(knob, 20.0f, activePicker == 1 ? Fade(UI_PINK, 0.85f) : Fade(UI_BLUE, 0.85f));
        if (hPick1P && activePicker != 1) GlassFill(btnPick1P, 20.0f, Color{ 255, 255, 255, 30 });
        if (hPick2P && activePicker != 2) GlassFill(btnPick2P, 20.0f, Color{ 255, 255, 255, 30 });
        UIText(Loc("Chọn cho 1P", "Pick for 1P"), btnPick1P.x + btnPick1P.width * 0.5f, btnPick1P.y + 12, 14, WHITE, 1, btnPick1P.width - 12);
        UIText(isBotMode ? Loc("Chọn cho Bot", "Pick for Bot") : Loc("Chọn cho 2P", "Pick for 2P"), btnPick2P.x + btnPick2P.width * 0.5f, btnPick2P.y + 12, 14, WHITE, 1, btnPick2P.width - 12);

        Rectangle timeBox = { 300, 124, 360, 76 };
        GlassPanel(timeBox, 26.0f, GLASS_CLEAR);
        UIText(Loc("Thời gian mỗi lượt", "Time per turn"), 480, timeBox.y + 12, 13, UI_TEXT2, 1);
        Rectangle btnTimePrev = { timeBox.x + 14, timeBox.y + 30, 40, 36 };
        Rectangle btnTimeNext = { timeBox.x + timeBox.width - 54, timeBox.y + 30, 40, 36 };
        bool hTPrev = CheckCollisionPointRec(mouse, btnTimePrev);
        bool hTNext = CheckCollisionPointRec(mouse, btnTimeNext);
        GlassButton(btnTimePrev, "<", 16, hTPrev);
        GlassButton(btnTimeNext, ">", 16, hTNext);
        string timeStr = (_turnTimeLimit > 0) ? (to_string(_turnTimeLimit) + Loc(" giây", " sec")) : Loc("Không giới hạn", "Unlimited");
        UIText(timeStr.c_str(), 480, timeBox.y + 38, 19, WHITE, 1, 240);

        // Gợi ý thao tác
        GlassPanel({ 300, 210, 360, 62 }, 22.0f, GLASS_CLEAR);
        UIText(Loc("Chuột trái: chọn cho phe đang bật", "Left click: pick for the active side"), 480, 221, 12, WHITE, 1, 330);
        UIText(Loc("Chuột phải: chọn nhanh cho 2P / Bot", "Right click: quick pick for 2P / Bot"), 480, 243, 12, WHITE, 1, 330);

        // 4. Khay avatar
        float boxSize = 74.0f;
        float gap = 14.0f;
        float totalRowW = TOTAL_CHARS * boxSize + (TOTAL_CHARS - 1) * gap;
        float startX = (SCREEN_WIDTH - totalRowW) / 2.0f;
        float rowY = 406.0f;
        GlassPanel({ startX - 14, rowY - 12, totalRowW + 28, boxSize + 24 }, 28.0f, GLASS_DARK);

        int hoveredChar = -1;
        for (int i = 0; i < TOTAL_CHARS; i++) {
            Rectangle rBox = { startX + i * (boxSize + gap), rowY, boxSize, boxSize };
            bool h = CheckCollisionPointRec(mouse, rBox);
            if (h) hoveredChar = i;
            float hs = GlassSpring(GlassRectId(rBox, 9), h ? 1.1f : 1.0f);
            rBox = UIScaleRect(rBox, hs);
            DrawImageRounded(texCharAvas[i], rBox, 18.0f);

            auto badge = [&](float bx, float by, const char* txt, Color c) {
                float bw = (float)MeasureText(txt, 10) + 12.0f;
                GlassFill({ bx, by, bw, 18 }, 9.0f, c);
                UIText(txt, bx + bw * 0.5f, by + 4, 10, WHITE, 1);
            };
            if (i == _player1Char) {
                GlassStroke(rBox, 18.0f, 2.5f, UI_PINK);
                badge(rBox.x + 4, rBox.y + 4, "1P", UI_PINK);
            }
            if (i == _player2Char) {
                if (i != _player1Char) GlassStroke(rBox, 18.0f, 2.5f, UI_CYAN);
                const char* t2 = isBotMode ? "CPU" : "2P";
                badge(rBox.x + rBox.width - (float)MeasureText(t2, 10) - 16, rBox.y + rBox.height - 22, t2, UI_BLUE);
            }
            if (i != _player1Char && i != _player2Char) {
                GlassStroke(rBox, 18.0f, h ? 2.0f : 1.0f, h ? Color{ 255, 255, 255, 210 } : Color{ 255, 255, 255, 50 });
            }
        }

        // 5. Nút dưới cột giữa
        Rectangle btnFight = { 300, 290, 360, 56 };
        Rectangle btnBack  = { 390, 356, 180, 34 };
        bool hFight = CheckCollisionPointRec(mouse, btnFight);
        bool hBack  = CheckCollisionPointRec(mouse, btnBack);
        GlassButton(btnFight, Loc("Vào ván đấu  (Enter)", "Start match  (Enter)"), 18, hFight, GLASS_ACCENT);
        GlassButton(btnBack, Loc("Quay lại", "Back"), 13, hBack, GLASS_CLEAR);
        GameEndDrawing();

        if (IsKeyPressed(KEY_ESCAPE)) {
            PlaySfxClick();
            return 0;
        }

        // Xử lý click đổi Time Limit & chọn nhân vật
        if (mouseReady && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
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
                if (activePicker == 1) _player1Char = hoveredChar;
                else _player2Char = hoveredChar;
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

        // Click chuột phải chọn nhanh cho 2P
        if (mouseReady && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && hoveredChar >= 0) {
            PlaySfxClick();
            _player2Char = hoveredChar;
        }

        if (IsKeyPressed(KEY_ENTER)) {
            PlaySfxClick();
            SaveSettings();
            return 1;
        }
    }
    return 0;
}
