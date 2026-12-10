#include "config.h"
#include "View.h"
#include "SoundEffect.h"
#include "Settings.h"
#include "Bot.h"
#include "PixelFx.h"

// Chạy exe từ bất kỳ đâu (double-click trong x64\Debug, lối tắt...) vẫn tìm thấy
// thư mục assets: dò ngược lên tối đa 5 cấp từ thư mục chứa exe.
static void UseProjectFolder() {
    if (DirectoryExists("assets")) return;
    string dir = GetApplicationDirectory();
    for (int up = 0; up < 5 && !dir.empty(); up++) {
        if (DirectoryExists((dir + "assets").c_str())) { ChangeDirectory(dir.c_str()); return; }
        if (dir.back() == '\\' || dir.back() == '/') dir.pop_back();
        size_t cut = dir.find_last_of("\\/");
        if (cut == string::npos) break;
        dir = dir.substr(0, cut + 1);
    }
}

int main() {
    UseProjectFolder();
    LogInit();

    // Cửa sổ co giãn được (camera tự giữ tỉ lệ 16:9), đồng bộ dọc chống xé hình
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "GAME CARO");
    SetWindowMinSize(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
    InitAudioDevice();
    if (!IsAudioDeviceReady()) TraceLog(LOG_WARNING, "Khong mo duoc thiet bi am thanh - choi khong tieng");

    // Vô hiệu hóa phím ESC thoát cửa sổ mặc định của Raylib để dùng làm phím Pause/Menu
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    LoadSettings(); // Ngôn ngữ, âm lượng... của lần chơi trước (cần cho màn hình tải)
    LoadGameAssets(); // có màn hình tải kèm thanh tiến trình
    LoadSoundEffects();
    LoadStats();
    AchLoad();

    if (LogPrevSessionCrashed() && FileExists(SAVE_DIR "/autosave.txt")) {
        ShowToast(Loc("Lần trước game tắt đột ngột - ván dở đã được tự lưu (Tải Game)",
                      "Last session ended abruptly - your match was autosaved (Load Game)"));
    }

    // Khởi chạy vòng lặp Menu chính như cấu trúc game cũ
    mainscreen();

    BotCancel();
    SaveSettings();
    AchSave();
    UnloadGameAssets();
    UnloadSoundEffects();
    if (IsAudioDeviceReady()) {
        CloseAudioDevice();
    }
    CloseWindow();
    LogShutdown();
    return 0;
}
