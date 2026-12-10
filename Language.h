#pragma once

enum GameLanguage {
    LANG_VI = 0, // Tiếng Việt
    LANG_EN = 1  // Tiếng Anh (English)
};

extern GameLanguage _lang;

// Hàm chuyển đổi ngôn ngữ hiển thị
void SetLanguage(GameLanguage lang);
void ToggleLanguage();

// Hàm trả về chuỗi tương ứng theo ngôn ngữ hiện tại
inline const char* Loc(const char* vi, const char* en) {
    return (_lang == LANG_VI) ? vi : en;
}

// Lấy thông tin nhân vật theo ngôn ngữ hiện tại
const char* GetCharName(int id);
const char* GetCharTitle(int id);
