#include "config.h"

// ==================================================================
//                     ÂM THANH (thư viện winmm của Windows)
// ==================================================================
// winmm có sẵn trong mọi máy Windows, không cần cài thêm. Ta dùng 2 hàm:
//  - mciSendStringA: "ra lệnh bằng chữ" cho trình phát nhạc của Windows (MCI).
//    Dùng cho NHẠC NỀN: phát được mp3, lặp lại, chỉnh âm lượng, tạm dừng.
//  - PlaySoundA: phát nhanh 1 file .wav ngắn. Dùng cho HIỆU ỨNG (đánh cờ, chọn menu...).
// Hai loại chạy song song: hiệu ứng phát đè lên nhạc nền được.
//
// Visual Studio: dòng #pragma dưới đây tự thêm thư viện winmm.lib khi build.
// g++ (MinGW): phải thêm "-lwinmm" vào lệnh build (đã có trong build.bat).
#ifdef _MSC_VER
#pragma comment(lib, "winmm.lib")
#endif

static bool _musicloaded = false;   // Đã mở được file nhạc nền chưa
static bool _musicplaying = false;  // Nhạc nền đang phát hay đang dừng

// Tên file của từng hiệu ứng, theo đúng thứ tự enum SFX_... trong config.h
static const char* SFX_FILES[] = {
	"sounds\\move.wav", "sounds\\select.wav", "sounds\\place_x.wav", "sounds\\place_o.wav",
	"sounds\\error.wav", "sounds\\undo.wav", "sounds\\hint.wav", "sounds\\tick.wav",
	"sounds\\win.wav", "sounds\\lose.wav", "sounds\\draw.wav"
};

// Kiểm tra file có tồn tại không (mở thử để đọc)
static bool fileexists(const char* path) {
	ifstream f(path);
	return f.is_open();
}

/**
 * @brief [MỚI] Mở file nhạc nền khi game khởi động, rồi phát (nếu Music đang ON).
 * - Tìm lần lượt: music\bgm.mp3, music\bgm.wav. Không có file nào thì game vẫn chạy, chỉ không có nhạc.
 * - "type mpegvideo": dùng bộ phát đa năng của Windows, đọc được mp3, wav, wma...
 * - "alias bgm": đặt tên tắt "bgm" để các lệnh sau gọi cho gọn.
 */
void initsound() {
	const char* candidates[] = { "music\\bgm.mp3", "music\\bgm.wav" };
	for (const char* path : candidates) {
		if (!fileexists(path)) continue;
		string cmd = string("open \"") + path + "\" type mpegvideo alias bgm";
		if (mciSendStringA(cmd.c_str(), NULL, 0, NULL) == 0) {   // Trả về 0 nghĩa là thành công
			_musicloaded = true;
			break;
		}
	}
	updatemusic();
}

/**
 * @brief [MỚI] Cho biết đã có nhạc nền chưa (để màn hình bìa nhắc người chơi chép file nhạc vào).
 */
bool hasmusic() {
	return _musicloaded;
}

/**
 * @brief [MỚI] Áp dụng cài đặt Music (bật/tắt) và Music Volume cho nhạc nền. Gọi lại mỗi khi đổi 2 cài đặt này.
 * - Volume trong game là 0..100, còn MCI dùng 0..1000 nên nhân 10.
 * - "play bgm repeat": phát và tự lặp lại khi hết bài. Đang tạm dừng thì phát tiếp từ chỗ cũ.
 */
void updatemusic() {
	if (!_musicloaded) return;
	string vol = "setaudio bgm volume to " + to_string(_volume * 10);
	mciSendStringA(vol.c_str(), NULL, 0, NULL);

	if (_music && _volume > 0 && !_musicplaying) {
		mciSendStringA("play bgm repeat", NULL, 0, NULL);
		_musicplaying = true;
	}
	else if ((!_music || _volume == 0) && _musicplaying) {
		mciSendStringA("pause bgm", NULL, 0, NULL);
		_musicplaying = false;
	}
}

/**
 * @brief [MỚI] Đóng nhạc nền khi thoát game.
 */
void closesound() {
	if (_musicloaded) mciSendStringA("close bgm", NULL, 0, NULL);
	_musicloaded = _musicplaying = false;
}

/**
 * @brief [MỚI] Phát 1 hiệu ứng âm thanh (không chờ phát xong, game chạy tiếp ngay).
 * - SND_FILENAME: tham số đầu là tên file.
 * - SND_ASYNC: phát "nền", hàm trả về ngay. Hiệu ứng mới sẽ cắt hiệu ứng cũ đang phát dở.
 * - SND_NODEFAULT: thiếu file thì im lặng, không phát tiếng "ding" mặc định của Windows.
 * @param type Một giá trị SFX_... (xem config.h)
 */
void playsfx(int type) {
	if (!_sound) return;
	if (type < 0 || type >= SFX_COUNT) return;
	PlaySoundA(SFX_FILES[type], NULL, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
}
