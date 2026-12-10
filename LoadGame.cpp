#include "LoadGame.h"
#include "Model.h"
#include "View.h"
#include "Control.h"
#include "MusicPlayer.h"
#include "SoundEffect.h"
#include <algorithm>
#include <cctype>

// Chuyển chuỗi về chữ thường để so sánh không phân biệt hoa thường
static string ToLowerStr(const string& str) {
    string res = str;
    for (char& c : res) {
        c = (char)tolower((unsigned char)c);
    }
    return res;
}

static int FitTextFontSize(const char* text, int maxSize, int minSize, int maxWidth) {
    int fontSize = maxSize;
    while (fontSize > minSize && MeasureText(text, fontSize) > maxWidth) {
        --fontSize;
    }
    return fontSize;
}

void OpenLoadGameScreen() {
    if (!DirectoryExists(SAVE_DIR)) {
        MakeDirectory(SAVE_DIR);
    }

    string searchQuery = "";
    bool searchActive = false;
    int selectedIdx = -1;
    int cursorBlink = 0;
    bool mouseReady = false;
    double t0 = GetTime();
    const unsigned SCROLL_ID = 0x10AD5u;
    const float ROW_H = 58.0f;

    while (!WindowShouldClose()) {
        cursorBlink++;
        Vector2 mouse = GetGameMousePosition();
        if (!mouseReady && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) mouseReady = true;

        // Đọc danh sách file trong saves/
        FilePathList files = LoadDirectoryFiles(SAVE_DIR);
        vector<string> allFiles;
        for (unsigned int i = 0; i < files.count; i++) {
            string p = files.paths[i];
            if (p.find(".txt") != string::npos) allFiles.push_back(p);
        }
        UnloadDirectoryFiles(files);

        // Lọc theo từ khóa
        vector<string> filteredFiles;
        string lowerQuery = ToLowerStr(searchQuery);
        for (const auto& path : allFiles) {
            string fname = GetFileName(path.c_str());
            if (lowerQuery.empty() || ToLowerStr(fname).find(lowerQuery) != string::npos) filteredFiles.push_back(path);
        }
        int totalItems = (int)filteredFiles.size();
        if (selectedIdx >= totalItems) selectedIdx = -1;

        Rectangle panel     = { 170, 16, 620, 508 };
        Rectangle searchBar = { 200, 76, 440, 48 };
        Rectangle btnClear  = { 650, 76, 110, 48 };
        Rectangle view      = { 200, 136, 560, 290 };
        Rectangle btnLoad   = { 200, 446, 200, 56 };
        Rectangle btnDelete = { 410, 446, 160, 56 };
        Rectangle btnBack   = { 580, 446, 180, 56 };

        bool hSearch = CheckCollisionPointRec(mouse, searchBar);
        bool hClear  = CheckCollisionPointRec(mouse, btnClear);
        bool canLoad = (selectedIdx >= 0 && selectedIdx < totalItems);
        bool hLoad   = canLoad && CheckCollisionPointRec(mouse, btnLoad);
        bool hDelete = canLoad && CheckCollisionPointRec(mouse, btnDelete);
        bool hBack   = CheckCollisionPointRec(mouse, btnBack);

        GameBeginDrawing();
        DrawBackgroundCover(texMainBackground);
        GlassPanel(UIScaleRect(panel, UIPopScale(t0)), 32.0f, GLASS_CLEAR);
        UIText(Loc("Tải ván đã lưu", "Load a saved game"), 480, 30, 24, WHITE, 1);

        // Ô tìm kiếm
        GlassPanel(searchBar, 24.0f, searchActive ? GLASS_LIGHT : GLASS_DARK);
        if (searchActive) GlassStroke(searchBar, 24.0f, 2.0f, Fade(UI_BLUE, 0.9f));
        // biểu tượng kính lúp
        DrawRing({ searchBar.x + 26, searchBar.y + 22 }, 6.5f, 8.5f, 0, 360, 24, UI_TEXT2);
        DrawLineEx({ searchBar.x + 32, searchBar.y + 28 }, { searchBar.x + 37, searchBar.y + 33 }, 2.5f, UI_TEXT2);
        if (searchQuery.empty() && !searchActive) {
            UIText(Loc("Tìm theo tên file...", "Search by file name..."), searchBar.x + 48, searchBar.y + 15, 15, UI_TEXT2);
        } else {
            string sText = searchQuery;
            if (searchActive && (cursorBlink / 30) % 2 == 0) sText += "|";
            UIText(sText.c_str(), searchBar.x + 48, searchBar.y + 15, 15, WHITE);
        }
        GlassButton(btnClear, Loc("Xóa chữ", "Clear"), 14, hClear);

        // Danh sách file: cuộn bằng con lăn hoặc kéo thanh cuộn
        GlassPanel(view, 24.0f, GLASS_DARK);
        float contentH = 16.0f + totalItems * ROW_H;
        float off = GlassScrollBegin(SCROLL_ID, view, contentH);
        int hotRow = -1;
        if (filteredFiles.empty()) {
            if (allFiles.empty()) {
                UIText(Loc("Chưa có ván nào được lưu", "No saved games yet"), 480, view.y + 110, 17, WHITE, 1);
                UIText(Loc("Khi đang chơi, bấm ESC rồi chọn Thoát ván để lưu", "While playing, press ESC and quit to save"), 480, view.y + 144, 12, UI_TEXT2, 1, 520);
            } else {
                UIText(Loc("Không tìm thấy file phù hợp", "No matching files"), 480, view.y + 126, 16, UI_ORANGE, 1);
            }
        }
        for (int i = 0; i < totalItems; i++) {
            Rectangle row = { view.x + 10, view.y + 10 + i * ROW_H - off, view.width - 36, ROW_H - 8 };
            if (row.y + row.height < view.y || row.y > view.y + view.height) continue;
            bool hRow = CheckCollisionPointRec(mouse, row) && CheckCollisionPointRec(mouse, view);
            if (hRow) hotRow = i;
            if (selectedIdx == i) GlassFill(row, 16.0f, Color{ 10, 132, 255, 150 });
            // biểu tượng tài liệu
            Rectangle doc = { row.x + 14, row.y + 11, 22, 28 };
            GlassFill(doc, 5.0f, Color{ 255, 255, 255, 200 });
            for (int k = 0; k < 3; k++) DrawRectangleRec({ doc.x + 5, doc.y + 8 + k * 6.0f, 12, 2 }, Color{ 30, 40, 70, 200 });
            string fname = GetFileName(filteredFiles[i].c_str());
            UIText(fname.c_str(), row.x + 52, row.y + 8, 16, WHITE, 0, row.width - 140);
            UIText(TextFormat(Loc("Ván lưu số %d", "Save #%d"), i + 1), row.x + 52, row.y + 30, 11, selectedIdx == i ? Color{ 255, 255, 255, 210 } : UI_TEXT2);
        }
        if (totalItems > 0) {
            int sel = hotRow >= 0 ? hotRow : selectedIdx;
            Rectangle target = sel >= 0 ? Rectangle{ view.x + 10, view.y + 10 + sel * ROW_H - off, view.width - 36, ROW_H - 8 } : Rectangle{ view.x + 10, view.y + 10, view.width - 36, ROW_H - 8 };
            GlassSelection(0x10AD6u, target, 16.0f, hotRow >= 0 && hotRow != selectedIdx);
        }
        GlassScrollEnd(SCROLL_ID, view, contentH);

        // Nút dưới
        GlassButton(btnLoad, Loc("Tải ván", "Load"), 17, hLoad, canLoad ? GLASS_ACCENT : GLASS_CLEAR, canLoad ? UI_TEXT : Color{ 255, 255, 255, 110 });
        GlassButton(btnDelete, Loc("Xóa file", "Delete"), 15, hDelete, hDelete ? GLASS_DANGER : GLASS_CLEAR,
                    canLoad ? (hDelete ? WHITE : Color{ 255, 130, 120, 255 }) : Color{ 255, 255, 255, 110 });
        GlassButton(btnBack, Loc("Quay lại", "Back"), 15, hBack);
        GameEndDrawing();

        // Gõ từ khóa
        if (searchActive) {
            int key = GetCharPressed();
            while (key > 0) {
                if (((key >= 'a' && key <= 'z') || (key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9') || key == '_' || key == '-') && searchQuery.length() < 20) {
                    searchQuery += (char)key;
                    selectedIdx = -1;
                    GlassScrollTo(SCROLL_ID, 0.0f);
                }
                key = GetCharPressed();
            }
            if (IsKeyPressed(KEY_BACKSPACE) && !searchQuery.empty()) {
                searchQuery.pop_back();
                selectedIdx = -1;
            }
        }
        // Phím mũi tên chọn file, tự cuộn tới
        if (!searchActive && totalItems > 0) {
            int prev = selectedIdx;
            if (IsKeyPressed(KEY_DOWN)) selectedIdx = (selectedIdx < 0) ? 0 : (selectedIdx + 1 < totalItems ? selectedIdx + 1 : selectedIdx);
            if (IsKeyPressed(KEY_UP)) selectedIdx = (selectedIdx <= 0) ? 0 : selectedIdx - 1;
            if (selectedIdx != prev) {
                float rowTop = 10 + selectedIdx * ROW_H;
                if (rowTop < off) GlassScrollTo(SCROLL_ID, rowTop - 10);
                else if (rowTop + ROW_H > off + view.height) GlassScrollTo(SCROLL_ID, rowTop + ROW_H - view.height + 6);
            }
        }

        if (IsKeyPressed(KEY_ESCAPE)) {
            PlaySfxClick();
            if (searchActive) { searchActive = false; continue; }
            return;
        }

        bool doLoad = canLoad && IsKeyPressed(KEY_ENTER);

        if (mouseReady && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !GlassScrollDragging(SCROLL_ID)) {
            if (hSearch) { PlaySfxClick(); searchActive = true; }
            else searchActive = false;

            if (hClear) {
                PlaySfxClick();
                searchQuery = "";
                selectedIdx = -1;
            }
            if (hotRow >= 0 && mouse.x < view.x + view.width - 22) {
                PlaySfxClick();
                if (selectedIdx == hotRow && GetTime() - 0.0 > 0) {
                    // bấm lần 2 vào file đang chọn = tải luôn
                    static double lastClick = 0.0;
                    if (GetTime() - lastClick < 0.4) doLoad = true;
                    lastClick = GetTime();
                } else {
                    selectedIdx = hotRow;
                }
            }
            if (hLoad && canLoad) doLoad = true;
            if (hDelete && canLoad) {
                PlaySfxClick();
                remove(filteredFiles[selectedIdx].c_str());
                ShowToast(Loc("Đã xóa file", "File deleted"));
                selectedIdx = -1;
            }
            if (hBack) { PlaySfxClick(); return; }
        }

        if (doLoad && canLoad) {
            PlaySfxClick();
            string chosenFile = filteredFiles[selectedIdx];
            if (loadGameData(chosenFile)) {
                if (_botDiff >= 0) PvB(_botDiff, true);
                else PvP(true);
            } else {
                ShowToast(Loc("Không đọc được file", "Could not read file"));
            }
            return;
        }
    }
}