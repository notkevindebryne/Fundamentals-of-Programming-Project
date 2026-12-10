#include "config.h"
#include "View.h"
#include "SoundEffect.h"
#include "Settings.h"
#include "Bot.h"

// Tìm thư mục chứa "assets" (đi ngược lên từ chỗ đặt file .exe) và chuyển vào đó,
// để bấm đúp file .exe trong x64\Debug hay chạy từ Visual Studio đều nạp đúng ảnh, font, nhạc.
static void UseProjectFolder() {
    if (DirectoryExists("assets")) return;
    std::string dir = GetApplicationDirectory();
    for (int up = 0; up < 5 && !dir.empty(); up++) {
        if (DirectoryExists((dir + "assets").c_str())) {
            ChangeDirectory(dir.c_str());
            return;
        }
        // bỏ dấu "\" cuối rồi lên một cấp
        if (dir.back() == '\\' || dir.back() == '/') dir.pop_back();
        size_t cut = dir.find_last_of("\\/");
        if (cut == std::string::npos) break;
        dir = dir.substr(0, cut + 1);
    }
}

int main() {
    UseProjectFolder();
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Caro · Liquid Glass");
    SetWindowMinSize(480, 270);
    InitAudioDevice();
    GlassInit();
    
    // Vô hiệu hóa phím ESC thoát cửa sổ mặc định của Raylib để dùng làm phím Pause/Menu
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    LoadSoundEffects();
    LoadGameAssets();
    LoadSettings(); // Ngôn ngữ, âm thanh, luật, kích thước bàn... của lần chơi trước
    LoadStats();

    // Khởi chạy vòng lặp Menu chính như cấu trúc game cũ
    mainscreen();

    BotCancel();
    SaveSettings();
    UnloadGameAssets();
    UnloadSoundEffects();
    GlassShutdown();
    if (IsAudioDeviceReady()) {
        CloseAudioDevice();
    }
    CloseWindow();
    return 0;
}
