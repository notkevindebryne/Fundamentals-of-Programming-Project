#include "config.h"

// ======================================================================
//                ĐỌC BÀN PHÍM VÀ CHUỘT (Windows Console API)
// ======================================================================
// _getch() chỉ đọc được bàn phím. Để đọc cả CHUỘT, ta dùng ReadConsoleInput():
// Windows xếp mọi thứ người dùng làm (bấm phím, nhả phím, di chuột, click...) thành
// một hàng đợi các "sự kiện" (INPUT_RECORD). Ta lấy từng sự kiện ra, giữ lại cái cần
// (phím được BẤM XUỐNG, click chuột) và bỏ qua phần còn lại.

int _mouseX = 0, _mouseY = 0;   // Vị trí click chuột trái gần nhất (cột, dòng trên màn hình)

/**
 * @brief [MỚI] Cấu hình cửa sổ console để nhận được chuột.
 * - ENABLE_MOUSE_INPUT: cho phép nhận sự kiện chuột.
 * - Tắt ENABLE_QUICK_EDIT_MODE: nếu để bật, click chuột sẽ BÔI ĐEN chữ (để copy) thay vì
 *   gửi click vào game, và chương trình còn bị "đóng băng" tới khi bỏ bôi đen.
 * - ENABLE_EXTENDED_FLAGS: bắt buộc phải có thì Windows mới chịu đổi cờ Quick Edit.
 */
void setupinput() {
	HANDLE hin = GetStdHandle(STD_INPUT_HANDLE);
	DWORD mode = 0;
	GetConsoleMode(hin, &mode);
	mode |= ENABLE_MOUSE_INPUT | ENABLE_EXTENDED_FLAGS;
	mode &= ~ENABLE_QUICK_EDIT_MODE;
	SetConsoleMode(hin, mode);
}

/**
 * @brief [MỚI] Lấy 1 sự kiện từ hàng đợi nếu có, KHÔNG đứng chờ.
 * @return int:
 *   - Mã phím IN HOA ('W', 'A', '1', 13 = Enter, 27 = ESC, ...). Phím mũi tên đổi thành phím di chuyển đang cài.
 *   - CMD_CLICK: click chuột trái (vị trí lưu ở _mouseX, _mouseY).
 *   - 27: click chuột phải (dùng như ESC: quay lại / tạm dừng).
 *   - CMD_WHEELUP / CMD_WHEELDOWN: lăn con lăn chuột (dùng để cuộn danh sách).
 *   - CMD_HOVER: chuột vừa rê sang vị trí khác (vị trí mới ở _mouseX, _mouseY).
 *   - CMD_NONE: hàng đợi đang trống.
 *   - -1: có sự kiện nhưng không dùng tới (nhả phím, di chuột, phím Shift, ...).
 */
int pollinput() {
	HANDLE hin = GetStdHandle(STD_INPUT_HANDLE);
	DWORD count = 0;
	GetNumberOfConsoleInputEvents(hin, &count);
	if (count == 0) return CMD_NONE;

	INPUT_RECORD rec;
	DWORD readcount = 0;
	ReadConsoleInputW(hin, &rec, 1, &readcount);
	if (readcount == 0) return CMD_NONE;

	if (rec.EventType == KEY_EVENT && rec.Event.KeyEvent.bKeyDown) {
		switch (rec.Event.KeyEvent.wVirtualKeyCode) {   // Mã phím "ảo" của Windows, không phụ thuộc chữ hoa/thường
		case VK_UP:     return _keyup;
		case VK_DOWN:   return _keydown;
		case VK_LEFT:   return _keyleft;
		case VK_RIGHT:  return _keyright;
		case VK_RETURN: return 13;
		case VK_ESCAPE: return 27;
		}
		wchar_t ch = rec.Event.KeyEvent.uChar.UnicodeChar;   // Ký tự của phím vừa bấm
		if (ch > 0 && ch < 128) return toupper((int)ch);
		return -1;
	}

	if (rec.EventType == MOUSE_EVENT) {
		const MOUSE_EVENT_RECORD& m = rec.Event.MouseEvent;
		// dwEventFlags == 0: nhấn hoặc nhả nút (không phải di chuột, cuộn, hay nhấp đúp).
		// Lúc NHẢ thì dwButtonState = 0 nên không lọt vào 2 if dưới -> mỗi click chỉ tính 1 lần.
		// [MỚI] Lăn con lăn: 16 bit cao của dwButtonState là số dương (lăn lên) hoặc âm (lăn xuống)
		if (m.dwEventFlags == MOUSE_WHEELED)
			return ((short)(m.dwButtonState >> 16) > 0) ? CMD_WHEELUP : CMD_WHEELDOWN;
		// [MỚI] Rê chuột: chỉ báo khi chuột sang ô khác (di trong cùng 1 ô thì bỏ qua cho đỡ tốn công)
		if (m.dwEventFlags == MOUSE_MOVED) {
			if (m.dwMousePosition.X == _mouseX && m.dwMousePosition.Y == _mouseY) return -1;
			_mouseX = m.dwMousePosition.X;
			_mouseY = m.dwMousePosition.Y;
			return CMD_HOVER;
		}
		if (m.dwEventFlags == 0) {
			if (m.dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED) {
				_mouseX = m.dwMousePosition.X;
				_mouseY = m.dwMousePosition.Y;
				return CMD_CLICK;
			}
			if (m.dwButtonState & RIGHTMOST_BUTTON_PRESSED)
				return 27;
		}
	}
	return -1;
}

/**
 * @brief Chờ tới khi người chơi bấm phím hoặc click chuột.
 * - Trả về giống pollinput() nhưng không bao giờ trả CMD_NONE hay -1 (gặp thì chờ tiếp).
 * - [MỚI] allowhover = false (mặc định): bỏ qua sự kiện rê chuột. Chỉ các màn hình biết xử lý
 *   rê chuột (menu, Setting, danh sách slot) mới gọi readkey(true).
 */
int readkey(bool allowhover) {
	while (1) {
		int k = pollinput();
		if (k == CMD_NONE) {
			neontick();  // [MỚI] Trong lúc chờ: cho biển hiệu neon chớp, thanh sáng nhấp nháy
			Sleep(10);   // Hàng đợi trống: nghỉ 10ms cho đỡ tốn CPU
			continue;
		}
		if (k == CMD_HOVER && !allowhover) continue;
		if (k != -1) return k;
	}
}

/**
 * @brief [MỚI] Xóa hết phím/click đang chờ trong hàng đợi.
 * - Dùng ngay sau khi máy đánh xong: nếu lúc máy đang nghĩ người chơi lỡ bấm Enter hay click,
 *   các thao tác đó bị bỏ, không biến thành nước đi ngoài ý muốn.
 */
void flushinput() {
	FlushConsoleInputBuffer(GetStdHandle(STD_INPUT_HANDLE));
}

/**
 * @brief [MỚI] Đổi tọa độ click trên màn hình (sx, sy) thành ô (r, c) của bàn cờ.
 * - Mỗi ô rộng 4 cột, cao 2 dòng, bắt đầu từ (BOARD_LEFT, BOARD_TOP).
 * - Click trúng đường kẻ thì tính vào ô bên trái / phía trên (dễ dùng hơn là bỏ qua).
 * @return bool: false nếu click ra ngoài bàn cờ
 */
bool screentocell(int sx, int sy, int& r, int& c) {
	int dx = sx - BOARD_LEFT;
	int dy = sy - BOARD_TOP;
	if (dx <= 0 || dy <= 0 || dx >= 4 * boardsize || dy >= 2 * boardsize) return false;
	c = (dx - 1) / 4;
	r = (dy - 1) / 2;
	return true;
}

/**
 * @brief Khởi tạo và thiết lập bàn cờ cho một ván chơi mới.
 */
void startgame() {
	clearscreen();
	resetdata();
	drawboard(boardsize);
	showcursor(true);
}

/**
 * @brief Dọn dẹp và kết thúc ván chơi (xóa màn hình).
 */
void exitgame() {
	setcolor(7);
	clearscreen();
}

/**
 * @brief Di chuyển con trỏ sang phải 1 ô cờ (mỗi ô rộng 4 ký tự).
 */
void moveright() {
	if (_X < _a[boardsize - 1][boardsize - 1].x) {
		_X += 4;
		gotoXY(_X, _Y);
	}
}

/**
 * @brief Di chuyển con trỏ sang trái 1 ô cờ.
 */
void moveleft() {
	if (_X > _a[0][0].x) {
		_X -= 4;
		gotoXY(_X, _Y);
	}
}

/**
 * @brief Di chuyển con trỏ lên trên 1 ô cờ (mỗi ô cao 2 dòng).
 */
void moveup() {
	if (_Y > _a[0][0].y) {
		_Y -= 2;
		gotoXY(_X, _Y);
	}
}

/**
 * @brief Di chuyển con trỏ xuống dưới 1 ô cờ.
 */
void movedown() {
	if (_Y < _a[boardsize - 1][boardsize - 1].y) {
		_Y += 2;
		gotoXY(_X, _Y);
	}
}

/**
 * @brief Điều hướng con trỏ bàn cờ theo phím bấm (so với phím cài trong Settings).
 */
void moveto(int direction) {
	if (direction == _keyleft) {
		moveleft();
	}
	else if (direction == _keydown) {
		movedown();
	}
	else if (direction == _keyright) {
		moveright();
	}
	else if (direction == _keyup) {
		moveup();
	}
}

// [MỚI] Vị trí nước Bot vừa đánh, dùng để tô nền cho người chơi dễ nhìn thấy (-1 = chưa có)
CellPos _lastbot = { -1, -1 };

// ================== ĐỒNG HỒ LƯỢT ĐI ==================
// steady_clock là "đồng hồ bấm giờ" của C++: chỉ chạy tới, không bị ảnh hưởng khi đổi giờ máy.
typedef std::chrono::steady_clock Clock;
Clock::time_point _turnstart = Clock::now();   // Thời điểm bắt đầu lượt hiện tại

// Bắt đầu tính giờ lại từ 0 cho lượt mới
void resetturnclock() {
	_turnstart = Clock::now();
}

// Số giây đã trôi qua kể từ đầu lượt
int turnelapsed() {
	return (int)std::chrono::duration_cast<std::chrono::seconds>(Clock::now() - _turnstart).count();
}

/**
 * @brief [MỚI] Chờ người chơi bấm phím, trong lúc chờ thì cập nhật đồng hồ.
 * - readkey() "đứng im" cho tới khi có phím, nên đồng hồ không chạy được.
 * - Ở đây ta dùng pollinput(): hàm này chỉ HỎI "có phím/click nào đang chờ không?" rồi trả lời ngay,
 *   không đứng chờ. Nhờ vậy vòng lặp vừa vẽ lại đồng hồ mỗi giây, vừa bắt được phím và chuột.
 * @return int: như readkey() (mã phím, CMD_CLICK, 27), hoặc KEY_TIMEOUT nếu hết giờ
 */
int waitkey() {
	int shown = -1;   // Số giây đang hiển thị (chỉ vẽ lại khi số giây đổi, tránh nhấp nháy)
	while (1) {
		int elapsed = turnelapsed();
		if (elapsed != shown) {
			drawclock(elapsed);
			shown = elapsed;
		}
		if (_timelimit > 0 && elapsed >= _timelimit)
			return KEY_TIMEOUT;
		int k = pollinput();
		if (k == CMD_NONE)
			Sleep(20);    // Chưa có gì: nghỉ 20ms cho đỡ tốn CPU
		else if (k != -1)
			return k;
	}
}

/**
 * @brief [MỚI] Vẽ quân O tại nước Bot vừa đánh, có nền xám để nổi bật.
 * - highlight = true: nền xám; false: vẽ lại màu bình thường (khi Bot đánh nước mới).
 */
void drawlastbot(bool highlight) {
	if (_lastbot.r < 0) return;
	gotoXY(_a[_lastbot.r][_lastbot.c].x, _a[_lastbot.r][_lastbot.c].y);
	setcolor(10, highlight ? 8 : 0);
	cout << "O";
	setcolor(7);
}

// [MỚI] Tìm lại nước gần nhất của Bot trong lịch sử (dùng sau khi Undo hoặc tải game)
void updatelastbot() {
	_lastbot = { -1, -1 };
	if (_botlevel == 0) return;
	for (int k = (int)_history.size() - 1; k >= 0; k--) {
		if (_a[_history[k].r][_history[k].c].c == -1) {
			_lastbot = _history[k];
			return;
		}
	}
}

// [MỚI] Vẽ lại toàn bộ màn hình ván cờ: bàn, quân, nước Bot vừa đi, bảng thông tin
void redrawgame() {
	setcolor(7);
	clearscreen();
	drawboard(boardsize);
	redrawchess();
	drawlastbot(true);
	drawgameinfo();
	gotoXY(_X, _Y);
}

/**
 * @brief Hỏi chơi tiếp sau khi hết ván.
 * @return bool: true nếu đã bắt đầu ván mới; false nếu người chơi muốn dừng (đã xóa màn hình)
 */
bool newround() {
	if (askcontinue() != 'Y') {
		exitgame();
		return false;
	}
	startgame();
	_lastbot = { -1, -1 };
	drawgameinfo();
	resetturnclock();
	return true;
}

/**
 * @brief [MỚI] Kết thúc 1 ván: ghi thống kê vào file rồi hỏi chơi tiếp.
 * @param result 1 = X thắng, -1 = O thắng, 0 = hòa
 * @return bool: giống newround()
 */
bool endgame(int result) {
	recordstat(result);
	savestats();
	return newround();
}

/**
 * @brief Lượt của Bot: tính nước đi, đánh lên bàn cờ, kiểm tra kết quả.
 * @return int: kết quả finish(testboard()) (2 = ván chưa kết thúc)
 */
int botturn() {
	showcursor(false);
	showmessage("May dang nghi...", 14);

	int r, c;
	botmove(_botlevel, r, c);

	drawlastbot(false);              // Bỏ tô nền ở nước cũ của Bot
	_X = _a[r][c].x;                 // Đưa con trỏ tới ô Bot chọn (người chơi đi tiếp từ đây)
	_Y = _a[r][c].y;
	checkboard(_X, _Y);              // Ghi quân O vào dữ liệu (_turn đang là false nên ghi -1)
	_lastbot = { r, c };
	drawlastbot(true);               // Vẽ quân O mới, có tô nền
	playsfx(SFX_PLACE_O);            // [MỚI] Tiếng đặt quân

	int result = finish(testboard());
	if (result == 2) drawgameinfo(); // Vẽ lại bảng (xóa luôn dòng "May dang nghi...")
	flushinput();                    // [MỚI] Bỏ các phím/click bấm dồn trong lúc máy nghĩ -> không ai đánh chen lượt được
	resetturnclock();                // Bắt đầu tính giờ cho lượt của người chơi
	gotoXY(_X, _Y);
	showcursor(true);
	return result;
}

/**
 * @brief [MỚI] Đi lại (Undo).
 * - Chơi 2 người: gỡ 1 nước (nước của người vừa đánh).
 * - Chơi với máy: gỡ 2 nước (nước của máy + nước của bạn), để lại đúng lượt của bạn.
 */
void doundo() {
	bool ok;
	if (_botlevel > 0) {
		ok = (_history.size() >= 2);
		if (ok) {
			undomove();
			undomove();
		}
	}
	else
		ok = undomove();

	if (!ok) {
		playsfx(SFX_ERROR);
		showmessage("Khong con nuoc de di lai!", 12);
		gotoXY(_X, _Y);
		return;
	}
	playsfx(SFX_UNDO);
	updatelastbot();
	redrawgame();
	showmessage(_botlevel > 0 ? "Da di lai 1 luot (ca nuoc may)" : "Da di lai 1 nuoc", 14);
	gotoXY(_X, _Y);
	resetturnclock();
}

/**
 * @brief [MỚI] Gợi ý nước đi cho người đang tới lượt: Bot mức Khó tính giùm,
 *   con trỏ nhảy tới ô đó và ô đó nhấp nháy. Người chơi tự quyết có đánh hay không.
 */
void dohint() {
	showcursor(false);
	showmessage("Dang tim nuoc hay...", 14);
	int r, c;
	suggestmove(_turn ? 1 : -1, r, c);
	_X = _a[r][c].x;
	_Y = _a[r][c].y;
	playsfx(SFX_HINT);
	blinkcell(r, c);
	showmessage("Goi y: Enter de danh o nay", 11);
	gotoXY(_X, _Y);
	showcursor(true);
}

// ================== CHUỘT TRONG VÁN ==================
CellPos _ghost = { -1, -1 };   // [MỚI] Ô đang hiện "bóng mờ" quân sắp đánh (-1 = không có)
int _hoverbtn = -1;            // [MỚI] Nút đang được rê chuột (-1 = không)

/**
 * @brief [MỚI] Hiện bóng mờ (chữ x / o nhỏ, màu tím mờ) ở ô con trỏ, cho biết đánh vào đây sẽ ra quân gì.
 */
void drawghost() {
	int r = (_Y - BOARD_TOP - 1) / 2, c = (_X - BOARD_LEFT - 2) / 4;   // Đổi tọa độ màn hình -> ô
	if (_a[r][c].c != 0) return;     // Ô đã có quân -> không vẽ bóng
	setcolor(COLOR_DIM);
	gotoXY(_X, _Y);
	cout << (_turn ? "x" : "o");
	setcolor(COLOR_TEXT);
	gotoXY(_X, _Y);
	_ghost = { r, c };
}

/**
 * @brief [MỚI] Xóa bóng mờ (nếu ô đó vẫn còn trống).
 */
void clearghost() {
	if (_ghost.r < 0) return;
	if (_a[_ghost.r][_ghost.c].c == 0) {
		setcolor(COLOR_TEXT);
		gotoXY(_a[_ghost.r][_ghost.c].x, _a[_ghost.r][_ghost.c].y);
		cout << " ";
		gotoXY(_X, _Y);
	}
	_ghost = { -1, -1 };
}

/**
 * @brief Vòng lặp chính của 1 ván, dùng chung cho 2 chế độ (_botlevel = 0: 2 người; 1..3: với Bot).
 * - resume == false: bắt đầu ván mới. resume == true: tiếp tục ván vừa nạp từ file.
 * - Lượt Bot: Bot tự đánh. Lượt người: chờ phím bằng waitkey() (có đồng hồ).
 * - Enter hoặc click trái vào ô: đánh | U: đi lại | H: gợi ý | ESC hoặc click phải: tạm dừng | hết giờ: thua ván.
 * - [MỚI] Rê chuột: con trỏ đi theo + bóng mờ quân. Các nút Đi lại / Gợi ý / Tạm dừng bấm được bằng chuột.
 * - Thứ tự lượt luôn là X rồi O: chỉ người tới lượt mới đánh được, lượt chỉ đổi sau 1 nước hợp lệ.
 * - Hàm luôn kết thúc bằng return để quay về màn hình đã gọi nó.
 */
void playgame(bool resume) {
	if (!resume) resetdata();
	updatelastbot();
	redrawgame();
	showcursor(true);
	resetturnclock();

	while (1) {
		// ----- Lượt của Bot -----
		if (_botlevel > 0 && !_turn) {
			int result = botturn();
			if (result != 2 && !endgame(result))
				return;
			continue;
		}

		// ----- Lượt của người chơi -----
		int command = waitkey();

		// [MỚI] Rê chuột trên bàn cờ: con trỏ đi theo chuột + bóng mờ quân sắp đánh.
		//       Rê lên nút bấm: nút sáng lên.
		if (command == CMD_HOVER) {
			int r, c;
			// Chuột trên bàn cờ, và ô đó chưa có bóng mờ -> dời con trỏ tới đó, vẽ bóng mờ
			if (screentocell(_mouseX, _mouseY, r, c) && !(_ghost.r == r && _ghost.c == c)) {
				clearghost();
				_X = _a[r][c].x;
				_Y = _a[r][c].y;
				drawghost();
			}
			int btn = gamebuttonat(_mouseX, _mouseY);
			if (btn != _hoverbtn) {
				_hoverbtn = btn;
				drawgamebuttons(btn);
			}
			gotoXY(_X, _Y);
			continue;
		}
		clearghost();   // Mọi thao tác khác: xóa bóng mờ trước cho sạch

		// [MỚI] Click vào nút trong bảng thông tin = bấm phím tương ứng
		if (command == CMD_CLICK) {
			int btn = gamebuttonat(_mouseX, _mouseY);
			if (btn == 0) command = KEY_UNDO;
			else if (btn == 1) command = KEY_HINT;
			else if (btn == 2) command = 27;
		}

		if (command == KEY_TIMEOUT) {
			// Người đang tới lượt hết giờ -> thua, đối thủ thắng
			int winner = _turn ? -1 : 1;
			winCells.clear();   // Không có 5 ô thắng để nhấp nháy
			showmessage(string(_turn ? "X" : "O") + " het gio -> thua van!", 12);
			if (!endgame(finish(winner)))
				return;
		}
		else if (command == 27) {
			int elapsed = turnelapsed();   // Nhớ số giây đã dùng, để lúc tạm dừng không bị tính giờ
			int choice = pausescreen();
			if (choice == 1) {
				redrawgame();
				_turnstart = Clock::now() - std::chrono::seconds(elapsed);   // Tiếp tục đếm từ chỗ cũ
			}
			else if (choice == 2) {
				exitconfirmscreen();   // Hỏi lưu game; hàm này chỉ return, không vẽ menu
				exitgame();
				return;                // Quay về màn hình đã gọi
			}
		}
		else if (command == KEY_UNDO) {
			doundo();
		}
		else if (command == KEY_HINT) {
			dohint();
		}
		else if (command == _keyenter || command == CMD_CLICK) {
			// [MỚI] Click chuột: đổi vị trí click thành ô, đưa con trỏ tới đó rồi đánh luôn (như bấm Enter)
			if (command == CMD_CLICK) {
				int r, c;
				if (!screentocell(_mouseX, _mouseY, r, c)) continue;   // Click ra ngoài bàn cờ -> bỏ qua
				_X = _a[r][c].x;
				_Y = _a[r][c].y;
				gotoXY(_X, _Y);
			}

			// checkboard() chỉ đặt quân của người ĐANG TỚI LƯỢT (_turn), nên không thể đánh sai lượt.
			int moved = checkboard(_X, _Y);
			if (moved == 0) {                      // Ô đã có quân -> báo, giữ nguyên lượt
				playsfx(SFX_ERROR);
				showmessage("O nay da co quan!", 12);
				continue;
			}

			setcolor(moved == 1 ? COLOR_X : COLOR_O);
			cout << (moved == 1 ? "X" : "O");
			setcolor(COLOR_TEXT);
			playsfx(moved == 1 ? SFX_PLACE_X : SFX_PLACE_O);   // [MỚI] Tiếng đặt quân (X trầm, O cao hơn)

			int result = finish(testboard());
			if (result != 2) {
				if (!endgame(result)) return;
			}
			else {
				drawgameinfo();
				resetturnclock();
				gotoXY(_X, _Y);
			}
		}
		else
			moveto(command);
	}
}

/**
 * @brief Bắt đầu ván mới chế độ 2 người.
 */
void PvP() {
	_botlevel = 0;
	playgame(false);
}

/**
 * @brief Bắt đầu ván mới chơi với Bot.
 * @param level 1 = Dễ, 2 = Thường, 3 = Khó
 */
void PvB(int level) {
	_botlevel = level;
	playgame(false);
}

// [MỚI] Đổi thành false nếu không muốn game tự mở lại trong cửa sổ Console Host
const bool FORCE_CONSOLE_HOST = true;

/**
 * @brief [MỚI] Nếu game đang chạy trong Windows Terminal thì mở lại chính nó trong Console Host.
 * - Windows Terminal bỏ qua lệnh đổi bảng màu, đổi font và cố định kích thước cửa sổ, nên
 *   giao diện neon bị sai màu và tràn dòng. Console Host (conhost.exe, cửa sổ console truyền thống)
 *   thì làm được hết.
 * - Cách nhận biết: Windows Terminal đặt biến môi trường WT_SESSION cho chương trình chạy bên trong nó.
 * - Mở lại bằng lệnh: conhost.exe "<đường dẫn game>" --conhost. Tham số --conhost để bản mở lại
 *   biết là mình đã ở Console Host rồi, không mở lại lần nữa (tránh lặp vô tận).
 * @return bool: true nếu đã mở bản mới (bản hiện tại nên thoát luôn)
 */
bool relaunchinconsolehost(int argc, char* argv[]) {
	if (!FORCE_CONSOLE_HOST) return false;
	if (getenv("WT_SESSION") == NULL) return false;           // Không phải Windows Terminal
	for (int i = 1; i < argc; i++)
		if (string(argv[i]) == "--conhost") return false;     // Đây đã là bản mở lại

	wchar_t exe[MAX_PATH], sys[MAX_PATH];
	GetModuleFileNameW(NULL, exe, MAX_PATH);                  // Đường dẫn file .exe của chính game
	GetSystemDirectoryW(sys, MAX_PATH);                       // Thường là C:\Windows\System32
	wstring cmd = L"\"" + wstring(sys) + L"\\conhost.exe\" \"" + wstring(exe) + L"\" --conhost";

	STARTUPINFOW si = {};
	si.cb = sizeof(si);
	PROCESS_INFORMATION pi = {};
	// Thư mục làm việc = NULL: dùng chung thư mục hiện tại -> vẫn tìm thấy sounds, music, save
	if (!CreateProcessW(NULL, &cmd[0], NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi))
		return false;                                         // Mở không được -> chạy tiếp trong Windows Terminal
	CloseHandle(pi.hThread);
	CloseHandle(pi.hProcess);
	return true;
}

/**
 * @brief Điểm bắt đầu (Entry Point) của chương trình.
 * - srand(time(0)): "gieo" số ngẫu nhiên theo giờ hiện tại, để Bot mỗi lần chơi đánh khác nhau.
 * - loadstats(): đọc thống kê các lần chơi trước từ file stats.txt.
 * - initsound(), coverscreen(): bật nhạc nền rồi hiện màn hình bìa.
 * - mainscreen() tự vẽ menu; chọn Exit thì nó return và main() kết thúc bằng return 0.
 */
int main(int argc, char* argv[]) {
	if (relaunchinconsolehost(argc, argv)) return 0;   // [MỚI] Đã mở lại trong Console Host -> bản này thoát
	SetConsoleOutputCP(CP_UTF8);   // [MỚI] In được ký tự Unicode (khung ╔═╗, chữ █ trên bìa)
	srand((unsigned)time(0));
	loadstats();
	loadsettings(); // [MỚI] Đọc cài đặt lần trước (nhạc, phím, neon...) từ settings.txt
	setupinput();   // Bật chuột
	applytheme();   // Bảng màu neon + font Consolas (gọi TRƯỚC fix_screen vì đổi font làm đổi kích thước cửa sổ)
	enablevt();     // [MỚI] Màu RGB bằng mã ANSI: nếu vẫn ở Windows Terminal thì màu neon vẫn đúng
	fix_window();
	fix_screen();
	initsound();    // [MỚI] Mở và phát nhạc nền (nếu có file music\bgm.mp3)
	coverscreen();  // [MỚI] Màn hình bìa pháo hoa
	mainscreen();
	closesound();
	setcolor(7);
	clearscreen();
	return 0;
}
