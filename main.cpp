#include "config.h"
#include "View.h"
#include "SoundEffect.h"
#include "Settings.h"
#include "Bot.h"

int main() {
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
