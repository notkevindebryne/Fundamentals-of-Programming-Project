#include "config.h"
#include "View.h"
#include "SoundEffect.h"
#include "Settings.h"
#include "Bot.h"

int main() {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "GAME CARO");
    InitAudioDevice();
    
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
    if (IsAudioDeviceReady()) {
        CloseAudioDevice();
    }
    CloseWindow();
    return 0;
}
