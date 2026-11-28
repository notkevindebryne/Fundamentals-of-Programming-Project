#include "config.h"
#include <cmath>   // cos, sin cho hiệu ứng pháo hoa

/**
 * @brief Cố định kích thước cửa sổ Console (tắt nút phóng to và viền kéo giãn).
 */
void fix_window() {
	HWND consolewindow = GetConsoleWindow();
	LONG_PTR style = GetWindowLongPtr(consolewindow, GWL_STYLE);
	style = style & ~WS_MAXIMIZEBOX & ~WS_THICKFRAME;
	SetWindowLongPtr(consolewindow, GWL_STYLE, style);
}

/**
 * @brief Cố định buffer và cửa sổ Console ở 120 cột x 30 dòng.
 */
void fix_screen() {
	HANDLE fixcreen = GetStdHandle(STD_OUTPUT_HANDLE);
	COORD size = { (SHORT)120, (SHORT)30 };
	SetConsoleScreenBufferSize(fixcreen, size);
	SMALL_RECT windowsize = { 0, 0, (SHORT)(size.X - 1), (SHORT)(size.Y - 1) };
	SetConsoleWindowInfo(fixcreen, TRUE, &windowsize);
}

/**
 * @brief Di chuyển con trỏ Console đến tọa độ (x, y).
 */
void gotoXY(int x, int y) {
	COORD pos = { (SHORT)x,(SHORT)y };
	HANDLE currentscreen = GetStdHandle(STD_OUTPUT_HANDLE);
	SetConsoleCursorPosition(currentscreen, pos);
}

// [MỚI] Màu RGB thật của 16 ô màu (bảng màu neon). Dùng chung cho applytheme() và mã ANSI.
static const unsigned char NEON_RGB[16][3] = {
	{ 16, 6, 34 },    {  40, 12, 72 },  {  57, 255, 150 }, { 170, 70, 255 },
	{ 6, 2, 14 },     {  88, 28, 135 }, { 255, 150, 40 },  { 232, 222, 248 },
	{ 120, 100, 170 },{ 255, 110, 60 }, {   0, 235, 255 }, { 110, 225, 255 },
	{ 255, 40, 150 }, { 225, 70, 255 }, { 255, 205, 80 },  { 255, 255, 255 }
};
static bool _vt = false;                  // Đã bật được mã ANSI chưa
static int _curText = 7, _curBg = 0;      // Màu đang dùng (để vẽ hiệu ứng xong thì trả lại)

/**
 * @brief [MỚI] Bật chế độ "Virtual Terminal": console hiểu các mã ANSI bắt đầu bằng ký tự ESC (\x1b).
 * - Windows Terminal KHÔNG cho đổi bảng 16 màu (applytheme vô tác dụng ở đó), nhưng hiểu mã
 *   "\x1b[38;2;R;G;Bm" (màu chữ RGB) và "\x1b[48;2;R;G;Bm" (màu nền RGB). Nhờ vậy vẫn ra màu neon.
 */
void enablevt() {
	HANDLE hout = GetStdHandle(STD_OUTPUT_HANDLE);
	DWORD mode = 0;
	if (!GetConsoleMode(hout, &mode)) return;
	if (SetConsoleMode(hout, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING))
		_vt = true;
}

/**
 * @brief Đặt màu chữ (text) và màu nền (bg), mỗi màu là 1 số 0..15.
 * - Cách cũ: SetConsoleTextAttribute (chỉ đúng màu neon trong Console Host, nhờ applytheme).
 * - [MỚI] Nếu đã bật mã ANSI: in thêm mã màu RGB thật -> Windows Terminal cũng đúng màu neon.
 */
void setcolor(int text, int bg) {
	HANDLE hStdOut = GetStdHandle(STD_OUTPUT_HANDLE);
	SetConsoleTextAttribute(hStdOut, (WORD)((bg << 4) | text));
	_curText = text;
	_curBg = bg;
	if (_vt) {
		const unsigned char* f = NEON_RGB[text & 15];
		const unsigned char* b = NEON_RGB[bg & 15];
		cout << "\x1b[38;2;" << (int)f[0] << ";" << (int)f[1] << ";" << (int)f[2] << "m"
			<< "\x1b[48;2;" << (int)b[0] << ";" << (int)b[1] << ";" << (int)b[2] << "m";
	}
}

/**
 * @brief Ẩn (false) hoặc hiện (true) con trỏ nhấp nháy của Console.
 */
void showcursor(bool visible) {
	HANDLE handle = GetStdHandle(STD_OUTPUT_HANDLE);
	CONSOLE_CURSOR_INFO cursorInfo;
	cursorInfo.dwSize = 10;
	cursorInfo.bVisible = visible;
	SetConsoleCursorInfo(handle, &cursorInfo);
}

/**
 * @brief [MỚI] Thêm khoảng trắng vào bên phải chuỗi cho đủ độ dài width.
 * - Dùng để vẽ khung có độ rộng cố định mà không phải đếm khoảng trắng bằng tay.
 * - Chuỗi dài hơn width thì bị cắt bớt.
 */
string padright(const string& s, int width) {
	if ((int)s.size() >= width) return s.substr(0, width);
	return s + string(width - s.size(), ' ');
}

/**
 * @brief [MỚI] Đổi mức Bot thành tên để hiển thị.
 */
string botlevelname(int level) {
	if (level == 1) return "De";
	if (level == 2) return "Thuong";
	if (level == 3) return "Kho";
	return "";
}

/**
 * @brief Vẽ bảng thông tin bên phải bàn cờ (từ cột 88 đến 119).
 * - [MỚI] Thêm: luật đang chơi, đồng hồ, tỉ số của chế độ này, phím Undo / Gợi ý.
 * - Vẽ xong thì đưa con trỏ về lại ô đang đứng (_X, _Y).
 */
void drawgameinfo() {
	const int x = 88;
	const int w = 31;
	bool bot = (_botlevel > 0);

	// [MỚI] Đường kẻ dọc ngăn bàn cờ và bảng thông tin
	setcolor(COLOR_DIM);
	for (int y = 2; y <= 27; y++) {
		gotoXY(86, y);
		cout << "│";
	}

	setcolor(11);
	gotoXY(x, 4);  cout << padright(bot ? "CHE DO: Choi voi may" : "CHE DO: 2 nguoi choi", w);
	gotoXY(x, 5);  cout << padright(bot ? "Do kho: " + botlevelname(_botlevel) : "", w);
	gotoXY(x, 6);  cout << padright(_block2ends ? "Luat: Chan 2 dau" : "Luat: Tu do", w);
	setcolor(7);
	gotoXY(x, 8);  cout << padright(bot ? "Ban: X  |  May: O" : "Nguoi 1: X  |  Nguoi 2: O", w);

	gotoXY(x, 9);  cout << "Luot: ";
	if (_turn) {
		setcolor(12);
		cout << padright(bot ? "X (Ban)" : "X (Nguoi choi 1)", w - 6);
	}
	else {
		setcolor(10);
		cout << padright(bot ? "O (May)" : "O (Nguoi choi 2)", w - 6);
	}
	setcolor(7);
	drawclock(0);   // Dòng 10: đồng hồ (waitkey() sẽ cập nhật mỗi giây)

	// Tỉ số của chế độ đang chơi (lấy từ thống kê, lưu qua các lần mở game)
	int* st = _stats[_botlevel];
	setcolor(14);
	gotoXY(x, 12); cout << padright("TI SO:", w);
	gotoXY(x, 13);
	if (bot)
		cout << padright("Ban " + to_string(st[0]) + " - May " + to_string(st[1]) + " - Hoa " + to_string(st[2]), w);
	else
		cout << padright("X " + to_string(st[0]) + " - O " + to_string(st[1]) + " - Hoa " + to_string(st[2]), w);

	setcolor(8);
	gotoXY(x, 15); cout << padright("Enter / Click trai: danh", w);
	gotoXY(x, 16); cout << padright("", w);
	gotoXY(x, 17); cout << padright("", w);
	drawgamebuttons(-1);   // [MỚI] Các nút bấm được bằng chuột ở dòng 16, 17
	setcolor(COLOR_DIM);
	gotoXY(x, 18); cout << padright(bot ? "O nen xam: nuoc may vua di" : "", w);
	gotoXY(x, 19); cout << padright("", w);   // Xóa dòng thông báo cũ
	setcolor(7);
	gotoXY(_X, _Y);
}

// [MỚI] 3 nút bấm trong bảng thông tin: chữ, cột, dòng
static const char* BUTTON_TEXT[3] = { " Di lai (U) ", " Goi y (H) ", " Tam dung (ESC) " };
static const int BUTTON_X[3] = { 88, 101, 88 };
static const int BUTTON_Y[3] = { 16, 16, 17 };

/**
 * @brief [MỚI] Vẽ 3 nút: Đi lại, Gợi ý, Tạm dừng. Nút đang được rê chuột (hovered) sáng màu hồng neon.
 */
void drawgamebuttons(int hovered) {
	for (int i = 0; i < 3; i++) {
		setcolor(15, i == hovered ? 12 : 5);
		gotoXY(BUTTON_X[i], BUTTON_Y[i]);
		cout << BUTTON_TEXT[i];
	}
	setcolor(COLOR_TEXT);
	gotoXY(_X, _Y);
}

/**
 * @brief [MỚI] Điểm (x, y) trên màn hình nằm trên nút nào.
 * @return int: 0 = Đi lại, 1 = Gợi ý, 2 = Tạm dừng, -1 = không trúng nút nào
 */
int gamebuttonat(int x, int y) {
	for (int i = 0; i < 3; i++) {
		int len = (int)string(BUTTON_TEXT[i]).size();
		if (y == BUTTON_Y[i] && x >= BUTTON_X[i] && x < BUTTON_X[i] + len) return i;
	}
	return -1;
}

/**
 * @brief [MỚI] Vẽ đồng hồ của lượt hiện tại ở dòng 10 bảng thông tin.
 * - Có giới hạn giờ: hiện số giây còn lại (còn 5 giây trở xuống thì chữ chuyển màu đỏ).
 * - Không giới hạn: hiện thời gian đã dùng dạng phút:giây.
 * @param elapsed Số giây đã trôi qua từ đầu lượt
 */
void drawclock(int elapsed) {
	gotoXY(88, 10);
	if (_timelimit > 0) {
		int remain = _timelimit - elapsed;
		if (remain < 0) remain = 0;
		setcolor(remain <= 5 ? 12 : 7);
		cout << padright("Con lai: " + to_string(remain) + " giay", 31);
		if (remain <= 5 && remain > 0 && elapsed > 0) playsfx(SFX_TICK);   // [MỚI] Tích tắc 5 giây cuối
	}
	else {
		int mm = elapsed / 60, ss = elapsed % 60;
		string t = (mm < 10 ? "0" : "") + to_string(mm) + ":" + (ss < 10 ? "0" : "") + to_string(ss);
		setcolor(7);
		cout << padright("Thoi gian luot: " + t, 31);
	}
	setcolor(7);
	gotoXY(_X, _Y);
}

/**
 * @brief [MỚI] Hiện 1 dòng thông báo (dòng 19 của bảng thông tin), ví dụ "May dang nghi...".
 */
void showmessage(const string& text, int color) {
	gotoXY(88, 19);
	setcolor(color);
	cout << padright(text, 31);
	setcolor(7);
	gotoXY(_X, _Y);
}

/**
 * @brief [MỚI] Nhấp nháy ô (r, c) 4 lần bằng dấu "?" nền vàng (dùng cho Gợi ý).
 */
void blinkcell(int r, int c) {
	int x = _a[r][c].x, y = _a[r][c].y;
	for (int i = 0; i < 4; i++) {
		gotoXY(x, y);
		setcolor(0, 14);
		cout << "?";
		Sleep(180);
		gotoXY(x, y);
		setcolor(7, 0);
		cout << " ";
		Sleep(180);
	}
	setcolor(7);
	gotoXY(x, y);
}

/**
 * @brief Hiệu ứng nhấp nháy 5 quân cờ chiến thắng (5 lần, mỗi nhịp 160ms).
 */
void wineffect(int winner) {
	showcursor(false);
	for (int loop = 0; loop < 5; loop++) {
		setcolor(0, 14);
		for (auto cell : winCells) {
			gotoXY(_a[cell.r][cell.c].x, _a[cell.r][cell.c].y);
			cout << (winner == 1 ? "X" : "O");
		}
		Sleep(160);

		for (auto cell : winCells) {
			gotoXY(_a[cell.r][cell.c].x, _a[cell.r][cell.c].y);
			setcolor(winner == 1 ? 12 : 10, 0);
			cout << (winner == 1 ? "X" : "O");
		}
		Sleep(160);
	}
	showcursor(true);
}

/**
 * @brief Vẽ lưới bàn cờ psize x psize, mỗi ô rộng 4 ký tự và cao 2 dòng.
 * - [MỚI] Dùng ký tự kẻ khung (┌ ┬ ┐ ├ ┼ ┤ └ ┴ ┘ │ ─) màu xám đậm cho hợp nền tối.
 *   Vị trí các ô không đổi so với bản cũ dùng "+---" và "|".
 * - Các ký tự này là Unicode, nên main() phải bật UTF-8 bằng SetConsoleOutputCP(CP_UTF8).
 */
void drawboard(int psize) {
	setcolor(COLOR_DIM);
	for (int i = 0; i <= psize; i++) {
		// Chọn bộ ký tự cho đường kẻ ngang: hàng trên cùng, hàng giữa, hàng dưới cùng
		const char* l = "├"; const char* m = "┼"; const char* r = "┤";
		if (i == 0)     { l = "┌"; m = "┬"; r = "┐"; }
		if (i == psize) { l = "└"; m = "┴"; r = "┘"; }

		gotoXY(BOARD_LEFT, BOARD_TOP + 2 * i);
		cout << l;
		for (int j = 0; j < psize; j++)
			cout << "───" << (j == psize - 1 ? r : m);

		if (i < psize) {
			gotoXY(BOARD_LEFT, BOARD_TOP + 2 * i + 1);
			for (int j = 0; j <= psize; j++)
				cout << (j < psize ? "│   " : "│");
		}
	}
	// [MỚI] Góc trái màn hình (cột 1..33): mặt trời nhỏ, chân trời, cây dừa
	drawsun(17, 11, 5);
	drawgrid(1, 33, 11, 14, 0);
	drawpalm(5, 16, false, 5);

	setcolor(COLOR_TEXT);
	gotoXY(_X, _Y);
}

/**
 * @brief Vẽ lại toàn bộ quân X (hồng neon) và O (cyan neon) đang có trên bàn cờ.
 */
void redrawchess() {
	for (int i = 0; i < boardsize; i++) {
		for (int j = 0; j < boardsize; j++) {
			if (_a[i][j].c == 1) {
				gotoXY(_a[i][j].x, _a[i][j].y);
				setcolor(12);
				cout << "X";
			}
			else if (_a[i][j].c == -1) {
				gotoXY(_a[i][j].x, _a[i][j].y);
				setcolor(10);
				cout << "O";
			}
		}
	}
	setcolor(7);
}

// ======================================================================
//                 HIỆU ỨNG BIỂN HIỆU NEON (chớp, đổi màu)
// ======================================================================
// Ý tưởng: trong lúc chờ người chơi bấm phím, readkey() gọi neontick() liên tục.
// Cứ mỗi 80ms, neontick() vẽ lại các thứ "đang sáng đèn" với màu mới:
//  - Chữ CARO lớn (nếu màn hình đang có): màu chạy dọc các dòng, thỉnh thoảng tắt phụt rồi sáng lại.
//  - Tiêu đề nhỏ của màn hình (NEW GAME, SETTINGS...): đổi màu và chớp.
//  - Thanh sáng ở mục menu đang chọn: nền đổi qua lại hồng neon <-> hồng tím (nhấp nháy).
// Các biến static dưới đây nhớ "cái gì đang ở đâu" trên màn hình hiện tại.

static int _titleY = -1;              // Dòng của chữ CARO lớn đang hiện (-1 = không có)
static string _labelText;             // Tiêu đề nhỏ đang hiện
static int _labelX = -1, _labelY = -1;
static int _barX = -1, _barY = -1, _barW = 0;   // Thanh sáng đang ở đâu (-1 = không có)
static int _barRestore = COLOR_TEXT;             // Màu chữ trả lại cho dòng khi thanh sáng rời đi
static int _ticks = 0;                // Đếm số "nhịp" 80ms đã qua

/**
 * @brief [MỚI] Đèn neon có đang "tắt phụt" ở nhịp tick không?
 * - Mẫu 64 nhịp: '1' = sáng, '0' = tắt. Phần lớn là sáng, thỉnh thoảng chớp "tắt-sáng-tắt" như đèn sắp hỏng.
 */
bool neonoff(int tick) {
	static const char* PATTERN = "1111111111111111111111110101111111111111111111111111100111111111";
	return _neon && PATTERN[tick % 64] == '0';
}

/**
 * @brief [MỚI] Xóa màn hình. Dùng hàm này THAY CHO system("cls") ở mọi nơi, vì ngoài việc xóa,
 *   nó còn "quên" chữ CARO, tiêu đề, thanh sáng của màn hình cũ. Nếu không quên, neontick()
 *   sẽ vẽ lại chúng lên màn hình mới ở vị trí cũ (bị lem màu).
 */
void clearscreen() {
	setcolor(COLOR_TEXT);
	if (_vt)
		cout << "\x1b[2J\x1b[3J\x1b[H" << flush;   // [MỚI] Mã ANSI: xóa màn hình bằng màu nền đang chọn (tím đêm)
	else
		system("cls");
	_titleY = -1;
	_labelY = -1;
	_barY = -1;
}

/**
 * @brief [MỚI] In tiêu đề màn hình tại (x, y) và đăng ký cho nó chớp như biển neon.
 */
void neontitle(int x, int y, const string& text) {
	_labelText = text;
	_labelX = x;
	_labelY = y;
	setcolor(COLOR_TITLE);
	gotoXY(x, y);
	cout << text;
	setcolor(COLOR_TEXT);
}

/**
 * @brief [MỚI] Vẽ lại 1 đoạn dòng (cột x, dòng y, rộng w) với màu mới, giữ nguyên chữ.
 * - ReadConsoleOutputCharacterW: đọc lại các ký tự ĐANG hiện trên màn hình (dạng wchar_t).
 * - WideCharToMultiByte: đổi sang UTF-8 để in lại bằng cout (giữ được ký tự như ═ █).
 * - Cách này dùng được cả trong Windows Terminal (khác với FillConsoleOutputAttribute,
 *   chỉ đổi được 16 màu cơ bản, không ra màu neon).
 */
static void recolorrow(int x, int y, int w, int fg, int bg) {
	HANDLE hout = GetStdHandle(STD_OUTPUT_HANDLE);
	vector<wchar_t> wide(w);
	DWORD got = 0;
	ReadConsoleOutputCharacterW(hout, wide.data(), w, { (SHORT)x, (SHORT)y }, &got);
	char utf8[512];
	int len = WideCharToMultiByte(CP_UTF8, 0, wide.data(), (int)got, utf8, sizeof(utf8) - 1, NULL, NULL);
	utf8[len > 0 ? len : 0] = 0;
	setcolor(fg, bg);
	gotoXY(x, y);
	cout << utf8;
}

// Tô thanh sáng ở nhịp tick: chữ trắng, nền nhấp nháy giữa hồng neon và hồng tím
static void paintbar(int tick) {
	if (_barY < 0) return;
	int oldText = _curText, oldBg = _curBg;
	int bg = (_neon && (tick / 4) % 2) ? 13 : 12;
	recolorrow(_barX, _barY, _barW, 15, bg);
	setcolor(oldText, oldBg);   // Trả lại màu đang dùng trước đó
}

/**
 * @brief [MỚI] Đặt thanh sáng neon lên dòng y (từ cột x, rộng width ô).
 * - Thanh cũ (nếu có) được vẽ lại bằng màu restore (màu chữ gốc của dòng đó).
 * @param restore Màu chữ của dòng này khi thanh sáng rời đi (vd menu Pause dùng màu 11)
 */
void setbar(int x, int y, int width, int restore) {
	int oldText = _curText, oldBg = _curBg;
	if (_barY >= 0)
		recolorrow(_barX, _barY, _barW, _barRestore, 0);
	_barX = x;
	_barY = y;
	_barW = width;
	_barRestore = restore;
	paintbar(_ticks);
	setcolor(oldText, oldBg);
}

/**
 * @brief [MỚI] Nhịp tim của hiệu ứng neon. readkey() gọi hàm này liên tục lúc chờ phím.
 * - Chỉ làm việc mỗi 80ms (nhanh hơn thì nhấp nháy quá gắt, chậm hơn thì giật).
 * - Vẽ xong thì đưa con trỏ console về chỗ cũ (đang ở đâu thì trả về đó).
 */
void neontick() {
	static std::chrono::steady_clock::time_point last = std::chrono::steady_clock::now();
	auto now = std::chrono::steady_clock::now();
	if (now - last < std::chrono::milliseconds(80)) return;
	last = now;
	_ticks++;
	if (!_neon) return;
	if (_titleY < 0 && _labelY < 0 && _barY < 0) return;

	HANDLE hout = GetStdHandle(STD_OUTPUT_HANDLE);
	CONSOLE_SCREEN_BUFFER_INFO info;
	GetConsoleScreenBufferInfo(hout, &info);      // Nhớ vị trí con trỏ
	int oldText = _curText, oldBg = _curBg;       // Nhớ màu đang dùng

	if (_titleY >= 0) drawbigtitle(_titleY, _ticks / 2, neonoff(_ticks));
	if (_labelY >= 0) {
		const int colors[4] = { 14, 12, 13, 10 };
		setcolor(neonoff(_ticks + 9) ? 5 : colors[(_ticks / 6) % 4]);
		gotoXY(_labelX, _labelY);
		cout << _labelText;
	}
	paintbar(_ticks);

	setcolor(oldText, oldBg);                     // Trả lại màu và vị trí con trỏ như cũ
	SetConsoleCursorPosition(hout, info.dwCursorPosition);
}

/**
 * @brief Di chuyển dấu ">" từ mục cũ sang mục mới trong một menu dọc.
 * - [MỚI] barwidth > 0: đặt thanh sáng neon rộng barwidth ô lên mục đang chọn.
 *   barrestore: màu chữ của mục khi thanh sáng rời đi.
 * - Lần vẽ đầu của một màn hình (preoption == option) thì không trả màu thanh cũ, vì màn hình đã bị xóa.
 */
void movearrow(int startX, int startY, int step, int preoption, int option, int barwidth, int barrestore) {
	if (preoption != option) playsfx(SFX_MOVE);   // Tiếng "tích" khi đổi mục
	if (preoption == option) _barY = -1;           // Màn hình mới: quên thanh sáng cũ
	gotoXY(startX, startY + (preoption - 1) * step);
	cout << " ";
	gotoXY(startX, startY + (option - 1) * step);
	cout << ">";
	if (barwidth > 0) setbar(startX, startY + (option - 1) * step, barwidth, barrestore);
	gotoXY(startX, startY + (option - 1) * step);
}

/**
 * @brief [MỚI] Click chuột vừa rồi trúng mục thứ mấy của một menu dọc?
 * - Menu có total mục, mục 1 ở dòng startY, mỗi mục cách nhau step dòng, mỗi mục cao height dòng.
 * - Chỉ xét dòng (_mouseY), không xét cột: click chỗ nào trên dòng của mục cũng được.
 * @return int: số thứ tự mục (1..total), hoặc 0 nếu click không trúng mục nào
 */
int clickedoption(int startY, int step, int total, int height) {
	int dy = _mouseY - startY;
	if (dy < 0) return 0;
	int opt = dy / step + 1;
	if (opt > total || dy % step >= height) return 0;
	return opt;
}

/**
 * @brief [MỚI] Vẽ chữ "CARO" cỡ lớn (5 dòng, rộng 32 cột), mỗi dòng 1 màu như ánh hoàng hôn.
 * @param y Dòng bắt đầu vẽ. Chữ được căn giữa màn hình 120 cột.
 * @param phase Dịch bảng màu đi phase bước (dùng để tạo hiệu ứng màu chạy)
 * @param dim true = vẽ màu tối (giây phút đèn neon "tắt phụt")
 */
void drawbigtitle(int y, int phase, bool dim) {
	const string rows[5] = {
		" ██████  █████  ██████   ██████ ",
		"██      ██   ██ ██   ██ ██    ██",
		"██      ███████ ██████  ██    ██",
		"██      ██   ██ ██   ██ ██    ██",
		" ██████ ██   ██ ██   ██  ██████ "
	};
	const int colors[5] = { 13, 12, 9, 6, 14 };     // Hồng tím -> hồng neon -> cam -> hổ phách -> vàng (như hoàng hôn)
	const int x = (120 - 32) / 2;
	for (int i = 0; i < 5; i++) {
		// [MỚI] phase dịch màu xuống từng dòng -> màu như đang chạy trong ống neon. dim: đèn tắt -> tím tối
		setcolor(dim ? 5 : colors[(i + phase) % 5]);
		gotoXY(x, y + i);
		cout << rows[i];
	}
	setcolor(COLOR_TEXT);
}

/**
 * @brief [MỚI] Vẽ khung chữ nhật viền đôi ╔═╗ ║ ╚═╝ tại (x, y), rộng w, cao h.
 */
void drawframe(int x, int y, int w, int h, int color) {
	setcolor(color);
	string horiz;
	for (int i = 0; i < w - 2; i++) horiz += "═";
	gotoXY(x, y);
	cout << "╔" << horiz << "╗";
	for (int i = 1; i < h - 1; i++) {
		gotoXY(x, y + i);         cout << "║";
		gotoXY(x + w - 1, y + i); cout << "║";
	}
	gotoXY(x, y + h - 1);
	cout << "╚" << horiz << "╝";
	setcolor(COLOR_TEXT);
}

// ======================================================================
//              CẢNH HOÀNG HÔN NEON (phong cách thành phố biển về đêm)
// ======================================================================

/**
 * @brief [MỚI] Đổi bảng màu của console sang bảng màu neon, và đặt font Consolas.
 * - Console chỉ có 16 "ô màu" (số 0..15). Bình thường ô 0 là đen, ô 12 là đỏ, ...
 *   Hàm SetConsoleScreenBufferInfoEx cho phép ta đổi MÀU THẬT (RGB) của từng ô.
 *   Code cũ vẫn dùng setcolor(12) như trước, nhưng giờ số 12 hiện ra màu hồng neon.
 * - RGB(r, g, b): pha màu từ đỏ, xanh lá, xanh dương (mỗi thành phần 0..255).
 * - Font Consolas có đủ ký tự kẻ khung và khối (█ ═ ┼ ...), nên không bị hiện dấu "?".
 * - Lưu ý: chỉ có tác dụng trong Windows Console Host (cửa sổ console truyền thống).
 */
void applytheme() {
	HANDLE hout = GetStdHandle(STD_OUTPUT_HANDLE);

	// 1) Font Consolas cỡ 18
	CONSOLE_FONT_INFOEX font = {};
	font.cbSize = sizeof(font);
	font.dwFontSize.Y = 18;
	font.FontFamily = FF_DONTCARE;
	font.FontWeight = FW_NORMAL;
	const wchar_t* face = L"Consolas";               // Chép tên font từng ký tự (chuỗi "rộng" wchar_t)
	for (int i = 0; face[i] != 0; i++) font.FaceName[i] = face[i];
	SetCurrentConsoleFontEx(hout, FALSE, &font);

	// 2) Bảng 16 màu neon
	CONSOLE_SCREEN_BUFFER_INFOEX info = {};
	info.cbSize = sizeof(info);
	if (!GetConsoleScreenBufferInfoEx(hout, &info)) return;
	for (int i = 0; i < 16; i++)   // Bảng màu RGB lấy từ NEON_RGB (khai báo cạnh hàm setcolor)
		info.ColorTable[i] = RGB(NEON_RGB[i][0], NEON_RGB[i][1], NEON_RGB[i][2]);
	// Lỗi "kinh điển" của hàm này: mỗi lần gọi Set, cửa sổ bị thu nhỏ 1 ô. Cộng bù 1 để giữ nguyên.
	info.srWindow.Right++;
	info.srWindow.Bottom++;
	SetConsoleScreenBufferInfoEx(hout, &info);
}

// Cây dừa (vẽ bằng ký tự). Hàng trên là tán lá, phía dưới là thân cong.
static const char* PALM[] = {
	"     __.--.__   __     ",
	" _.-'  _..._ '-'  '-.  ",
	"'   .-'  |  '-.  _   ' ",
	"   /   _/|\\_   \\/ \\    ",
	"  '   / /|\\ \\   '      ",
	"       / | \\           ",
	"         |             ",
	"         \\             ",
	"          |            ",
	"          |            ",
	"          /            ",
	"         |             ",
	"      ___|___          "
};
static const int PALM_ROWS = 13;
static const int PALM_WIDTH = 23;

/**
 * @brief [MỚI] Vẽ cây dừa tại (x, y). mirror = true: lật ngang (cây bên phải nghiêng ngược lại).
 * - Chỉ vẽ ký tự khác khoảng trắng, để không xóa những thứ đã vẽ phía sau.
 * - Lật ngang = đảo ngược chuỗi, rồi đổi '/' thành '\' và ngược lại.
 */
void drawpalm(int x, int y, bool mirror, int color) {
	setcolor(color);
	for (int i = 0; i < PALM_ROWS; i++) {
		string row = padright(PALM[i], PALM_WIDTH);
		if (mirror) {
			reverse(row.begin(), row.end());
			for (char& ch : row) {
				if (ch == '/') ch = '\\';
				else if (ch == '\\') ch = '/';
			}
		}
		for (int j = 0; j < PALM_WIDTH; j++) {
			if (row[j] == ' ') continue;
			gotoXY(x + j, y + i);
			cout << row[j];
		}
	}
	setcolor(COLOR_TEXT);
}

/**
 * @brief [MỚI] Vẽ mặt trời lặn: nửa hình tròn nằm trên đường chân trời, màu chuyển từ vàng xuống hồng,
 *   nửa dưới có các sọc ngang (kiểu tranh retro thập niên 80).
 * @param cx Cột tâm mặt trời; horizon Dòng chân trời; R Bán kính (tính theo số dòng)
 * - Ký tự console cao gấp đôi bề ngang, nên bề ngang mỗi dòng = 2 * sqrt(R^2 - d^2).
 */
void drawsun(int cx, int horizon, int R) {
	const int colors[6] = { 14, 14, 6, 9, 12, 13 };   // Từ trên xuống: vàng -> cam -> hồng
	for (int d = R; d >= 1; d--) {                    // d = khoảng cách từ dòng đang vẽ tới chân trời
		int y = horizon - d;
		int band = (R - d) * 6 / R;                    // Dòng này thuộc dải màu nào (0..5)
		if (d <= R / 2 && d % 2 == 0) continue;        // Nửa dưới: chừa trống dòng chẵn -> sọc ngang
		double h = d - 0.5;
		int half = (int)round(2.0 * sqrt(R * R - h * h));
		setcolor(colors[band]);
		gotoXY(cx - half, y);
		for (int i = 0; i < 2 * half; i++) cout << "█";
	}
	setcolor(COLOR_TEXT);
}

/**
 * @brief [MỚI] Vẽ đường chân trời và lưới mặt đất "phối cảnh": các đường dọc hội tụ về giữa,
 *   các đường ngang chạy về phía người xem (phase đổi theo thời gian để tạo cảm giác chuyển động).
 * @param x1, x2 Vùng cột được vẽ; horizon Dòng chân trời; bottom Dòng cuối của lưới
 */
void drawgrid(int x1, int x2, int horizon, int bottom, int phase) {
	int cx = (x1 + x2) / 2;
	setcolor(13);
	gotoXY(x1, horizon);
	for (int x = x1; x <= x2; x++) cout << "═";

	for (int y = horizon + 1; y <= bottom; y++) {
		gotoXY(x1, y);
		bool line = ((y - horizon + phase) % 2 == 0);   // Dòng có đường ngang hay không
		setcolor(3);
		for (int x = x1; x <= x2; x++) cout << (line ? "─" : " ");
	}
	setcolor(5);
	int H = bottom - horizon;
	for (int k = -8; k <= 8; k++) {                      // 17 đường dọc tỏa ra từ giữa
		for (int y = horizon + 1; y <= bottom; y++) {
			double t = (double)(y - horizon) / H;         // Càng xuống dưới càng tỏa rộng
			int x = cx + (int)round(k * (x2 - x1) / 14.0 * t);
			if (x < x1 || x > x2) continue;
			gotoXY(x, y);
			cout << (k == 0 ? "│" : (k < 0 ? "/" : "\\"));
		}
	}
	setcolor(COLOR_TEXT);
}

/**
 * @brief [MỚI] Rắc sao ngẫu nhiên lên bầu trời (dòng y1..y2), tránh vùng chữ tiêu đề (cột 40..80).
 */
void drawstars(int y1, int y2, int count) {
	for (int i = 0; i < count; i++) {
		int x = 1 + rand() % 118, y = y1 + rand() % (y2 - y1 + 1);
		if (x >= 40 && x <= 80) continue;
		setcolor(rand() % 3 == 0 ? 15 : COLOR_DIM);
		gotoXY(x, y);
		cout << (rand() % 4 == 0 ? '+' : '.');
	}
	setcolor(COLOR_TEXT);
}

/**
 * @brief [MỚI] Màn hình bìa: trời đêm đầy sao + pháo hoa, chữ CARO màu hoàng hôn, mặt trời sọc,
 *   2 cây dừa, lưới chân trời chuyển động. Chờ tới khi bấm phím hoặc click.
 * - Pháo hoa: mỗi "tia" (Spark) có vị trí, vận tốc, tuổi thọ và màu. Mỗi khung hình (50ms) xóa tia
 *   ở chỗ cũ, cho bay tiếp (trọng lực kéo xuống), vẽ lại. Tia già dần thì mờ: '*' -> '+' -> '.'.
 * - Pháo hoa chỉ nổ ở 2 bên bầu trời (dòng 1..8), không đè lên chữ tiêu đề.
 */
void coverscreen() {
	struct Spark { double x, y, dx, dy; int life, color; };
	const int SKY_TOP = 1, SKY_BOTTOM = 8;
	const int HORIZON = 21, GROUND = 26;
	const int palette[5] = { 12, 13, 10, 14, 9 };
	const double PI = 3.14159265358979;

	clearscreen();
	showcursor(false);
	drawstars(1, 11, 70);
	drawbigtitle(2);
	setcolor(10);
	gotoXY(46, 8);  cout << "*  NEON  SUNSET  EDITION  *";
	drawsun(60, HORIZON, 9);
	drawgrid(1, 118, HORIZON, GROUND, 0);
	drawpalm(1, 9, false, 5);
	drawpalm(96, 9, true, 5);
	if (!hasmusic()) {
		setcolor(COLOR_DIM);
		gotoXY(23, 29);
		cout << "(Chua co nhac nen: chep file nhac vao thu muc music, dat ten bgm.mp3)";
	}

	vector<Spark> sparks;
	int frame = 0;
	while (1) {
		// Bắn 1 quả pháo hoa mỗi 10 khung hình, luân phiên bên trái / bên phải
		if (frame % 10 == 0) {
			double cx = (frame / 10) % 2 == 0 ? 6 + rand() % 28 : 86 + rand() % 28;
			double cy = SKY_TOP + 2 + rand() % 3;
			int color = palette[rand() % 5];
			for (int k = 0; k < 12; k++) {          // 12 tia tỏa đều (mỗi tia cách 30 độ)
				double angle = k * PI / 6;
				double speed = 0.8 + (rand() % 5) / 10.0;
				// Ký tự cao gấp đôi bề ngang -> nhân dx thêm 2 để vòng nổ trông tròn
				sparks.push_back({ cx, cy, cos(angle) * speed * 2, sin(angle) * speed * 0.8, 8 + rand() % 4, color });
			}
		}

		// Cập nhật từng tia (duyệt ngược để xóa khỏi vector an toàn)
		for (int i = (int)sparks.size() - 1; i >= 0; i--) {
			Spark& sp = sparks[i];
			int ox = (int)round(sp.x), oy = (int)round(sp.y);
			bool oldInside = oy >= SKY_TOP && oy <= SKY_BOTTOM && ox >= 1 && ox <= 118 && !(ox >= 40 && ox <= 80);
			if (oldInside) {
				gotoXY(ox, oy);
				cout << ' ';
			}
			sp.x += sp.dx;
			sp.y += sp.dy;
			sp.dy += 0.07;      // Trọng lực
			sp.dx *= 0.92;      // Sức cản không khí
			sp.life--;
			int nx = (int)round(sp.x), ny = (int)round(sp.y);
			bool inside = ny >= SKY_TOP && ny <= SKY_BOTTOM && nx >= 1 && nx <= 118 && !(nx >= 40 && nx <= 80);
			if (sp.life <= 0 || !inside) {
				sparks.erase(sparks.begin() + i);
				continue;
			}
			setcolor(sp.life > 3 ? sp.color : COLOR_DIM);
			gotoXY(nx, ny);
			cout << (sp.life > 6 ? '*' : (sp.life > 3 ? '+' : '.'));
		}

		// Lưới mặt đất "chạy" về phía người xem: đổi phase mỗi 6 khung hình
		if (frame % 6 == 0) {
			drawgrid(1, 118, HORIZON, GROUND, frame / 6);
			drawpalm(1, 9, false, 5);      // Vẽ lại cây dừa vì gốc cây nằm trên đường chân trời
			drawpalm(96, 9, true, 5);
		}

		// [MỚI] Biển hiệu neon: chữ CARO màu chạy + thỉnh thoảng tắt phụt; dòng phụ đề chớp riêng
		if (_neon && frame % 2 == 0) {
			drawbigtitle(2, frame / 4, neonoff(frame / 2));
			setcolor(neonoff(frame / 2 + 30) ? 5 : 10);
			gotoXY(46, 8);
			cout << "*  NEON  SUNSET  EDITION  *";
		}

		// Dòng nhắc nhấp nháy
		setcolor((frame / 10) % 2 ? 12 : 14);
		gotoXY(38, 28);
		cout << "Bam phim bat ky hoac click chuot de bat dau";

		int k = pollinput();
		if (k != CMD_NONE && k != -1 && k != CMD_HOVER && k != CMD_WHEELUP && k != CMD_WHEELDOWN)
			break;   // Có phím hoặc click -> vào game (chỉ rê / lăn chuột thì chưa)
		Sleep(50);
		frame++;
	}
	playsfx(SFX_SELECT);
	setcolor(COLOR_TEXT);
}

/**
 * @brief Vẽ giao diện Menu chính theo phong cách hoàng hôn neon:
 *   sao, chữ CARO, 2 cây dừa, khung menu ở giữa, lưới chân trời phía dưới.
 */
void drawmainscreen() {
	clearscreen();
	drawstars(1, 9, 45);
	drawbigtitle(1);
	_titleY = 1;   // [MỚI] Đăng ký chữ CARO cho neontick() làm chớp
	setcolor(COLOR_DIM);
	gotoXY(36, 7);
	cout << "W/S, mui ten hoac chuot de chon  -  Enter / click de vao";
	drawgrid(1, 118, 25, 29, 0);
	drawpalm(2, 12, false, 5);
	drawpalm(95, 12, true, 5);
	drawframe(45, 10, 31, 15, COLOR_FRAME);

	string option[] = { "", "New Game", "Load Game", "Statistics", "Setting", "Credit", "Exit" };
	setcolor(COLOR_TEXT);
	for (int i = 1; i <= 6; i++) {
		gotoXY(55, 10 + 2 * i);
		cout << option[i];
	}
}

/**
 * @brief Vòng lặp Menu chính.
 * - Đây là vòng lặp DUY NHẤT "sống" suốt chương trình. Khi vào màn hình con, ta gọi hàm con;
 *   hàm con chạy xong sẽ return về đây, rồi menu chính tự vẽ lại. Chọn Exit thì return về main().
 * - Phím lên/xuống lấy theo Settings (_keyup, _keydown); phím mũi tên luôn dùng được.
 */
void mainscreen() {
	const int startX = 53;
	const int startY = 12;
	const int step = 2;
	const int totaloption = 6;

	int option = 1;

	drawmainscreen();
	showcursor(false);
	movearrow(startX, startY, step, option, option, 22);

	while (1) {
		int move = readkey(true);   // true: nhận cả sự kiện rê chuột
		if (move == CMD_HOVER) {   // [MỚI] Rê chuột lên mục nào thì chọn mục đó (chưa vào)
			int hovered = clickedoption(startY, step, totaloption);
			if (hovered != 0 && hovered != option && _mouseX >= startX - 2 && _mouseX <= startX + 22) {
				movearrow(startX, startY, step, option, hovered, 22);
				option = hovered;
			}
			continue;
		}
		if (move == CMD_CLICK) {   // [MỚI] Click chuột trái = chọn mục đó rồi Enter
			int clicked = clickedoption(startY, step, totaloption);
			if (clicked == 0) continue;   // Click ra ngoài các mục -> bỏ qua
			if (clicked != option) movearrow(startX, startY, step, option, clicked, 22);
			option = clicked;
			move = _keyenter;
		}
		if (move == _keyenter) playsfx(SFX_SELECT);   // [MỚI] Tiếng chọn
		int preoption = option;

		if (move == _keyup) {
			option = (option == 1) ? totaloption : option - 1;
		}
		else if (move == _keydown) {
			option = (option == totaloption) ? 1 : option + 1;
		}
		else if (move == _keyenter) {
			if (option == 6) return;      // Exit: quay về main() để thoát chương trình

			if (option == 1) newgamescreen();
			else if (option == 2) loadgamescreen();
			else if (option == 3) statscreen();
			else if (option == 4) settingscreen();
			else if (option == 5) creditscreen();   // [MỚI]

			// Màn hình con đã return -> vẽ lại menu chính, giữ nguyên mục đang chọn
			drawmainscreen();
			showcursor(false);
			movearrow(startX, startY, step, option, option, 22);
			continue;
		}
		if (option != preoption) {
			movearrow(startX, startY, step, preoption, option, 22);
		}
	}
}

/**
 * @brief [MỚI] Vẽ màn hình New Game (tách ra để vẽ lại được khi quay về từ màn hình Bot).
 */
void drawnewgamescreen(int option) {
	clearscreen();
	showcursor(false);
	const int startX = 50;
	const int startY = 13;
	const int step = 4;
	drawframe(44, 10, 32, 11, COLOR_FRAME);   // [MỚI] Khung + tiêu đề
	neontitle(56, 8, "NEW GAME");
	gotoXY(startX + 2, startY);
	cout << "Play With Friend";
	gotoXY(startX + 2, startY + step);
	cout << "Play With Bot";
	movearrow(startX, startY, step, option, option, 20);
}

/**
 * @brief Màn hình chọn chế độ chơi mới.
 * - Enter "Play With Friend": [MỚI] chọn luật, rồi chơi 2 người. Xong thì về Menu chính.
 * - Enter "Play With Bot": vào màn hình chọn độ khó. Nếu bấm ESC ở đó thì quay lại màn hình này.
 * - ESC: quay về Menu chính (bằng return).
 */
void newgamescreen() {
	const int startX = 50;
	const int startY = 13;
	const int step = 4;
	const int totaloption = 2;

	int option = 1;
	drawnewgamescreen(option);

	while (1) {
		int move = readkey(true);   // true: nhận cả sự kiện rê chuột
		if (move == CMD_HOVER) {   // [MỚI] Rê chuột lên mục nào thì chọn mục đó (chưa vào)
			int hovered = clickedoption(startY, step, totaloption);
			if (hovered != 0 && hovered != option && _mouseX >= startX - 2 && _mouseX <= startX + 20) {
				movearrow(startX, startY, step, option, hovered, 20);
				option = hovered;
			}
			continue;
		}
		if (move == CMD_CLICK) {   // [MỚI] Click chuột trái = chọn mục đó rồi Enter
			int clicked = clickedoption(startY, step, totaloption);
			if (clicked == 0) continue;   // Click ra ngoài các mục -> bỏ qua
			if (clicked != option) movearrow(startX, startY, step, option, clicked, 20);
			option = clicked;
			move = _keyenter;
		}
		if (move == _keyenter) playsfx(SFX_SELECT);   // [MỚI] Tiếng chọn
		int preoption = option;

		if (move == _keyup) {
			option = (option == 1) ? totaloption : option - 1;
		}
		else if (move == _keydown) {
			option = (option == totaloption) ? 1 : option + 1;
		}
		else if (move == _keyenter) {
			if (option == 1) {
				if (rulescreen()) {    // Chọn luật xong -> vào chơi
					PvP();
					return;
				}
			}
			else if (PvBscreen())      // Đã chơi với máy xong -> về Menu chính
				return;
			drawnewgamescreen(option); // Bấm ESC ở màn hình con -> vẽ lại màn hình này
			continue;
		}
		else if (move == 27) {
			return;
		}
		if (option != preoption) {
			movearrow(startX, startY, step, preoption, option, 20);
		}
	}
}

/**
 * @brief [MỚI] Màn hình chọn luật trước khi vào ván.
 * - "Chan 2 dau": 5 quân liên tiếp nhưng bị quân địch chặn cả 2 đầu thì CHƯA thắng.
 * - "Tu do": cứ 5 quân liên tiếp là thắng.
 * - Mục được chọn sẵn là luật đang dùng (_block2ends). Chọn xong thì luật này cũng thành mặc định
 *   cho ván sau (giống mục Block 2 Ends trong Setting).
 * @return bool: true nếu đã chọn (Enter), false nếu bấm ESC quay lại
 */
bool rulescreen() {
	clearscreen();
	showcursor(false);
	const int startX = 30;
	const int startY = 12;
	const int step = 4;
	const int totaloption = 2;

	drawframe(26, 10, 76, 11, COLOR_FRAME);  // [MỚI] Khung
	neontitle(53, 8, "CHON LUAT CHOI");
	gotoXY(startX + 2, startY);            cout << "Chan 2 dau";
	gotoXY(startX + 6, startY + 1);        cout << "5 quan lien tiep nhung bi quan dich chan CA 2 DAU -> chua thang";
	gotoXY(startX + 2, startY + step);     cout << "Tu do";
	gotoXY(startX + 6, startY + step + 1); cout << "Cu 5 quan lien tiep la thang";
	setcolor(8);
	gotoXY(startX, startY + 2 * step + 2); cout << "Enter: chon      ESC: quay lai";
	setcolor(7);

	int option = _block2ends ? 1 : 2;
	movearrow(startX, startY, step, option, option, 16);

	while (1) {
		int move = readkey(true);   // true: nhận cả sự kiện rê chuột
		if (move == CMD_HOVER) {   // [MỚI] Rê chuột lên mục nào thì chọn mục đó (chưa vào)
			int hovered = clickedoption(startY, step, totaloption, 2);
			if (hovered != 0 && hovered != option && _mouseX >= startX - 2 && _mouseX <= startX + 16) {
				movearrow(startX, startY, step, option, hovered, 16);
				option = hovered;
			}
			continue;
		}
		if (move == CMD_CLICK) {   // [MỚI] Click chuột trái = chọn mục đó rồi Enter
			int clicked = clickedoption(startY, step, totaloption, 2);
			if (clicked == 0) continue;   // Click ra ngoài các mục -> bỏ qua
			if (clicked != option) movearrow(startX, startY, step, option, clicked, 16);
			option = clicked;
			move = _keyenter;
		}
		if (move == _keyenter) playsfx(SFX_SELECT);   // [MỚI] Tiếng chọn
		int preoption = option;

		if (move == _keyup) {
			option = (option == 1) ? totaloption : option - 1;
		}
		else if (move == _keydown) {
			option = (option == totaloption) ? 1 : option + 1;
		}
		else if (move == _keyenter) {
			_block2ends = (option == 1);
			return true;
		}
		else if (move == 27) {
			return false;
		}
		if (option != preoption) {
			movearrow(startX, startY, step, preoption, option, 16);
		}
	}
}

/**
 * @brief [MỚI] Vẽ bảng thống kê: mỗi chế độ 1 dòng gồm Thắng, Thua, Hòa, Tỉ lệ thắng.
 */
void drawstatscreen() {
	clearscreen();
	showcursor(false);
	const int x = 26;

	drawframe(22, 7, 76, 11, COLOR_FRAME);   // [MỚI] Khung quanh bảng
	neontitle(52, 5, "THONG KE KET QUA");
	setcolor(11);
	gotoXY(x, 8);
	cout << padright("Che do", 22) << padright("Thang", 10) << padright("Thua", 10) << padright("Hoa", 10) << "Ti le thang";
	setcolor(7);
	gotoXY(x, 9);
	cout << string(68, '-');

	string names[4] = { "2 nguoi (X / O)", "Voi may - De", "Voi may - Thuong", "Voi may - Kho" };
	for (int i = 0; i < 4; i++) {
		int win = _stats[i][0], lose = _stats[i][1], draw = _stats[i][2];
		int total = win + lose + draw;
		string rate = (total == 0) ? "-" : to_string(win * 100 / total) + "%";   // Chia nguyên, làm tròn xuống
		gotoXY(x, 10 + 2 * i);
		cout << padright(names[i], 22) << padright(to_string(win), 10) << padright(to_string(lose), 10)
			<< padright(to_string(draw), 10) << rate;
	}

	setcolor(8);
	gotoXY(x, 19); cout << "* Che do 2 nguoi: Thang = X thang, Thua = O thang";
	gotoXY(x, 20); cout << "* Che do voi may: Thang / Thua tinh cho ban (quan X)";
	setcolor(7);
	gotoXY(x, 23); cout << "R: xoa toan bo thong ke          ESC: quay lai menu";
}

/**
 * @brief [MỚI] Màn hình Thống kê. R: xóa (có hỏi lại), ESC: quay về Menu chính.
 */
void statscreen() {
	drawstatscreen();
	while (1) {
		int key = readkey();
		if (key == 27) return;
		if (key == 'R') {
			gotoXY(26, 25);
			setcolor(12);
			cout << "Ban chac chan muon xoa het thong ke? (Y/N)";
			setcolor(7);
			if (readkey() == 'Y') {
				for (int i = 0; i < 4; i++)
					for (int j = 0; j < 3; j++)
						_stats[i][j] = 0;
				savestats();
			}
			drawstatscreen();
		}
	}
}

/**
 * @brief [MỚI] Vẽ thanh cuộn dọc tại cột x, từ dòng y, cao height dòng.
 * - Dòng trên cùng là ▲, dưới cùng là ▼, ở giữa là "rãnh" ░ và "con trượt" █.
 * - Con trượt dài theo tỉ lệ visible / total (phần đang thấy so với cả danh sách),
 *   và nằm ở vị trí theo tỉ lệ first / total (đang xem từ phần tử thứ mấy).
 * @param total Tổng số phần tử; visible Số phần tử thấy được cùng lúc; first Phần tử đầu tiên đang thấy
 */
void drawscrollbar(int x, int y, int height, int total, int visible, int first) {
	int track = height - 2;                                  // Chiều dài rãnh (trừ 2 mũi tên)
	int thumb = track;                                       // Danh sách vừa màn hình -> con trượt dài hết rãnh
	int pos = 0;
	if (total > visible) {
		thumb = max(1, track * visible / total);
		pos = (track - thumb) * first / (total - visible);   // first đi từ 0 tới (total - visible)
	}
	setcolor(COLOR_FRAME);
	gotoXY(x, y); cout << "▲";
	gotoXY(x, y + height - 1); cout << "▼";
	for (int i = 0; i < track; i++) {
		bool inThumb = (i >= pos && i < pos + thumb);
		setcolor(inThumb ? 13 : COLOR_DIM);
		gotoXY(x, y + 1 + i);
		cout << (inThumb ? "█" : "░");
	}
	setcolor(COLOR_TEXT);
}

/**
 * @brief [MỚI] Xử lý chung cho mọi danh sách cuộn: đổi phím / chuột thành "chọn mục nào".
 * - Lên/xuống, lăn chuột: dời 1 mục. Click ▲ / ▼: dời 1 mục. Click rãnh: dời 1 trang.
 * - Sau đó chỉnh first để mục đang chọn luôn nằm trong vùng nhìn thấy.
 * @return bool: true nếu phím này đã được xử lý (là phím cuộn)
 */
bool scrollinput(int key, int& selected, int& first, int total, int visible, int barX, int barY, int barH) {
	int old = selected;
	if (key == _keyup || key == CMD_WHEELUP) selected--;
	else if (key == _keydown || key == CMD_WHEELDOWN) selected++;
	else if (key == CMD_CLICK && _mouseX == barX && _mouseY >= barY && _mouseY < barY + barH) {
		if (_mouseY == barY) selected--;                         // Click ▲
		else if (_mouseY == barY + barH - 1) selected++;         // Click ▼
		else if (_mouseY < barY + barH / 2) selected -= visible; // Click nửa trên rãnh: lên 1 trang
		else selected += visible;                                // Click nửa dưới rãnh: xuống 1 trang
	}
	else return false;

	selected = max(0, min(total - 1, selected));
	if (selected < first) first = selected;                       // Mục chọn ở trên vùng nhìn -> cuộn lên
	if (selected >= first + visible) first = selected - visible + 1; // ... ở dưới -> cuộn xuống
	if (selected != old) playsfx(SFX_MOVE);
	return true;
}

/**
 * @brief Vẽ 1 slot trong danh sách (khung cao 4 dòng, rộng 74 cột, bắt đầu cột 22).
 * - Dòng 1: tên slot + ngày giờ lưu. Dòng 2: chế độ chơi, số nước, lượt tiếp theo. Trống thì "(Trong)".
 * - Slot đang chọn: viền đôi màu vàng và dấu ">".
 */
void drawslot(int slot, int y, bool choosing) {
	const int x = 22, inner = 72;
	bool turn = true;
	int moves = 0, level = 0;
	string when, info;
	bool used = peekSlot(slot, turn, moves, level, when);
	if (used) {
		string mode = (level == 0) ? "2 nguoi" : "Voi may (" + botlevelname(level) + ")";
		info = mode + "  |  " + to_string(moves) + " nuoc  |  Luot tiep: " + (turn ? "X" : "O");
	}
	else
		info = "(Trong)";
	string title = (choosing ? " > Slot " : "   Slot ") + to_string(slot + 1);
	if (used && when != "") title += "     Luu luc: " + when;

	string edge = choosing ? "═" : "─";
	string horiz;
	for (int i = 0; i < inner; i++) horiz += edge;
	setcolor(choosing ? 14 : COLOR_DIM);
	gotoXY(x, y);     cout << (choosing ? "╔" : "┌") << horiz << (choosing ? "╗" : "┐");
	gotoXY(x, y + 1); cout << (choosing ? "║" : "│");
	setcolor(choosing ? 14 : COLOR_TEXT);                     cout << padright(title, inner);
	setcolor(choosing ? 14 : COLOR_DIM);                      cout << (choosing ? "║" : "│");
	gotoXY(x, y + 2); cout << (choosing ? "║" : "│");
	setcolor(used ? (choosing ? 11 : COLOR_TEXT) : COLOR_DIM); cout << padright("     " + info, inner);
	setcolor(choosing ? 14 : COLOR_DIM);                      cout << (choosing ? "║" : "│");
	gotoXY(x, y + 3); cout << (choosing ? "╚" : "└") << horiz << (choosing ? "╝" : "┘");
	setcolor(COLOR_TEXT);
}

/**
 * @brief [MỚI] Màn hình chọn slot, dùng chung cho LƯU (saving = true) và TẢI (saving = false).
 * - 10 slot nhưng mỗi lúc chỉ thấy 4 slot -> có thanh cuộn bên phải (cuộn bằng phím, con lăn, click ▲▼).
 * - Enter / click vào slot: chọn. Tải mà slot trống -> báo lỗi. Lưu đè slot có sẵn -> hỏi lại Y/N.
 * - X: xóa slot đang chọn (hỏi lại Y/N). ESC / click phải: quay lại.
 * @return int: slot được chọn (0..SAVE_SLOTS-1), hoặc -1 nếu quay lại
 */
int slotpicker(bool saving) {
	const int VISIBLE = 4;                  // Số slot thấy cùng lúc
	const int listY = 6, rowH = 4, gap = 1; // Slot đầu ở dòng 6, mỗi slot cao 4 dòng + 1 dòng cách
	const int barX = 97, barY = 6, barH = VISIBLE * (rowH + gap) - gap;
	const int msgY = 25;
	int selected = 0, first = 0;

	clearscreen();
	showcursor(false);
	drawframe(19, 4, 82, 23, COLOR_FRAME);
	neontitle(54, 2, saving ? "SAVE GAME" : "LOAD GAME");
	setcolor(COLOR_DIM);
	gotoXY(21, 27);
	cout << "Enter/click: " << (saving ? "luu" : "tai") << "  |  X: xoa slot  |  Lan chuot, mui ten: cuon  |  ESC: quay lai";

	bool redraw = true;
	while (1) {
		if (redraw) {
			for (int i = 0; i < VISIBLE; i++)
				drawslot(first + i, listY + i * (rowH + gap), first + i == selected);
			drawscrollbar(barX, barY, barH, SAVE_SLOTS, VISIBLE, first);
			redraw = false;
		}
		int key = readkey(true);
		if (key == CMD_HOVER) {   // [MỚI] Rê chuột lên slot nào thì chọn slot đó
			int dy = _mouseY - listY;
			if (_mouseX >= 22 && _mouseX <= 95 && dy >= 0 && dy % (rowH + gap) < rowH && dy / (rowH + gap) < VISIBLE) {
				int now = first + dy / (rowH + gap);
				if (now != selected) {
					selected = now;
					playsfx(SFX_MOVE);
					redraw = true;
				}
			}
			continue;
		}
		if (scrollinput(key, selected, first, SAVE_SLOTS, VISIBLE, barX, barY, barH)) {
			gotoXY(22, msgY); cout << string(74, ' ');   // Xóa thông báo cũ
			redraw = true;
			continue;
		}
		if (key == 27) return -1;

		if (key == CMD_CLICK) {   // Click vào 1 slot = chọn slot đó rồi Enter
			int dy = _mouseY - listY;
			if (_mouseX < 22 || _mouseX > 95 || dy < 0 || dy % (rowH + gap) >= rowH || dy / (rowH + gap) >= VISIBLE) continue;
			selected = first + dy / (rowH + gap);
			for (int i = 0; i < VISIBLE; i++)
				drawslot(first + i, listY + i * (rowH + gap), first + i == selected);
			key = _keyenter;
		}

		bool turn; int moves, level; string when;
		bool used = peekSlot(selected, turn, moves, level, when);

		if (key == 'X') {   // Xóa slot
			if (!used) continue;
			gotoXY(22, msgY); setcolor(12);
			cout << padright("Xoa slot " + to_string(selected + 1) + "? Y = co, phim khac = khong", 74);
			setcolor(COLOR_TEXT);
			if (readkey() == 'Y') {
				deleteSlot(selected);
				playsfx(SFX_UNDO);
			}
			gotoXY(22, msgY); cout << string(74, ' ');
			redraw = true;
			continue;
		}
		if (key != _keyenter) continue;

		playsfx(SFX_SELECT);
		if (!saving && !used) {
			playsfx(SFX_ERROR);
			gotoXY(22, msgY); setcolor(12);
			cout << padright("Slot " + to_string(selected + 1) + " trong hoac file bi hong, chon slot khac!", 74);
			setcolor(COLOR_TEXT);
			continue;
		}
		if (saving && used) {
			gotoXY(22, msgY); setcolor(14);
			cout << padright("Slot " + to_string(selected + 1) + " da co du lieu. Ghi de? Y = co, phim khac = khong", 74);
			setcolor(COLOR_TEXT);
			int answer = readkey();
			gotoXY(22, msgY); cout << string(74, ' ');
			if (answer != 'Y' && answer != CMD_CLICK) continue;
		}
		return selected;
	}
}

/**
 * @brief Màn hình Load Game: chọn slot rồi chơi tiếp ván đã lưu (đúng chế độ, luật, lịch sử đã lưu).
 */
void loadgamescreen() {
	int slot = slotpicker(false);
	if (slot < 0) return;
	if (loadGameData(slotFileName(slot)))
		playgame(true);
}

/**
 * @brief Hộp thoại tạm dừng (Pause) giữa trận.
 * @return int: 1 nếu chọn Continue, 2 nếu chọn Exit
 */
int pausescreen() {
	showcursor(false);
	const int boxX = 47;
	const int boxY = 11;

	setcolor(11);
	gotoXY(boxX, boxY);     cout << "+--------------------------+";
	gotoXY(boxX, boxY + 1); cout << "|        PAUSE GAME        |";
	gotoXY(boxX, boxY + 2); cout << "+--------------------------+";
	gotoXY(boxX, boxY + 3); cout << "|                          |";
	gotoXY(boxX, boxY + 4); cout << "|     Continue             |";
	gotoXY(boxX, boxY + 5); cout << "|                          |";
	gotoXY(boxX, boxY + 6); cout << "|     Exit                 |";
	gotoXY(boxX, boxY + 7); cout << "|                          |";
	gotoXY(boxX, boxY + 8); cout << "+--------------------------+";

	const int startX = boxX + 4;
	const int startY = boxY + 4;
	const int step = 2;
	const int totaloption = 2;

	int option = 1;
	setcolor(14);
	movearrow(startX, startY, step, option, option, 22, 11);

	while (1) {
		int move = readkey(true);   // true: nhận cả sự kiện rê chuột
		if (move == CMD_HOVER) {   // [MỚI] Rê chuột lên mục nào thì chọn mục đó (chưa vào)
			int hovered = clickedoption(startY, step, totaloption);
			if (hovered != 0 && hovered != option && _mouseX >= startX - 2 && _mouseX <= startX + 22) {
				movearrow(startX, startY, step, option, hovered, 22, 11);
				option = hovered;
			}
			continue;
		}
		if (move == CMD_CLICK) {   // [MỚI] Click chuột trái = chọn mục đó rồi Enter
			int clicked = clickedoption(startY, step, totaloption);
			if (clicked == 0) continue;   // Click ra ngoài các mục -> bỏ qua
			if (clicked != option) movearrow(startX, startY, step, option, clicked, 22, 11);
			option = clicked;
			move = _keyenter;
		}
		if (move == _keyenter) playsfx(SFX_SELECT);   // [MỚI] Tiếng chọn
		int preoption = option;
		if (move == _keydown)
			option = (option == totaloption) ? 1 : option + 1;
		else if (move == _keyup)
			option = (option == 1) ? totaloption : option - 1;
		else if (move == _keyenter) {
			setcolor(7);
			showcursor(true);
			return option;
		}

		if (option != preoption) {
			setcolor(14);
			movearrow(startX, startY, step, preoption, option, 22, 11);
		}
	}
}

/**
 * @brief Hộp thoại hỏi lưu ván cờ trước khi thoát.
 * - [SỬA] Không bắt gõ tên file nữa (trước đây gõ bừa tạo ra file lạ như "ksdjahf",
 *   và màn hình Load cũng không tìm được file đó). Giờ người chơi bấm phím 1, 2 hoặc 3
 *   để lưu vào slot tương ứng. Màn hình Load đọc đúng các slot này.
 * - [SỬA] Xong thì chỉ return, không tự gọi mainscreen().
 */
void exitconfirmscreen() {
	showcursor(false);
	const int boxX = 47;
	const int boxY = 11;

	setcolor(11);
	gotoXY(boxX, boxY);     cout << "+--------------------------+";
	gotoXY(boxX, boxY + 1); cout << "|     BAN CO MUON LUU?     |";
	gotoXY(boxX, boxY + 2); cout << "+--------------------------+";
	gotoXY(boxX, boxY + 3); cout << "|                          |";
	gotoXY(boxX, boxY + 4); cout << "|     Save Game            |";
	gotoXY(boxX, boxY + 5); cout << "|                          |";
	gotoXY(boxX, boxY + 6); cout << "|     Don't Save           |";
	gotoXY(boxX, boxY + 7); cout << "|                          |";
	gotoXY(boxX, boxY + 8); cout << "+--------------------------+";

	const int startX = boxX + 4;
	const int startY = boxY + 4;
	const int step = 2;
	const int totaloption = 2;

	int option = 1;
	setcolor(14);
	movearrow(startX, startY, step, option, option, 22, 11);

	while (1) {
		int move = readkey(true);   // true: nhận cả sự kiện rê chuột
		if (move == CMD_HOVER) {   // [MỚI] Rê chuột lên mục nào thì chọn mục đó (chưa vào)
			int hovered = clickedoption(startY, step, totaloption);
			if (hovered != 0 && hovered != option && _mouseX >= startX - 2 && _mouseX <= startX + 22) {
				movearrow(startX, startY, step, option, hovered, 22, 11);
				option = hovered;
			}
			continue;
		}
		if (move == CMD_CLICK) {   // [MỚI] Click chuột trái = chọn mục đó rồi Enter
			int clicked = clickedoption(startY, step, totaloption);
			if (clicked == 0) continue;   // Click ra ngoài các mục -> bỏ qua
			if (clicked != option) movearrow(startX, startY, step, option, clicked, 22, 11);
			option = clicked;
			move = _keyenter;
		}
		if (move == _keyenter) playsfx(SFX_SELECT);   // [MỚI] Tiếng chọn
		int preoption = option;
		if (move == _keydown)
			option = (option == totaloption) ? 1 : option + 1;
		else if (move == _keyup)
			option = (option == 1) ? totaloption : option - 1;
		else if (move == _keyenter) {
			if (option == 2) {          // Don't Save
				setcolor(7);
				return;
			}

			// [SỬA] Save Game: mở danh sách 10 slot (cuộn được) để chọn chỗ lưu
			int slot = slotpicker(true);
			if (slot < 0) {         // Bấm ESC ở danh sách slot -> thoát mà không lưu
				setcolor(COLOR_TEXT);
				return;
			}
			bool ok = saveGameData(slotFileName(slot));
			gotoXY(22, 25);
			setcolor(ok ? 10 : 12);
			cout << padright(ok ? "Da luu vao slot " + to_string(slot + 1) + "!" : "Loi khi luu file!", 74);
			Sleep(900);
			setcolor(COLOR_TEXT);
			return;
		}

		if (option != preoption) {
			setcolor(14);
			movearrow(startX, startY, step, preoption, option, 22, 11);
		}
	}
}

/**
 * @brief [MỚI] Vẽ màn hình chọn độ khó Bot (tách ra để vẽ lại được khi quay về từ màn hình chọn luật).
 */
void drawpvbscreen(int option) {
	clearscreen();
	showcursor(false);
	const int startX = 40;
	const int startY = 11;
	const int step = 4;

	drawframe(36, 9, 54, 13, COLOR_FRAME);   // [MỚI] Khung
	neontitle(54, 7, "CHON DO KHO");
	string level[] = { "Easy", "Medium", "Hard" };
	string note[] = { "may hay danh lung tung", "chon nuoc tot nhat truoc mat", "nghi truoc 4 nuoc" };
	for (int i = 0; i < 3; i++) {
		gotoXY(startX + 2, startY + step * i);
		cout << padright(level[i], 10);
		setcolor(8);
		cout << "(" << note[i] << ")";
		setcolor(7);
	}
	movearrow(startX, startY, step, option, option, 12);
}

/**
 * @brief Màn hình chọn độ khó Bot (Easy, Medium, Hard).
 * - Enter: [MỚI] chọn luật, rồi bắt đầu chơi với Bot ở mức đang chọn. Bạn luôn cầm X, đi trước.
 * - ESC ở màn hình chọn luật: quay lại màn hình này. ESC ở đây: trả về false.
 * @return bool: true nếu đã vào chơi, false nếu bấm ESC quay lại
 */
bool PvBscreen() {
	const int startX = 40;
	const int startY = 11;
	const int step = 4;
	const int totaloption = 3;

	int option = 1;
	drawpvbscreen(option);

	while (1) {
		int move = readkey(true);   // true: nhận cả sự kiện rê chuột
		if (move == CMD_HOVER) {   // [MỚI] Rê chuột lên mục nào thì chọn mục đó (chưa vào)
			int hovered = clickedoption(startY, step, totaloption);
			if (hovered != 0 && hovered != option && _mouseX >= startX - 2 && _mouseX <= startX + 12) {
				movearrow(startX, startY, step, option, hovered, 12);
				option = hovered;
			}
			continue;
		}
		if (move == CMD_CLICK) {   // [MỚI] Click chuột trái = chọn mục đó rồi Enter
			int clicked = clickedoption(startY, step, totaloption);
			if (clicked == 0) continue;   // Click ra ngoài các mục -> bỏ qua
			if (clicked != option) movearrow(startX, startY, step, option, clicked, 12);
			option = clicked;
			move = _keyenter;
		}
		if (move == _keyenter) playsfx(SFX_SELECT);   // [MỚI] Tiếng chọn
		int preoption = option;

		if (move == _keyup) {
			option = (option == 1) ? totaloption : option - 1;
		}
		else if (move == _keydown) {
			option = (option == totaloption) ? 1 : option + 1;
		}
		else if (move == _keyenter) {
			if (rulescreen()) {
				PvB(option);   // option: 1 = Easy, 2 = Medium, 3 = Hard
				return true;
			}
			drawpvbscreen(option);
			continue;
		}
		else if (move == 27)
			return false;
		if (option != preoption) {
			movearrow(startX, startY, step, preoption, option, 12);
		}
	}
}

// ======================================================================
//                    SETTING: DANH SÁCH CUỘN ĐƯỢC
// ======================================================================
// Mỗi mục cài đặt được mô tả bằng 1 dòng trong bảng SETTING_ITEMS (tên, loại, lời giải thích).
// Muốn thêm mục mới: thêm 1 dòng vào bảng, rồi thêm cách đọc/đổi giá trị trong các hàm bên dưới.
// Danh sách dài hơn khung nên có thanh cuộn (giống danh sách slot).

enum SettingType { ST_TOGGLE, ST_PERCENT, ST_TIME, ST_KEY, ST_ACTION };
struct SettingItem {
	const char* label;   // Tên hiện trên màn hình
	SettingType type;    // Loại: bật/tắt, phần trăm, thời gian, phím, hành động
	const char* help;    // Lời giải thích hiện bên dưới danh sách
};
static const SettingItem SETTING_ITEMS[] = {
	{ "Music",         ST_TOGGLE,  "Bat / tat nhac nen (file music\\bgm.mp3)" },
	{ "Music Volume",  ST_PERCENT, "Am luong nhac nen, moi buoc 10%" },
	{ "Sound FX",      ST_TOGGLE,  "Tieng danh co, chon menu, thang / thua ..." },
	{ "Block 2 Ends",  ST_TOGGLE,  "Luat mac dinh: bi chan ca 2 dau thi chua thang" },
	{ "Time/Turn",     ST_TIME,    "Gioi han giay moi luot, het gio la thua van" },
	{ "Neon Effect",   ST_TOGGLE,  "Tieu de va thanh menu chop nhu bien neon" },
	{ "Move Up",       ST_KEY,     "Enter roi bam phim moi (khong dung U, H)" },
	{ "Move Down",     ST_KEY,     "Enter roi bam phim moi (khong dung U, H)" },
	{ "Move Left",     ST_KEY,     "Enter roi bam phim moi (khong dung U, H)" },
	{ "Move Right",    ST_KEY,     "Enter roi bam phim moi (khong dung U, H)" },
	{ "Reset Default", ST_ACTION,  "Enter: dua tat ca cai dat ve mac dinh" }
};
static const int SETTING_COUNT = sizeof(SETTING_ITEMS) / sizeof(SETTING_ITEMS[0]);   // Số mục = kích thước mảng / kích thước 1 phần tử
static const int TIME_VALUES[5] = { 0, 15, 30, 60, 120 };   // Các mức giới hạn giờ (0 = tắt)

// Mục bật/tắt thứ i đang trỏ vào biến nào
static bool* toggleof(int i) {
	if (i == 0) return &_music;
	if (i == 2) return &_sound;
	if (i == 3) return &_block2ends;
	if (i == 5) return &_neon;
	return nullptr;
}

// Mục phím thứ i (6..9) đang trỏ vào biến phím nào
static int* keyof(int i) {
	int* keys[4] = { &_keyup, &_keydown, &_keyleft, &_keyright };
	return (i >= 6 && i <= 9) ? keys[i - 6] : nullptr;
}

// Chữ hiện ở cột giá trị
static string settingvalue(int i) {
	switch (SETTING_ITEMS[i].type) {
	case ST_TOGGLE:  return *toggleof(i) ? "<  ON  >" : "<  OFF >";
	case ST_PERCENT: return "< " + padright(to_string(_volume) + "%", 4) + " >";
	case ST_TIME:    return "< " + padright(_timelimit == 0 ? "OFF" : to_string(_timelimit) + "s", 4) + " >";
	case ST_KEY:     return string("[ ") + (char)*keyof(i) + " ]";
	default:         return ">> Enter <<";
	}
}

/**
 * @brief Đổi giá trị mục i. dir = +1 (phải) hoặc -1 (trái). wrap = true: hết thì quay vòng (khi click).
 */
static void changevalue(int i, int dir, bool wrap) {
	SettingType type = SETTING_ITEMS[i].type;
	if (type == ST_TOGGLE) {
		bool* v = toggleof(i);
		*v = !*v;
	}
	else if (type == ST_PERCENT) {
		_volume += dir * 10;
		if (_volume > 100) _volume = wrap ? 0 : 100;
		if (_volume < 0) _volume = wrap ? 100 : 0;
	}
	else if (type == ST_TIME) {
		int idx = 0;
		for (int k = 0; k < 5; k++)
			if (TIME_VALUES[k] == _timelimit) idx = k;
		idx += dir;
		if (idx > 4) idx = wrap ? 0 : 4;
		if (idx < 0) idx = wrap ? 4 : 0;
		_timelimit = TIME_VALUES[idx];
	}
	else return;
	if (i == 0 || i == 1) updatemusic();   // Bật/tắt nhạc, đổi âm lượng có hiệu lực ngay
	playsfx(SFX_MOVE);
}

// Đưa mọi cài đặt về mặc định
static void resetdefaults() {
	_music = true;  _volume = 50;  _sound = true;  _block2ends = true;  _timelimit = 0;  _neon = true;
	_keyup = 'W';  _keydown = 'S';  _keyleft = 'A';  _keyright = 'D';
	updatemusic();
	playsfx(SFX_UNDO);
}

/**
 * @brief Màn hình Setting: danh sách 11 mục, thấy 7 mục cùng lúc, có thanh cuộn bên phải.
 * - Lên/xuống, lăn chuột, click ▲▼: chọn mục (danh sách tự cuộn theo).
 * - Trái/phải hoặc click dấu < >: đổi giá trị. Enter hoặc click vào mục: giá trị kế tiếp / đổi phím / reset.
 * - Rê chuột lên mục nào thì mục đó được chọn.
 * - ESC: LƯU cài đặt vào settings.txt rồi quay về menu.
 */
void settingscreen() {
	const int VISIBLE = 7, listX = 37, listY = 7, step = 2, rowW = 44;
	const int barX = 83, barY = 7, barH = VISIBLE * step - 1;
	const int helpY = 22;
	int selected = 0, first = 0;

	clearscreen();
	showcursor(false);
	drawframe(34, 4, 52, 22, COLOR_FRAME);
	neontitle(56, 2, "SETTINGS");
	setcolor(COLOR_DIM);
	gotoXY(26, 27);
	cout << "Trai/Phai: doi gia tri  |  Enter/click: chon  |  ESC: luu & quay lai";

	bool redraw = true;
	while (1) {
		// Vẽ các mục đang thấy, thanh cuộn, lời giải thích, thanh sáng (chỉ khi có thay đổi)
		if (redraw) {
		for (int v = 0; v < VISIBLE; v++) {
			int i = first + v;
			gotoXY(listX, listY + v * step);
			setcolor(i == selected ? 14 : COLOR_TEXT);
			cout << (i == selected ? "> " : "  ") << padright(SETTING_ITEMS[i].label, 18) << padright(settingvalue(i), rowW - 20);
		}
		drawscrollbar(barX, barY, barH, SETTING_COUNT, VISIBLE, first);
		setcolor(11);
		gotoXY(listX, helpY);
		cout << padright(SETTING_ITEMS[selected].help, rowW);
		movearrow(listX, listY, step, selected - first + 1, selected - first + 1, rowW);   // Thanh sáng
		redraw = false;
		}

		int key = readkey(true);
		int dy = _mouseY - listY;   // Chuột đang ở dòng thứ mấy của danh sách
		bool onRow = (_mouseX >= listX && _mouseX < listX + rowW && dy >= 0 && dy % step == 0 && dy / step < VISIBLE);
		if (key == CMD_HOVER) {     // [MỚI] Rê chuột lên mục nào thì chọn mục đó
			if (onRow && first + dy / step != selected) {
				selected = first + dy / step;
				playsfx(SFX_MOVE);
				redraw = true;
			}
			continue;
		}
		redraw = true;              // Mọi thao tác khác: vẽ lại sau khi xử lý
		if (scrollinput(key, selected, first, SETTING_COUNT, VISIBLE, barX, barY, barH)) continue;
		if (key == 27) {
			savesettings();
			return;
		}
		if (key == CMD_CLICK) {   // Click vào 1 mục
			if (!onRow) continue;
			selected = first + dy / step;
			SettingType t = SETTING_ITEMS[selected].type;
			int valueX = listX + 20;   // Cột bắt đầu của giá trị, vd "<  ON  >"
			if (t == ST_TOGGLE || t == ST_PERCENT || t == ST_TIME) {
				// [MỚI] Click đúng dấu "<" thì giảm, đúng dấu ">" thì tăng
				if (_mouseX >= valueX && _mouseX <= valueX + 1) { changevalue(selected, -1, false); continue; }
				if (_mouseX >= valueX + 6 && _mouseX <= valueX + 8) { changevalue(selected, 1, false); continue; }
			}
			key = _keyenter;      // Click chỗ khác trên dòng = như bấm Enter
		}

		SettingType type = SETTING_ITEMS[selected].type;
		bool valueType = (type == ST_TOGGLE || type == ST_PERCENT || type == ST_TIME);
		if (valueType && (key == _keyleft || key == _keyright))
			changevalue(selected, key == _keyright ? 1 : -1, false);
		else if (valueType && key == _keyenter)
			changevalue(selected, 1, true);
		else if (type == ST_ACTION && key == _keyenter)
			resetdefaults();
		else if (type == ST_KEY && key == _keyenter) {
			gotoXY(listX, helpY);
			setcolor(14);
			cout << padright(string("Bam phim moi cho ") + SETTING_ITEMS[selected].label + " ...", rowW);
			int newKey = readkey();

			// Hợp lệ: ký tự in được (chữ, số, dấu), không phải U/H, không trùng phím của hướng khác
			bool valid = (newKey >= 33 && newKey <= 126 && newKey != KEY_UNDO && newKey != KEY_HINT);
			for (int k = 6; k <= 9; k++)
				if (k != selected && *keyof(k) == newKey) valid = false;
			if (valid) {
				*keyof(selected) = newKey;
				playsfx(SFX_SELECT);
			}
			else {
				playsfx(SFX_ERROR);
				gotoXY(listX, helpY);
				setcolor(12);
				cout << padright("Phim khong hop le hoac bi trung!", rowW);
				Sleep(900);
			}
		}
	}
}

// ======================================================================
//                              CREDITS
// ======================================================================

/**
 * @brief [MỚI] Màn hình Credits: chữ chạy từ dưới lên như cuối phim.
 * - Tự cuộn mỗi 0,4 giây. Lên/xuống, lăn chuột, click ▲▼: tự cuộn tay (tạm dừng chạy tự động 3 giây).
 * - ESC, Enter hoặc click phải: quay lại menu.
 * - TODO: sửa các dòng "(dien ...)" trong mảng lines thành thông tin của bạn / nhóm bạn.
 */
void creditscreen() {
	struct Line { string text; int color; };
	const vector<Line> lines = {
		{ "CARO 12 x 12", 14 },
		{ "NEON SUNSET EDITION", 13 },
		{ "", 7 },
		{ "~ Do an mon Nhap mon lap trinh ~", 11 },
		{ "", 7 },
		{ "--- NHOM THUC HIEN ---", 12 },
		{ "Ho ten: (dien ten cua ban)", 7 },
		{ "MSSV: (dien MSSV)", 7 },
		{ "Lop: (dien lop)", 7 },
		{ "", 7 },
		{ "--- GIANG VIEN HUONG DAN ---", 12 },
		{ "(dien ten giang vien)", 7 },
		{ "", 7 },
		{ "--- LAP TRINH ---", 12 },
		{ "Ngon ngu: C++", 7 },
		{ "Giao dien: Windows Console API", 7 },
		{ "Am thanh: thu vien winmm", 7 },
		{ "Cong cu: Visual Studio, VS Code", 7 },
		{ "", 7 },
		{ "--- TINH NANG ---", 12 },
		{ "Choi 2 nguoi / choi voi may 3 cap do", 7 },
		{ "May: cham diem + Minimax, cat tia Alpha-Beta", 7 },
		{ "Undo, goi y nuoc di, dong ho tung luot", 7 },
		{ "Luu / tai 10 slot, thong ke ket qua", 7 },
		{ "Dieu khien bang ban phim va chuot", 7 },
		{ "Giao dien neon hoang hon", 7 },
		{ "", 7 },
		{ "--- AM THANH ---", 12 },
		{ "Hieu ung: tu tong hop bang song am", 7 },
		{ "Nhac nen: (ten bai hat - tac gia)", 7 },
		{ "", 7 },
		{ "--- HO TRO ---", 12 },
		{ "Tro ly lap trinh: Claude (Anthropic)", 7 },
		{ "", 7 },
		{ "", 7 },
		{ "CAM ON BAN DA CHOI!", 14 },
		{ "*  *  *", 13 }
	};
	const int VISIBLE = 18, x1 = 26, width = 64, top = 6;
	const int barX = 92, barY = 6, barH = VISIBLE;
	// Thêm VISIBLE dòng trống ở đầu -> chữ bắt đầu chạy lên từ đáy khung
	const int total = (int)lines.size() + VISIBLE;
	const int maxFirst = total - VISIBLE;

	clearscreen();
	showcursor(false);
	drawframe(23, 4, 72, 22, COLOR_FRAME);
	neontitle(56, 2, "CREDITS");
	setcolor(COLOR_DIM);
	gotoXY(30, 27);
	cout << "Lan chuot / mui ten: cuon   |   ESC, Enter, click phai: quay lai";

	int first = 0, frame = 0, pauseUntil = 0;
	bool redraw = true;
	while (1) {
		if (redraw) {
			for (int v = 0; v < VISIBLE; v++) {
				int idx = first + v - VISIBLE;   // Âm = dòng trống đệm ở đầu
				string text = (idx >= 0 && idx < (int)lines.size()) ? lines[idx].text : "";
				int pad = (width - (int)text.size()) / 2;   // Căn giữa
				setcolor(idx >= 0 && idx < (int)lines.size() ? lines[idx].color : COLOR_TEXT);
				gotoXY(x1, top + v);
				cout << string(pad, ' ') << padright(text, width - pad);
			}
			drawscrollbar(barX, barY, barH, total, VISIBLE, first);
			redraw = false;
		}

		int key = pollinput();
		if (key == 27 || key == _keyenter) {
			playsfx(SFX_SELECT);
			return;
		}
		int old = first;
		if (key == _keyup || key == CMD_WHEELUP) first--;
		if (key == _keydown || key == CMD_WHEELDOWN) first++;
		if (key == CMD_CLICK && _mouseX == barX) {
			if (_mouseY == barY) first--;
			else if (_mouseY == barY + barH - 1) first++;
		}
		if (first != old) pauseUntil = frame + 60;   // Người chơi tự cuộn -> dừng tự chạy 3 giây (60 x 50ms)

		// Tự cuộn 1 dòng mỗi 8 khung hình (0,4 giây), tới cuối thì dừng
		if (frame >= pauseUntil && frame % 8 == 0) first++;
		first = max(0, min(maxFirst, first));
		if (first != old) redraw = true;

		neontick();
		Sleep(50);
		frame++;
	}
}

/**
 * @brief Xử lý kết quả sau mỗi nước đi.
 * - winner == 2: chưa kết thúc -> đổi lượt.
 * - Còn lại: in thông báo thắng/hòa bên dưới bàn cờ (thắng thì có hiệu ứng nhấp nháy).
 * @return int: chính giá trị winner
 */
int finish(int winner) {
	if (winner == 2) {
		_turn = !_turn;
		return winner;
	}
	gotoXY(0, _a[boardsize - 1][boardsize - 1].y + 2);
	switch (winner) {
	case 1:
		setcolor(12);
		cout << "Nguoi choi 1 da thang va nguoi choi 2 da thua";
		playsfx(SFX_WIN);
		wineffect(winner);
		break;
	case -1:
		setcolor(10);
		cout << "Nguoi choi 2 da thang va nguoi choi 1 da thua";
		playsfx(_botlevel > 0 ? SFX_LOSE : SFX_WIN);   // [MỚI] Chơi với máy mà máy (O) thắng -> nhạc thua
		wineffect(winner);
		break;
	case 0:
		setcolor(14);
		cout << "Hai nguoi choi hoa nhau!";
		playsfx(SFX_DRAW);
		break;
	}
	setcolor(7);
	drawbanner(winner);   // [MỚI] Bảng kết quả kiểu neon
	return winner;
}

/**
 * @brief [MỚI] Bảng kết quả kiểu neon ở góc dưới bảng thông tin (cột 88..118, dòng 21..25).
 * - Chơi với máy: thắng -> "NHIEM VU HOAN THANH", thua -> "THAT BAI".
 * - Chơi 2 người: "X CHIEN THANG" / "O CHIEN THANG". Hòa: "HOA CO".
 */
void drawbanner(int result) {
	string title, sub;
	int color;
	bool bot = (_botlevel > 0);
	if (result == 0) { title = "HOA CO"; sub = "Ngang tai ngang suc!"; color = 14; }
	else if (bot && result == 1) { title = "NHIEM VU HOAN THANH"; sub = "Ban da ha guc may!"; color = 10; }
	else if (bot) { title = "THAT BAI"; sub = "May da thang lan nay"; color = 12; }
	else { title = string(result == 1 ? "X" : "O") + " CHIEN THANG"; sub = "Tran dau tuyet voi!"; color = result == 1 ? 12 : 10; }

	const int x = 88, y = 21, w = 31;
	drawframe(x, y, w, 5, color);
	setcolor(color);
	gotoXY(x + 1, y + 1); cout << padright("", w - 2);
	gotoXY(x + 1 + (w - 2 - (int)title.size()) / 2, y + 1); cout << title;
	setcolor(COLOR_TEXT);
	gotoXY(x + 1, y + 2); cout << padright("", w - 2);
	gotoXY(x + 1 + (w - 2 - (int)sub.size()) / 2, y + 2); cout << sub;
	setcolor(COLOR_DIM);
	gotoXY(x + 1, y + 3); cout << padright("", w - 2);
	gotoXY(x + 5, y + 3); cout << "*  *  *  *  *  *  *  *";
	setcolor(COLOR_TEXT);
}

/**
 * @brief Hỏi người chơi có muốn chơi ván mới không.
 * @return int: 'Y' để chơi tiếp, phím khác để dừng
 */
int askcontinue() {
	gotoXY(0, _a[boardsize - 1][boardsize - 1].y + 3);
	cout << "Choi van moi? Y hoac click trai = Co | N hoac click phai = Khong: ";
	while (1) {
		int key = readkey();
		if (key == CMD_CLICK || key == 'Y') return 'Y';   // Click trái hoặc Y = chơi tiếp
		if (key == 'N' || key == 27) return 'N';          // N, ESC hoặc click phải = dừng
		// [MỚI] Phím khác (kể cả lăn chuột) thì bỏ qua, tránh lỡ tay thoát ván
	}
}
