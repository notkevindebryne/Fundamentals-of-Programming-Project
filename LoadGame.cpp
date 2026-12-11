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
    string selectedPath;
    int currentPage = 0;
    const int ITEMS_PER_PAGE = 5;
    int cursorBlink = 0;

    bool mouseReady = false;

    // Đọc danh sách file 1 lần (và sau khi xoá) thay vì quét ổ đĩa mỗi khung hình
    vector<string> allFiles;
    auto refreshFiles = [&]() {
        allFiles.clear();
        FilePathList files = LoadDirectoryFiles(SAVE_DIR);
        for (unsigned int i = 0; i < files.count; i++) {
            string p = files.paths[i];
            if (p.size() > 4 && p.compare(p.size() - 4, 4, ".txt") == 0) allFiles.push_back(p);
        }
        UnloadDirectoryFiles(files);
        // Ván tự lưu luôn nằm đầu danh sách
        stable_sort(allFiles.begin(), allFiles.end(), [](const string& a, const string& b) {
            bool aa = string(GetFileName(a.c_str())) == "autosave.txt";
            bool bb = string(GetFileName(b.c_str())) == "autosave.txt";
            return aa && !bb;
        });
    };
    refreshFiles();
    double lastRefresh = GetTime();

    while (!WindowShouldClose()) {
        // Làm mới nhẹ mỗi 2 giây phòng khi file được thêm từ ngoài
        if (GetTime() - lastRefresh > 2.0) { refreshFiles(); lastRefresh = GetTime(); }
        cursorBlink++;
        Vector2 mouse = GetGameMousePosition();

        if (!mouseReady && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            mouseReady = true;
        }


        // Lọc theo từ khóa tìm kiếm
        vector<string> filteredFiles;
        string lowerQuery = ToLowerStr(searchQuery);
        for (const auto& path : allFiles) {
            string fname = GetFileName(path.c_str());
            if (lowerQuery.empty() || ToLowerStr(fname).find(lowerQuery) != string::npos) {
                filteredFiles.push_back(path);
            }
        }

        // Đảm bảo trang hiển thị hợp lệ
        int totalItems = (int)filteredFiles.size();
        int totalPages = (totalItems == 0) ? 1 : ((totalItems + ITEMS_PER_PAGE - 1) / ITEMS_PER_PAGE);
        if (currentPage >= totalPages) currentPage = totalPages - 1;
        if (currentPage < 0) currentPage = 0;

        if (!selectedPath.empty() && find(filteredFiles.begin(), filteredFiles.end(), selectedPath) == filteredFiles.end()) selectedPath.clear();

        // BẮT ĐẦU VẼ GIAO DIỆN LOAD GAME
        GameBeginDrawing();
        DrawBackgroundCover(texMainBackground);

        Rectangle panelShadow = { 204, 34, 552, 472 };
        Rectangle panel       = { 200, 30, 552, 472 };
        DrawRectangleRounded(panelShadow, 0.08f, 6, Fade(BLACK, 0.5f));
        DrawRectangleRounded(panel, 0.08f, 6, Color{ 48, 30, 22, 255 });
        DrawRectangleRoundedLinesEx(panel, 0.08f, 6, 2.5f, Color{ 211, 176, 131, 255 });

        // Tiêu đề
        const char* title = Loc("BẢNG CHỌN FILE GAME ĐÃ LƯU", "LOAD SAVED GAME");
        int titleFontSize = FitTextFontSize(title, 22, 10, 520);
        DrawText(title, 200 + (552 - MeasureText(title, titleFontSize)) / 2, 50, titleFontSize, GOLD);

        // THANH TÌM KIẾM (SEARCH BAR)
        Rectangle searchBar = { 235, 88, 410, 36 };
        Rectangle btnClear  = { 650, 88, 70, 36 };

        bool hSearch = CheckCollisionPointRec(mouse, searchBar);
        bool hClear  = CheckCollisionPointRec(mouse, btnClear);

        DrawRectangleRounded(searchBar, 0.2f, 4, searchActive ? Color{ 25, 15, 10, 255 } : Color{ 35, 22, 16, 255 });
        DrawRectangleRoundedLinesEx(searchBar, 0.2f, 4, searchActive ? 2.0f : 1.0f, searchActive ? GOLD : Color{ 160, 120, 90, 255 });

        // Vẽ placeholder hoặc nội dung đang tìm kiếm
        if (searchQuery.empty() && !searchActive) {
            DrawText(Loc("Tìm kiếm file lưu...", "Search save file..."), (int)searchBar.x + 12, (int)searchBar.y + 10, 15, DARKGRAY);
        }
        else {
            string sText = searchQuery;
            if (searchActive && (cursorBlink / 30) % 2 == 0) sText += "_";
            DrawText(sText.c_str(), (int)searchBar.x + 12, (int)searchBar.y + 10, 15, WHITE);
        }

        // Nút xóa tìm kiếm [XOA]
        DrawRectangleRounded(btnClear, 0.2f, 4, hClear ? Color{ 180, 60, 40, 255 } : Color{ 60, 40, 30, 255 });
        DrawRectangleRoundedLinesEx(btnClear, 0.2f, 4, 1.0f, Color{ 211, 176, 131, 255 });
        DrawText(Loc("XÓA", "CLEAR"), (int)btnClear.x + (70 - MeasureText(Loc("XÓA", "CLEAR"), 13)) / 2, (int)btnClear.y + 11, 13, RAYWHITE);

        // Khung danh sách file
        Rectangle listFrame = { 235, 135, 485, 260 };
        DrawRectangleRounded(listFrame, 0.06f, 4, Color{ 30, 18, 14, 255 });
        DrawRectangleRoundedLinesEx(listFrame, 0.06f, 4, 1.5f, Color{ 140, 100, 75, 255 });

        if (filteredFiles.empty()) {
            if (allFiles.empty()) {
                const char* emptyTitle = Loc("(Chưa có file nào được lưu trong thư mục saves/)", "(No save files found in saves/ folder)");
                int emptyTitleSize = FitTextFontSize(emptyTitle, 15, 9, 465);
                DrawText(emptyTitle, 235 + (485 - MeasureText(emptyTitle, emptyTitleSize)) / 2, 235, emptyTitleSize, GRAY);
                const char* emptyHint = Loc("Hãy chơi game và chọn Lưu Ván khi tạm dừng!", "Play a match and choose Save Game when paused!");
                int emptyHintSize = FitTextFontSize(emptyHint, 13, 9, 465);
                DrawText(emptyHint, 235 + (485 - MeasureText(emptyHint, emptyHintSize)) / 2, 265, emptyHintSize, DARKGRAY);
            }
            else {
                const char* noMatch = Loc("(Không tìm thấy file nào phù hợp)", "(No matching save files found)");
                int noMatchSize = FitTextFontSize(noMatch, 15, 9, 465);
                DrawText(noMatch, 235 + (485 - MeasureText(noMatch, noMatchSize)) / 2, 245, noMatchSize, Color{ 255, 160, 100, 255 });
            }
        }
        else {
            int startIdx = currentPage * ITEMS_PER_PAGE;
            int endIdx = startIdx + ITEMS_PER_PAGE;
            if (endIdx > totalItems) endIdx = totalItems;

            for (int i = startIdx; i < endIdx; i++) {
                int rowOffset = i - startIdx;
                Rectangle row = { 245, (float)(145 + rowOffset * 48), 465, 40 };
                bool hRow = CheckCollisionPointRec(mouse, row);
                bool isSelected = (selectedPath == filteredFiles[i]);

                Color rowCol = isSelected ? Color{ 220, 110, 45, 255 } : (hRow ? Color{ 80, 52, 40, 255 } : Color{ 50, 32, 25, 255 });
                DrawRectangleRounded(row, 0.15f, 4, rowCol);
                DrawRectangleRoundedLinesEx(row, 0.15f, 4, 1.0f, isSelected ? GOLD : Color{ 120, 90, 75, 255 });

                string fname = GetFileName(filteredFiles[i].c_str());
                if (fname == "autosave.txt") fname = Loc("[TỰ LƯU] Ván đang dở", "[AUTOSAVE] Unfinished match");
                const char* rowText = TextFormat("%d.  %s", i + 1, fname.c_str());
                int rowFontSize = FitTextFontSize(rowText, 16, 9, (int)row.width - 30);
                DrawText(rowText, 260, (int)(row.y + (row.height - rowFontSize) / 2), rowFontSize, isSelected ? WHITE : RAYWHITE);
            }
        }

        // Điều khiển phân trang (Nếu có nhiều hơn 1 trang)
        if (totalPages > 1) {
            Rectangle btnPrevPage = { 375, 402, 35, 26 };
            Rectangle btnNextPage = { 545, 402, 35, 26 };
            bool hPrev = (currentPage > 0) && CheckCollisionPointRec(mouse, btnPrevPage);
            bool hNext = (currentPage < totalPages - 1) && CheckCollisionPointRec(mouse, btnNextPage);

            DrawRectangleRounded(btnPrevPage, 0.2f, 4, hPrev ? Color{ 200, 90, 40, 255 } : Color{ 60, 40, 30, 255 });
            DrawText("<", (int)btnPrevPage.x + 12, (int)btnPrevPage.y + 5, 16, (currentPage > 0) ? WHITE : GRAY);

            string pageStr = TextFormat(Loc("Trang %d / %d", "Page %d / %d"), currentPage + 1, totalPages);
            DrawText(pageStr.c_str(), 200 + (552 - MeasureText(pageStr.c_str(), 14)) / 2, 407, 14, RAYWHITE);

            DrawRectangleRounded(btnNextPage, 0.2f, 4, hNext ? Color{ 200, 90, 40, 255 } : Color{ 60, 40, 30, 255 });
            DrawText(">", (int)btnNextPage.x + 13, (int)btnNextPage.y + 5, 16, (currentPage < totalPages - 1) ? WHITE : GRAY);
        }

        // Hàng nút dưới: TẢI VÁN, XÓA FILE, QUAY LẠI
        Rectangle btnLoad   = { 235, 438, 160, 44 };
        Rectangle btnDelete = { 405, 438, 140, 44 };
        Rectangle btnBack   = { 555, 438, 165, 44 };

        bool canLoad = !selectedPath.empty();
        bool hLoad   = canLoad && CheckCollisionPointRec(mouse, btnLoad);
        bool hDelete = canLoad && CheckCollisionPointRec(mouse, btnDelete);
        bool hBack   = CheckCollisionPointRec(mouse, btnBack);

        DrawRectangleRounded(btnLoad, 0.15f, 4, canLoad ? (hLoad ? Color{ 220, 110, 45, 255 } : Color{ 85, 60, 48, 255 }) : Color{ 50, 40, 35, 255 });
        DrawRectangleRoundedLinesEx(btnLoad, 0.15f, 4, 1.5f, canLoad ? GOLD : GRAY);
        const char* loadLabel = Loc("TẢI VÁN CHƠI", "LOAD MATCH");
        int loadFontSize = FitTextFontSize(loadLabel, 15, 9, (int)btnLoad.width - 14);
        DrawText(loadLabel, (int)btnLoad.x + ((int)btnLoad.width - MeasureText(loadLabel, loadFontSize)) / 2, (int)btnLoad.y + ((int)btnLoad.height - loadFontSize) / 2, loadFontSize, canLoad ? WHITE : GRAY);

        DrawRectangleRounded(btnDelete, 0.15f, 4, canLoad ? (hDelete ? Color{ 200, 45, 35, 255 } : Color{ 90, 35, 30, 255 }) : Color{ 50, 40, 35, 255 });
        DrawRectangleRoundedLinesEx(btnDelete, 0.15f, 4, 1.5f, canLoad ? Color{ 230, 120, 100, 255 } : GRAY);
        const char* deleteLabel = Loc("XÓA FILE", "DELETE FILE");
        int deleteFontSize = FitTextFontSize(deleteLabel, 14, 9, (int)btnDelete.width - 14);
        DrawText(deleteLabel, (int)btnDelete.x + ((int)btnDelete.width - MeasureText(deleteLabel, deleteFontSize)) / 2, (int)btnDelete.y + ((int)btnDelete.height - deleteFontSize) / 2, deleteFontSize, canLoad ? WHITE : GRAY);

        DrawRectangleRounded(btnBack, 0.15f, 4, hBack ? Color{ 180, 60, 40, 255 } : Color{ 60, 40, 30, 255 });
        DrawRectangleRoundedLinesEx(btnBack, 0.15f, 4, 1.5f, Color{ 211, 176, 131, 255 });
        const char* backLabel = Loc("QUAY LẠI MENU", "BACK TO MENU");
        int backFontSize = FitTextFontSize(backLabel, 15, 9, (int)btnBack.width - 14);
        DrawText(backLabel, (int)btnBack.x + ((int)btnBack.width - MeasureText(backLabel, backFontSize)) / 2, (int)btnBack.y + ((int)btnBack.height - backFontSize) / 2, backFontSize, GOLD);

        GameEndDrawing();

        // XỬ LÝ NHẬP TỪ KHÓA TÌM KIẾM
        if (searchActive) {
            int key = GetCharPressed();
            while (key > 0) {
                if (((key >= 'a' && key <= 'z') || (key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9') || key == '_' || key == '-') && searchQuery.length() < 20) {
                    searchQuery += (char)key;
                    selectedPath.clear();
                    currentPage = 0;
                }
                key = GetCharPressed();
            }
            if (IsKeyPressed(KEY_BACKSPACE)) {
                if (!searchQuery.empty()) {
                    searchQuery.pop_back();
                    selectedPath.clear();
                    currentPage = 0;
                }
            }
        }

        if (IsKeyPressed(KEY_ESCAPE)) {
            PlaySfxClick();
            return;
        }

        // XỬ LÝ CLICK CHUỘT
        if (mouseReady && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (hSearch) {
                PlaySfxClick();
                searchActive = true;
            }
            else {
                searchActive = false;
            }

            if (hClear) {
                PlaySfxClick();
                searchQuery = "";
                selectedPath.clear();
                currentPage = 0;
            }

            // Click chọn hàng file
            int startIdx = currentPage * ITEMS_PER_PAGE;
            int endIdx = startIdx + ITEMS_PER_PAGE;
            if (endIdx > totalItems) endIdx = totalItems;

            for (int i = startIdx; i < endIdx; i++) {
                int rowOffset = i - startIdx;
                Rectangle row = { 245, (float)(145 + rowOffset * 48), 465, 40 };
                if (CheckCollisionPointRec(mouse, row)) {
                    PlaySfxClick();
                    selectedPath = filteredFiles[i];
                }
            }

            // Nút phân trang
            if (totalPages > 1) {
                Rectangle btnPrevPage = { 375, 402, 35, 26 };
                Rectangle btnNextPage = { 545, 402, 35, 26 };
                if (currentPage > 0 && CheckCollisionPointRec(mouse, btnPrevPage)) {
                    PlaySfxClick();
                    currentPage--;
                    selectedPath.clear();
                }
                if (currentPage < totalPages - 1 && CheckCollisionPointRec(mouse, btnNextPage)) {
                    PlaySfxClick();
                    currentPage++;
                    selectedPath.clear();
                }
            }

            // Bấm TẢI VÁN CHƠI
            if (hLoad && canLoad) {
                PlaySfxClick();
                string chosenFile = selectedPath;
                if (loadGameData(chosenFile)) {
                    // Mở lại đúng chế độ đã lưu (đấu Bot hoặc 2 người)
                    if (_botDiff >= 0) PvB(_botDiff, true);
                    else PvP(true);
                }
                else {
                    TraceLog(LOG_WARNING, "File luu loi: %s", chosenFile.c_str());
                    PlaySfxError();
                    ShowToast(Loc("File lưu bị hỏng hoặc không hợp lệ", "Save file is corrupt or invalid"));
                    continue; // ở lại màn hình để chọn file khác
                }
                return;
            }

            // Bấm XÓA FILE
            if (hDelete && canLoad) {
                PlaySfxClick();
                string chosenFile = selectedPath;
                if (remove(chosenFile.c_str()) == 0) ShowToast(Loc("Đã xóa file", "File deleted"));
                else { PlaySfxError(); ShowToast(Loc("Không xóa được file", "Could not delete file")); }
                selectedPath.clear();
                refreshFiles();
            }

            // Bấm QUAY LẠI
            if (hBack) {
                PlaySfxClick();
                return;
            }
        }
    }
}
