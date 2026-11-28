#pragma once
#define _CRT_SECURE_NO_WARNINGS
// [SỬA] windows.h tự tạo 2 macro tên "min" và "max". Chúng đè lên hàm std::min, std::max
// của C++ và làm thư viện <algorithm> báo lỗi biên dịch. NOMINMAX bảo windows.h đừng tạo 2 macro đó.
// Dòng này BẮT BUỘC phải đứng TRƯỚC #include <windows.h>.
#define NOMINMAX

#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <algorithm>
#include <chrono>
#include <windows.h>
#include <mmsystem.h>   // [MỚI] Âm thanh: PlaySound, mciSendString (thư viện winmm)
#include <conio.h>

using namespace std;

// ==========================================
// CÁC HẰNG SỐ CẤU HÌNH BÀN CỜ VÀ GIAO DIỆN
// ==========================================
// [SỬA] Dùng const int thay cho #define.
// #define chỉ là "tìm và thay chữ": #define left 36 sẽ biến MỌI chữ "left" phía sau
// thành 36 (kể cả std::left của C++), gây lỗi rất khó tìm.
// const int là một hằng số thật, có kiểu dữ liệu, trình biên dịch kiểm tra được.
const int boardsize = 12;   // Kích thước bàn cờ (12x12 ô)
const int BOARD_LEFT = 36;  // Tọa độ X (cột) bắt đầu vẽ bàn cờ trên console
const int BOARD_TOP = 3;    // Tọa độ Y (dòng) bắt đầu vẽ bàn cờ trên console
const int SAVE_SLOTS = 10;  // [SỬA] Số slot lưu game: 10 (file save1.txt ... save10.txt), xem bằng thanh cuộn
const int KEY_UNDO = 'U';   // [MỚI] Phím đi lại (Undo)
const int KEY_HINT = 'H';   // [MỚI] Phím gợi ý nước đi
const int KEY_TIMEOUT = -2; // [MỚI] Mã đặc biệt: waitkey() trả về khi người chơi hết giờ
const int CMD_CLICK = -3;   // [MỚI] Mã đặc biệt: người chơi vừa click chuột TRÁI (vị trí lưu ở _mouseX, _mouseY)
const int CMD_NONE = -4;    // [MỚI] Mã đặc biệt: hiện chưa có phím / click nào
const int CMD_WHEELUP = -5;   // [MỚI] Lăn con lăn chuột lên
const int CMD_WHEELDOWN = -6; // [MỚI] Lăn con lăn chuột xuống
const int CMD_HOVER = -7;     // [MỚI] Rê chuột sang ô khác (vị trí lưu ở _mouseX, _mouseY)

// [MỚI] Các hiệu ứng âm thanh. enum = danh sách hằng số tự đánh số 0, 1, 2, ...
// (thứ tự phải khớp với mảng tên file SFX_FILES trong Sound.cpp)
enum SoundEffect {
    SFX_MOVE,      // Di chuyển trong menu
    SFX_SELECT,    // Chọn mục menu
    SFX_PLACE_X,   // Đánh quân X
    SFX_PLACE_O,   // Đánh quân O
    SFX_ERROR,     // Thao tác không hợp lệ (ô đã có quân, ...)
    SFX_UNDO,      // Đi lại
    SFX_HINT,      // Gợi ý
    SFX_TICK,      // Đồng hồ sắp hết giờ
    SFX_WIN,       // Thắng
    SFX_LOSE,      // Thua (khi chơi với máy)
    SFX_DRAW,      // Hòa
    SFX_COUNT      // Số lượng hiệu ứng (luôn để cuối)
};

// [MỚI] Màu dùng chung. Console chỉ có 16 ô màu (số 0..15), nhưng applytheme() đã ĐỔI
// màu thật của từng ô sang bảng màu neon hoàng hôn:
//  0 tím đêm (nền)   1 tím than      2 xanh neon     3 tím neon     4 đen tím (bóng cây)
//  5 tím hoàng hôn   6 hổ phách      7 trắng hồng    8 tím mờ       9 cam hoàng hôn
// 10 cyan neon      11 xanh nhạt    12 hồng neon    13 hồng tím    14 vàng nắng   15 trắng
const int COLOR_FRAME = 3;    // Khung, đường viền
const int COLOR_TEXT = 7;     // Chữ thường
const int COLOR_DIM = 8;      // Chữ phụ, gợi ý
const int COLOR_TITLE = 14;   // Tiêu đề
const int COLOR_X = 12;       // Quân X
const int COLOR_O = 10;       // Quân O

// ==========================================
// CÁC BIẾN TOÀN CỤC TRẠNG THÁI TRÒ CHƠI
// ==========================================
extern bool _turn;       // Lượt chơi hiện tại: true = Lượt người chơi 1 (X), false = Lượt người chơi 2 (O)
extern int _command;     // Mã phím điều khiển cuối cùng người chơi vừa bấm
extern int _X, _Y;       // Tọa độ con trỏ hiện tại trên màn hình console
extern int _botlevel;    // [MỚI] Chế độ chơi: 0 = 2 người; 1 = Bot Dễ; 2 = Bot Thường; 3 = Bot Khó
extern int _mouseX, _mouseY; // [MỚI] Vị trí (cột, dòng) của lần click chuột trái gần nhất

// ==========================================
// CÁC BIẾN CÀI ĐẶT (SETTINGS)
// ==========================================
extern bool _sound;      // [SỬA] Bật/tắt hiệu ứng âm thanh (tiếng đánh cờ, menu...)
extern bool _music;      // [MỚI] Bật/tắt nhạc nền
extern int _volume;      // Âm lượng nhạc nền (0 đến 100%)
extern bool _neon;       // [MỚI] Bật/tắt hiệu ứng neon chớp (chữ tiêu đề, thanh sáng menu)
extern bool _block2ends; // Luật chơi: true = áp dụng luật chặn 2 đầu (5 con bị chặn 2 đầu không thắng)
extern int _keyup, _keydown, _keyleft, _keyright, _keyenter; // Mã phím điều khiển di chuyển và đánh dấu cờ
extern int _timelimit;  // [MỚI] Giới hạn thời gian mỗi lượt (giây), 0 = không giới hạn

// ==========================================
// CÁC CẤU TRÚC DỮ LIỆU (STRUCTS)
// ==========================================
// Cấu trúc biểu diễn một ô trên bàn cờ
struct _point {
    int x; // Tọa độ X của ô trên màn hình console
    int y; // Tọa độ Y của ô trên màn hình console
    int c; // Trạng thái ô cờ: 0 = ô trống, 1 = quân X, -1 = quân O
};

// Cấu trúc lưu vị trí ô cờ theo chỉ số ma trận bàn cờ (hàng r, cột c)
struct CellPos {
    int r; // Chỉ số hàng (row: 0 -> boardsize - 1)
    int c; // Chỉ số cột (column: 0 -> boardsize - 1)
};

extern _point _a[boardsize][boardsize]; // Ma trận lưu thông tin toàn bộ bàn cờ 12x12
extern vector<CellPos> winCells;        // Danh sách lưu tọa độ 5 ô cờ chiến thắng để tạo hiệu ứng nhấp nháy
extern vector<CellPos> _history;        // [MỚI] Lịch sử nước đi theo thứ tự (dùng cho Undo)
extern int _stats[4][3];                // [MỚI] Thống kê: _stats[chế độ][0 = X/Bạn thắng, 1 = O/Máy thắng, 2 = hòa]

// ===================================================
// KHAI BÁO CÁC HÀM GIAO DIỆN & HIỂN THỊ (VIEW)
// ===================================================
// [SỬA] Quy tắc chung của các màn hình (screen): khi người dùng thoát ra thì hàm
// chỉ cần "return". Màn hình gọi nó (màn hình cha) sẽ tự vẽ lại chính mình.
// Các màn hình KHÔNG được gọi ngược lại mainscreen(), vì làm vậy sẽ gây đệ quy chồng chất.
void fix_window();                      // Cố định kích cỡ cửa sổ console, vô hiệu hóa nút phóng to và kéo giãn viền
void fix_screen();                      // Đặt kích thước buffer và khung hình console về chuẩn 120 cột x 30 dòng
void setcolor(int text, int bg = 0);    // Thay đổi màu chữ (text) và màu nền (bg) trong console
void showcursor(bool visible);          // Ẩn (false) hoặc hiện (true) con trỏ nhấp nháy trên console
void wineffect(int winner);             // Tạo hiệu ứng nhấp nháy nổi bật 5 ô cờ chiến thắng
void drawboard(int psize);              // Vẽ khung lưới bàn cờ kích thước psize x psize lên màn hình
void redrawchess();                     // Vẽ lại toàn bộ quân cờ X và O đã đánh lên bàn cờ
void drawmainscreen();                  // Vẽ giao diện menu chính của trò chơi
void mainscreen();                      // Vòng lặp menu chính (return = thoát chương trình)
void newgamescreen();                   // Màn hình chọn chế độ chơi mới (Vs Bạn bè / Vs Máy)
void loadgamescreen();                  // Màn hình chọn slot để tải ván cờ đã lưu
void drawslot(int slot, int y, bool choosing); // Vẽ 1 slot trong danh sách lưu/tải
int pausescreen();                      // Menu tạm dừng ván cờ khi người chơi bấm phím ESC (trả về 1: Tiếp tục, 2: Thoát)
void exitconfirmscreen();               // Menu hỏi có lưu ván cờ (vào slot 1-3) trước khi thoát hay không
bool PvBscreen();                       // Màn hình chọn độ khó Bot. Trả về true nếu đã chơi, false nếu bấm ESC quay lại
void settingscreen();                   // Màn hình cài đặt (danh sách cuộn được)
int finish(int winner);                 // Hiển thị thông báo kết quả ván cờ (thắng/thua/hòa) và hiệu ứng
int askcontinue();                      // Hiển thị lời nhắc người chơi có muốn tiếp tục ván mới (Y/N)
void gotoXY(int x, int y);              // Di chuyển con trỏ console tới vị trí (x, y)
void drawbigtitle(int y, int phase = 0, bool dim = false); // Vẽ chữ "CARO" lớn (5 dòng). phase: dịch màu, dim: đèn tắt
void clearscreen();                     // [MỚI] Xóa màn hình (thay cho system("cls")) + quên trạng thái hiệu ứng neon
void neontick();                        // [MỚI] Gọi liên tục lúc chờ phím: làm chữ neon chớp, thanh sáng nhấp nháy
void neontitle(int x, int y, const string& text); // [MỚI] In tiêu đề màn hình và cho nó chớp như biển neon
void movearrow(int startX, int startY, int step, int preoption, int option, int barwidth = 0, int barrestore = COLOR_TEXT); // Dời dấu ">" + thanh sáng
void setbar(int x, int y, int width, int restore = COLOR_TEXT); // [MỚI] Đặt thanh sáng neon tại dòng y (restore: màu chữ khi thanh rời đi)
void enablevt();                        // [MỚI] Bật mã màu ANSI (true color) để Windows Terminal cũng hiện màu neon
void drawgamebuttons(int hovered);      // [MỚI] Vẽ các nút bấm trong bảng thông tin (hovered: nút đang rê chuột, -1 = không)
int gamebuttonat(int x, int y);         // [MỚI] (x, y) trúng nút nào: 0 = Đi lại, 1 = Gợi ý, 2 = Tạm dừng, -1 = không
void drawscrollbar(int x, int y, int height, int total, int visible, int first); // [MỚI] Vẽ thanh cuộn dọc
int slotpicker(bool saving);            // [MỚI] Màn hình chọn slot (cuộn được). Trả về slot (0..9) hoặc -1
void creditscreen();                    // [MỚI] Màn hình Credits chữ chạy
void drawframe(int x, int y, int w, int h, int color); // [MỚI] Vẽ khung chữ nhật viền đôi
void coverscreen();                     // [MỚI] Màn hình bìa hoàng hôn neon, chờ bấm phím / click
void applytheme();                      // [MỚI] Đổi bảng 16 màu của console sang màu neon + đặt font Consolas
void drawbanner(int result);            // [MỚI] Bảng kết quả kiểu neon trong khung thông tin (thắng / thua / hòa)
void drawpalm(int x, int y, bool mirror, int color); // [MỚI] Vẽ cây dừa (mirror = lật ngang)
void drawsun(int cx, int horizon, int R);              // [MỚI] Vẽ mặt trời lặn có sọc ngang
void drawgrid(int x1, int x2, int horizon, int bottom, int phase); // [MỚI] Vẽ chân trời + lưới mặt đất phối cảnh
void drawstars(int y1, int y2, int count);             // [MỚI] Rắc sao lên bầu trời
string padright(const string& s, int width); // [MỚI] Thêm khoảng trắng bên phải cho đủ độ rộng width
string botlevelname(int level);         // [MỚI] Tên mức độ: 1 -> "De", 2 -> "Thuong", 3 -> "Kho"
void drawgameinfo();                    // [MỚI] Vẽ bảng thông tin bên phải bàn cờ (chế độ, luật, lượt, tỉ số)
void drawclock(int elapsed);            // [MỚI] Vẽ đồng hồ của lượt hiện tại (elapsed = số giây đã trôi qua)
void showmessage(const string& text, int color); // [MỚI] Hiện 1 dòng thông báo trong bảng thông tin
void blinkcell(int r, int c);           // [MỚI] Nhấp nháy 1 ô (dùng cho gợi ý nước đi)
int clickedoption(int startY, int step, int total, int height = 1); // [MỚI] Click trúng mục menu thứ mấy (0 = không trúng)
bool rulescreen();                      // [MỚI] Màn hình chọn luật (Chặn 2 đầu / Tự do). false = bấm ESC
void statscreen();                      // [MỚI] Màn hình Thống kê kết quả

// ===================================================
// KHAI BÁO CÁC HÀM XỬ LÝ DỮ LIỆU & LOGIC (MODEL)
// ===================================================
void resetdata();                       // Khởi tạo/đặt lại dữ liệu bàn cờ về trạng thái ban đầu
int testboard();                        // Thuật toán kiểm tra thắng, thua, hòa hoặc trận đấu đang tiếp tục
int checkboard(int pX, int pY);         // Ghi nhận nước cờ mới tại vị trí (pX, pY) vào ma trận dữ liệu
bool saveGameData(const string& filename); // Ghi trạng thái ván cờ hiện tại ra file văn bản
bool loadGameData(const string& filename); // Đọc và khôi phục trạng thái ván cờ từ file văn bản
string slotFileName(int slot);          // [MỚI] Tên file của slot: 0 -> "save1.txt", 1 -> "save2.txt", ...
bool peekSlot(int slot, bool& turn, int& moves, int& level, string& when); // Xem trước slot: lượt, số nước, chế độ, giờ lưu
bool deleteSlot(int slot);              // [MỚI] Xóa file của 1 slot
void loadsettings();                    // [MỚI] Đọc cài đặt từ settings.txt
void savesettings();                    // [MỚI] Ghi cài đặt ra settings.txt
bool undomove();                        // [MỚI] Gỡ nước đi cuối cùng. false nếu không còn nước nào
void recordstat(int result);            // [MỚI] Cộng kết quả ván (1, -1, 0) vào thống kê của chế độ hiện tại
void loadstats();                       // [MỚI] Đọc thống kê từ file stats.txt
void savestats();                       // [MỚI] Ghi thống kê ra file stats.txt

// ===================================================
// KHAI BÁO CÁC HÀM ĐIỀU KHIỂN & LUỒNG CHƠI (CONTROL)
// ===================================================
void setupinput();                      // [MỚI] Bật nhận chuột cho cửa sổ console, tắt chế độ bôi đen (Quick Edit)
int pollinput();                        // [MỚI] Lấy 1 sự kiện phím/chuột nếu có, không đứng chờ (CMD_NONE nếu chưa có)
int readkey(bool allowhover = false);   // Chờ phím / click. allowhover = true: trả cả CMD_HOVER khi rê chuột
void flushinput();                      // [MỚI] Xóa hết phím/click đang chờ (bấm dồn lúc máy đang nghĩ)
bool screentocell(int sx, int sy, int& r, int& c); // [MỚI] Đổi tọa độ màn hình -> ô (r, c) trên bàn cờ
void startgame();                       // Khởi tạo và bắt đầu một ván chơi mới
void exitgame();                        // Xóa màn hình và kết thúc ván chơi
void moveright();                       // Di chuyển con trỏ sang phải 1 ô cờ
void moveleft();                        // Di chuyển con trỏ sang trái 1 ô cờ
void moveup();                          // Di chuyển con trỏ lên trên 1 ô cờ
void movedown();                        // Di chuyển con trỏ xuống dưới 1 ô cờ
void moveto(int direction);             // Xử lý di chuyển theo phím điều hướng người chơi vừa bấm
void playgame(bool resume);             // [MỚI] Vòng lặp chính của 1 ván (dùng chung cho 2 người và chơi với Bot)
void PvP();                             // Bắt đầu ván mới chế độ 2 người
void PvB(int level);                    // [MỚI] Bắt đầu ván mới chơi với Bot (level 1..3)

// ===================================================
// BOT (Bot.cpp)
// ===================================================
void botmove(int level, int& r, int& c); // [MỚI] Tính nước đi của Bot (quân O), trả về hàng r, cột c

// ===================================================
// ÂM THANH (Sound.cpp)
// ===================================================
void initsound();                       // [MỚI] Mở nhạc nền (music\bgm.mp3) và phát nếu Sound đang ON
void updatemusic();                     // [MỚI] Áp dụng Sound ON/OFF và Volume cho nhạc nền
void closesound();                      // [MỚI] Đóng nhạc nền khi thoát
bool hasmusic();                        // [MỚI] Có file nhạc nền không
void playsfx(int type);                 // [MỚI] Phát hiệu ứng SFX_... (nếu Sound đang ON)
void suggestmove(int player, int& r, int& c); // [MỚI] Gợi ý nước tốt nhất cho player (1 = X, -1 = O)
