#include "config.h"

// ==========================================
// ĐỊNH NGHĨA CÁC BIẾN TOÀN CỤC (MODEL)
// ==========================================
bool _turn;         // true: Lượt của Người chơi 1 (X); false: Lượt của Người chơi 2 (O)
int _command;       // Lưu mã phím điều khiển cuối cùng nhận được từ bàn phím
int _X, _Y;         // Tọa độ con trỏ hiện tại trên màn hình console (tương ứng vị trí ô cờ)
int _botlevel = 0;  // [MỚI] 0 = chơi 2 người; 1, 2, 3 = chơi với Bot Dễ, Thường, Khó
_point _a[boardsize][boardsize]; // Mảng 2 chiều 12x12 lưu trạng thái từng ô trên bàn cờ

bool _sound = true;       // Hiệu ứng âm thanh (mặc định bật)
bool _music = true;       // [MỚI] Nhạc nền (mặc định bật)
int _volume = 50;         // Âm lượng nhạc nền (mặc định 50%)
bool _neon = true;        // [MỚI] Hiệu ứng neon chớp (mặc định bật)
bool _block2ends = true;  // Luật chặn 2 đầu (mặc định bật: 5 con bị chặn 2 đầu thì chưa thắng)
int _keyup = 'W', _keydown = 'S', _keyleft = 'A', _keyright = 'D', _keyenter = 13; // Phím điều hướng và chọn

vector<CellPos> winCells; // Danh sách lưu 5 ô cờ tạo nên hàng thắng để thực hiện hiệu ứng nhấp nháy

// [MỚI] Các biến cho tính năng mới
int _timelimit = 0;        // Giới hạn giây mỗi lượt (0 = tắt). Chỉnh trong Setting
vector<CellPos> _history;  // Lịch sử nước đi: phần tử cuối là nước vừa đánh
int _stats[4][3] = {};     // Thống kê cho 4 chế độ (0 = 2 người, 1..3 = Bot), mỗi chế độ 3 số: X thắng, O thắng, hòa

/**
 * @brief Khởi tạo hoặc đặt lại toàn bộ dữ liệu bàn cờ về trạng thái ban đầu.
 * - Tính tọa độ hiển thị x, y trên console cho từng ô cờ dựa theo BOARD_LEFT, BOARD_TOP.
 * - Đặt c = 0 (ô trống) cho tất cả các ô, lượt đầu thuộc Người chơi 1.
 * - Đặt con trỏ ở ô giữa bàn cờ và xóa danh sách ô thắng.
 */
void resetdata() {
    for (int i = 0; i < boardsize; i++)
        for (int j = 0; j < boardsize; j++) {
            _a[i][j].x = 4 * j + BOARD_LEFT + 2;
            _a[i][j].y = 2 * i + BOARD_TOP + 1;
            _a[i][j].c = 0;
        }
    _turn = 1;
    _command = -1;
    // [SỬA] Dùng boardsize / 2 thay vì số 5 cố định -> đổi kích thước bàn cờ vẫn đúng
    _X = _a[boardsize / 2][boardsize / 2].x;
    _Y = _a[boardsize / 2][boardsize / 2].y;
    winCells.clear();
    _history.clear();      // [MỚI] Ván mới thì xóa lịch sử nước đi
}

/**
 * @brief Kiểm tra trạng thái ván cờ (thắng, thua, hòa, hoặc đang tiếp tục).
 * - Duyệt từng ô có quân, từ ô đó đếm thêm 4 ô theo 4 hướng:
 *   ngang (0,1), dọc (1,0), chéo chính (1,1), chéo phụ (1,-1).
 * - Đủ 5 ô cùng màu -> thắng (nếu bật luật chặn 2 đầu thì 2 đầu không được cùng là quân địch).
 *
 * @return int: 1 = X thắng, -1 = O thắng, 0 = hòa (đầy bàn), 2 = chưa kết thúc
 */
int testboard() {
    winCells.clear();
    int d_c[4] = { 1, 0, 1, -1 };
    int d_r[4] = { 0, 1, 1, 1 };
    int checkedcell = 0;
    for (int i = 0; i < boardsize; i++) {
        for (int j = 0; j < boardsize; j++) {
            int player = _a[i][j].c;
            if (player == 0)
                continue;
            checkedcell++;
            for (int k = 0; k < 4; k++) {
                int wincondition = 1;
                for (int h = 1; h <= 4; h++) {
                    int r = i + h * d_r[k];
                    int c = j + h * d_c[k];
                    if (r >= 0 && r < boardsize && c >= 0 && c < boardsize && _a[r][c].c == player)
                        wincondition++;
                    else break;
                }
                if (wincondition == 5) {
                    if (_block2ends) {
                        int head_r = i - d_r[k];
                        int head_c = j - d_c[k];
                        int tail_r = i + 5 * d_r[k];
                        int tail_c = j + 5 * d_c[k];
                        bool headBlocked = (head_r >= 0 && head_r < boardsize && head_c >= 0 && head_c < boardsize && _a[head_r][head_c].c == -player);
                        bool tailBlocked = (tail_r >= 0 && tail_r < boardsize && tail_c >= 0 && tail_c < boardsize && _a[tail_r][tail_c].c == -player);
                        if (headBlocked && tailBlocked)
                            continue; // Bị chặn cả 2 đầu -> không tính thắng theo luật
                    }
                    for (int h = 0; h < 5; h++) {
                        winCells.push_back({ i + h * d_r[k], j + h * d_c[k] });
                    }
                    return player;
                }
            }
        }
    }
    // [SỬA] boardsize * boardsize thay cho số 144 viết cứng
    if (checkedcell == boardsize * boardsize)
        return 0; // Đã đánh hết bàn cờ -> Hòa
    return 2;     // Trận đấu vẫn đang diễn ra bình thường
}

/**
 * @brief Ghi nhận nước đánh tại tọa độ console (pX, pY).
 * @return int: 1 nếu đánh X, -1 nếu đánh O, 0 nếu ô đã có quân
 */
int checkboard(int pX, int pY) {
    for (int i = 0; i < boardsize; i++)
        for (int j = 0; j < boardsize; j++) {
            if (_a[i][j].x == pX && _a[i][j].y == pY && _a[i][j].c == 0) {
                if (_turn)
                    _a[i][j].c = 1;
                else
                    _a[i][j].c = -1;
                _history.push_back({ i, j });   // [MỚI] Ghi vào lịch sử để Undo được
                return _a[i][j].c;
            }
        }
    return 0;
}

/**
 * @brief [MỚI] Trả về tên file ứng với slot lưu game.
 * - slot bắt đầu từ 0, nhưng tên file bắt đầu từ 1 cho dễ đọc: 0 -> "save1.txt".
 */
string slotFileName(int slot) {
    return "save" + to_string(slot + 1) + ".txt";
}

/**
 * @brief Lưu trạng thái ván cờ hiện tại ra file văn bản.
 * - Dòng 1: lượt chơi kế tiếp (1 = X, 0 = O).
 * - 12 dòng sau: ma trận quân cờ (0, 1, -1).
 * - [MỚI] Sau ma trận: chế độ chơi (_botlevel), luật chặn 2 đầu (0/1), giới hạn giờ,
 *   số nước đã đi và danh sách từng nước (hàng, cột) để Undo được sau khi tải lại.
 * @return bool: true nếu lưu thành công
 */
bool saveGameData(const string& filename) {
    ofstream outFile(filename.c_str());
    if (!outFile.is_open()) return false;
    outFile << _turn << "\n";
    for (int i = 0; i < boardsize; i++) {
        for (int j = 0; j < boardsize; j++) {
            outFile << _a[i][j].c << " ";
        }
        outFile << "\n";
    }
    outFile << _botlevel << "\n";
    // [MỚI] Luật chơi, giới hạn giờ, lịch sử nước đi (số nước, rồi từng cặp hàng cột)
    outFile << (_block2ends ? 1 : 0) << "\n";
    outFile << _timelimit << "\n";
    outFile << _history.size() << "\n";
    for (auto& m : _history)
        outFile << m.r << " " << m.c << "\n";

    // [MỚI] Dòng cuối: ngày giờ lưu, dạng "29/11/2026 00:45" (để hiện trong danh sách slot)
    time_t now = time(0);               // Số giây từ 1/1/1970 tới bây giờ
    tm* t = localtime(&now);            // Đổi ra ngày, tháng, năm, giờ, phút theo giờ máy
    char when[32];
    strftime(when, sizeof(when), "%d/%m/%Y %H:%M", t);
    outFile << when << "\n";
    outFile.close();
    return true;
}

/**
 * @brief Đọc và nạp lại ván cờ đã lưu từ file văn bản.
 * - [SỬA] Đọc vào mảng tạm trước. Chỉ khi file đọc đủ và đúng định dạng mới chép vào
 *   bàn cờ thật. Nhờ vậy file hỏng/thiếu dữ liệu sẽ không làm bàn cờ bị "nửa cũ nửa mới".
 * @return bool: true nếu đọc thành công, false nếu file không có hoặc bị hỏng
 */
bool loadGameData(const string& filename) {
    ifstream inFile(filename.c_str());
    if (!inFile.is_open()) return false;

    int turn;
    int temp[boardsize][boardsize];
    if (!(inFile >> turn)) return false;          // Đọc lượt thất bại -> file hỏng
    for (int i = 0; i < boardsize; i++) {
        for (int j = 0; j < boardsize; j++) {
            if (!(inFile >> temp[i][j])) return false;               // Thiếu số
            if (temp[i][j] < -1 || temp[i][j] > 1) return false;     // Giá trị lạ
        }
    }
    // [MỚI] Phần sau ma trận. File save kiểu cũ thiếu phần nào thì dùng giá trị mặc định phần đó
    int level = 0, rule = _block2ends ? 1 : 0, limit = _timelimit, n = 0;
    vector<CellPos> hist;
    if (inFile >> level) {
        if (inFile >> rule && inFile >> limit && inFile >> n) {
            for (int k = 0; k < n; k++) {
                CellPos m;
                if (!(inFile >> m.r >> m.c)) { hist.clear(); break; }
                hist.push_back(m);
            }
        }
    }
    inFile.close();
    if (level < 0 || level > 3) level = 0;
    if (rule != 0 && rule != 1) rule = 1;
    if (limit < 0 || limit > 600) limit = 0;

    // [MỚI] Luật "X đánh trước, O đánh sau, thay phiên nhau" nghĩa là trên bàn luôn có:
    //   số quân X == số quân O      -> tới lượt X
    //   số quân X == số quân O + 1  -> tới lượt O
    // Trường hợp khác (vd O nhiều hơn X) là file bị sửa sai -> không cho tải.
    // Lượt đi được TÍNH từ số quân, không tin dòng "lượt" ghi trong file.
    int xs = 0, os = 0;
    for (int i = 0; i < boardsize; i++)
        for (int j = 0; j < boardsize; j++) {
            if (temp[i][j] == 1) xs++;
            if (temp[i][j] == -1) os++;
        }
    if (xs != os && xs != os + 1) return false;
    turn = (xs == os) ? 1 : 0;

    // Kiểm tra lịch sử có khớp với bàn cờ không: đủ số quân, không trùng ô,
    // X đi các nước lẻ (thứ 1, 3, ...) còn O đi các nước chẵn. Không khớp -> bỏ lịch sử (không Undo được)
    int stones = 0;
    for (int i = 0; i < boardsize; i++)
        for (int j = 0; j < boardsize; j++)
            if (temp[i][j] != 0) stones++;
    bool ok = ((int)hist.size() == stones);
    bool used[boardsize][boardsize] = {};
    for (int k = 0; ok && k < (int)hist.size(); k++) {
        int r = hist[k].r, c = hist[k].c;
        int expected = (k % 2 == 0) ? 1 : -1;
        if (r < 0 || r >= boardsize || c < 0 || c >= boardsize || used[r][c] || temp[r][c] != expected)
            ok = false;
        else
            used[r][c] = true;
    }
    if (!ok) hist.clear();

    // File hợp lệ -> nạp vào bàn cờ thật
    resetdata();                // Tính lại tọa độ x, y, đặt con trỏ ở giữa, xóa winCells
    for (int i = 0; i < boardsize; i++)
        for (int j = 0; j < boardsize; j++)
            _a[i][j].c = temp[i][j];
    _turn = (turn != 0);
    _botlevel = level;
    _block2ends = (rule == 1);
    _timelimit = limit;
    _history = hist;
    return true;
}

/**
 * @brief Xem trước thông tin 1 slot mà không đụng đến bàn cờ đang chơi.
 * - Dùng để hiện thông tin từng slot trong danh sách Lưu / Tải game.
 * @param slot  Chỉ số slot (0 .. SAVE_SLOTS - 1)
 * @param turn  [ra] Lượt kế tiếp (suy ra từ số quân)
 * @param moves [ra] Số quân đã đánh trên bàn
 * @param level [ra] Chế độ chơi đã lưu (0 = 2 người, 1..3 = mức Bot)
 * @param when  [ra] [MỚI] Ngày giờ lưu (rỗng nếu file kiểu cũ không có)
 * @return bool: true nếu slot có dữ liệu hợp lệ
 */
bool peekSlot(int slot, bool& turn, int& moves, int& level, string& when) {
    ifstream inFile(slotFileName(slot).c_str());
    if (!inFile.is_open()) return false;
    int t;
    if (!(inFile >> t)) return false;
    int xs = 0, os = 0;
    for (int i = 0; i < boardsize * boardsize; i++) {
        int v;
        if (!(inFile >> v) || v < -1 || v > 1) return false;
        if (v == 1) xs++;
        if (v == -1) os++;
    }
    if (xs != os && xs != os + 1) return false;   // Sai thứ tự X-O -> coi như slot hỏng
    if (!(inFile >> level) || level < 0 || level > 3) level = 0;
    moves = xs + os;
    turn = (xs == os);

    // Bỏ qua luật, giới hạn giờ, lịch sử nước đi để tới dòng ngày giờ lưu
    when = "";
    int rule, limit, n;
    if (inFile >> rule >> limit >> n) {
        for (int k = 0; k < n; k++) {
            int r, c;
            if (!(inFile >> r >> c)) return true;
        }
        inFile >> ws;           // Bỏ qua dấu xuống dòng còn sót
        getline(inFile, when);  // Đọc nguyên dòng (có khoảng trắng giữa ngày và giờ)
    }
    return true;
}

/**
 * @brief [MỚI] Xóa slot: xóa file saveN.txt. remove() là hàm xóa file của C (thư viện <cstdio>).
 * @return bool: true nếu xóa được
 */
bool deleteSlot(int slot) {
    return remove(slotFileName(slot).c_str()) == 0;
}

/**
 * @brief [MỚI] Gỡ nước đi cuối cùng (Undo).
 * - Lấy nước cuối trong _history, xóa quân ở ô đó, trả lượt về cho người đã đánh nước đó.
 * @return bool: false nếu không còn nước nào để gỡ
 */
bool undomove() {
    if (_history.empty()) return false;
    CellPos m = _history.back();
    _history.pop_back();
    int player = _a[m.r][m.c].c;   // Quân của nước bị gỡ: 1 (X) hoặc -1 (O)
    _a[m.r][m.c].c = 0;
    _turn = (player == 1);         // Trả lượt lại cho người đã đánh nước này
    winCells.clear();
    return true;
}

/**
 * @brief [MỚI] Cộng kết quả một ván vào thống kê của chế độ đang chơi (_botlevel).
 * @param result 1 = X thắng (bạn thắng khi chơi với máy), -1 = O thắng (máy thắng), 0 = hòa
 */
void recordstat(int result) {
    int column = (result == 1) ? 0 : (result == -1 ? 1 : 2);
    _stats[_botlevel][column]++;
}

/**
 * @brief [MỚI] Đọc thống kê từ file "stats.txt" (4 dòng, mỗi dòng 3 số).
 * - Chưa có file hoặc file hỏng -> mọi số bằng 0.
 */
void loadstats() {
    int temp[4][3] = {};
    ifstream inFile("stats.txt");
    bool ok = inFile.is_open();
    for (int i = 0; ok && i < 4; i++)
        for (int j = 0; ok && j < 3; j++)
            if (!(inFile >> temp[i][j]) || temp[i][j] < 0) ok = false;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 3; j++)
            _stats[i][j] = ok ? temp[i][j] : 0;
}

/**
 * @brief [MỚI] Ghi thống kê ra file "stats.txt".
 */
void savestats() {
    ofstream outFile("stats.txt");
    if (!outFile.is_open()) return;
    for (int i = 0; i < 4; i++)
        outFile << _stats[i][0] << " " << _stats[i][1] << " " << _stats[i][2] << "\n";
}

/**
 * @brief [MỚI] Ghi cài đặt ra "settings.txt" để lần sau mở game vẫn giữ nguyên.
 * - Thứ tự: music volume sound block2ends timelimit neon up down left right
 */
void savesettings() {
    ofstream f("settings.txt");
    if (!f.is_open()) return;
    f << _music << " " << _volume << " " << _sound << " " << _block2ends << " " << _timelimit << " "
      << _neon << " " << _keyup << " " << _keydown << " " << _keyleft << " " << _keyright << "\n";
}

/**
 * @brief [MỚI] Đọc cài đặt từ "settings.txt". File thiếu hoặc hỏng thì giữ giá trị mặc định.
 */
void loadsettings() {
    ifstream f("settings.txt");
    if (!f.is_open()) return;
    int music, volume, sound, block, limit, neon, up, down, left_, right_;
    if (!(f >> music >> volume >> sound >> block >> limit >> neon >> up >> down >> left_ >> right_)) return;
    if (volume < 0 || volume > 100 || volume % 10 != 0) return;
    if (limit != 0 && limit != 15 && limit != 30 && limit != 60 && limit != 120) return;
    int keys[4] = { up, down, left_, right_ };
    for (int i = 0; i < 4; i++) {
        if (keys[i] < 33 || keys[i] > 126 || keys[i] == KEY_UNDO || keys[i] == KEY_HINT) return;
        for (int j = 0; j < i; j++)
            if (keys[i] == keys[j]) return;   // 2 hướng trùng phím -> file hỏng
    }
    _music = (music != 0);
    _volume = volume;
    _sound = (sound != 0);
    _block2ends = (block != 0);
    _timelimit = limit;
    _neon = (neon != 0);
    _keyup = up;
    _keydown = down;
    _keyleft = left_;
    _keyright = right_;
}
