#include "Language.h"

GameLanguage _lang = LANG_VI;

// Danh sách thông tin 6 nhân vật học đường
struct CharInfo {
  const char *nameVI;
  const char *titleVI;
  const char *nameEN;
  const char *titleEN;
};

static const CharInfo CHARACTERS[6] = {
    // 0: Học sinh nữ (Bí thư đoàn năng động, thanh lịch)
    {"HÀ ANH", "Bí Thư Đoàn", "HÀ ANH", "Youth Leader"},

    // 1: Học sinh nam (Lớp trưởng gương mẫu)
    {"MINH KHANG", "Lớp Trưởng", "MINH KHANG", "Class President"},

    // 2: Thầy giáo (Thầy dạy Toán sắc bén, mực thước)
    {"THẦY TUẤN", "Giáo Viên Toán", "MR. TUAN", "Math Teacher"},

    // 3: Cô giáo (Cô giáo dạy Văn dịu dàng, tận tâm)
    {"CÔ MAI", "Cô Giáo Tiếng Anh", "MS. MAI", "English Teacher"},

    // 4: Bác bảo vệ (Bác bảo vệ cổng trường cần mẫn, hiền hậu)
    {"BÁC NAM", "Bảo Vệ Trường", "UNCLE NAM", "Campus Guard"},

    // 5: Cô hiệu trưởng (Cô hiệu trưởng mẫu mực, đáng kính)
    {"CÔ THU HÀ", "Hiệu Trưởng", "MADAM HA", "Principal"}};

void SetLanguage(GameLanguage lang) { _lang = lang; }

void ToggleLanguage() { _lang = (_lang == LANG_VI) ? LANG_EN : LANG_VI; }

const char *GetCharName(int id) {
  if (id < 0 || id >= 6)
    return "???";
  return (_lang == LANG_VI) ? CHARACTERS[id].nameVI : CHARACTERS[id].nameEN;
}

const char *GetCharTitle(int id) {
  if (id < 0 || id >= 6)
    return "???";
  return (_lang == LANG_VI) ? CHARACTERS[id].titleVI : CHARACTERS[id].titleEN;
}
