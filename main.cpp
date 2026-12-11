#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#define NOMINMAX
#include <windows.h>

#include <filesystem>

#include "config.h"
#include "View.h"
#include "SoundEffect.h"
#include "Settings.h"
#include "Bot.h"
#include "PixelFx.h"

// Dùng đường dẫn UTF-16 của exe để tìm assets kể cả trong thư mục có dấu.
static bool UseProjectFolder() {
    namespace fs = std::filesystem;
    std::wstring executable(32768, L'\0');
    const DWORD length = GetModuleFileNameW(nullptr, executable.data(),
                                           static_cast<DWORD>(executable.size()));
    std::error_code error;
    if (length > 0 && length < executable.size()) {
        executable.resize(length);
        for (fs::path folder = fs::path(executable).parent_path(); !folder.empty();) {
            if (fs::is_directory(folder / L"assets", error)) {
                fs::current_path(folder, error);
                if (!error) return true;
            }
            if (folder == folder.root_path()) break;
            folder = folder.parent_path();
        }
    }
    return fs::is_directory(L"assets", error);
}

int main() {
    if (!UseProjectFolder()) {
        std::cerr << "Caro game could not find its assets directory. Extract the entire ZIP before running.\n";
        return EXIT_FAILURE;
    }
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
    LogInfo("Da nap xong tai nguyen, mo menu chinh");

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
