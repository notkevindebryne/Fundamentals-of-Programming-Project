#include "Model.h"
#include <sstream>

bool _turn = true;
int _winner = 2;
int _X = 6, _Y = 6;
_point _a[MAX_BOARD][MAX_BOARD];
vector<CellPos> winCells;

int _lastRow = -1, _lastCol = -1;
double _lastPlaceTime = 0.0;
int _turnTimeLimit = 15; // Mặc định 15 giây mỗi lượt

int _player1Char = 0;
int _player2Char = 1;
vector<CellPos> _moveHistory;
vector<CellPos> _redoStack;

const char* CHAR_NAMES[TOTAL_CHARS] = {
    "KAITO", "LI MEI", "RYUHEI", "LYSANDRA", "RYUSEN", "KAGE"
};

const char* CHAR_TITLES[TOTAL_CHARS] = {
    "Kiem Khach", "Nu Hiep", "Thu Sinh", "Tieu Thu", "Ky Thu", "Thich Khach"
};

bool _sound = true;
bool _block2ends = true;
int _botDiff = -1; // -1: Chế độ PvP, 0: Easy, 1: Medium, 2: Hard

void resetdata() {
    for (int i = 0; i < MAX_BOARD; i++) {
        for (int j = 0; j < MAX_BOARD; j++) {
            _a[i][j].x = j;
            _a[i][j].y = i;
            _a[i][j].c = 0;
        }
    }
    _turn = true;
    _winner = 2;
    _X = boardsize / 2;
    _Y = boardsize / 2;
    _lastRow = -1;
    _lastCol = -1;
    _moveHistory.clear();
    _redoStack.clear();
    winCells.clear();
}

int testboard() {
    winCells.clear();
    int d_c[4] = { 1, 0, 1, -1 };
    int d_r[4] = { 0, 1, 1, 1 };
    int checkedcell = 0;

    for (int i = 0; i < boardsize; i++) {
        for (int j = 0; j < boardsize; j++) {
            int player = _a[i][j].c;
            if (player == 0) continue;
            checkedcell++;

            for (int k = 0; k < 4; k++) {
                int wincondition = 1;
                for (int h = 1; h <= 4; h++) {
                    int r = i + h * d_r[k];
                    int c = j + h * d_c[k];
                    if (r >= 0 && r < boardsize && c >= 0 && c < boardsize && _a[r][c].c == player)
                        wincondition++;
                    else
                        break;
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
                            continue;
                    }

                    for (int h = 0; h < 5; h++) {
                        winCells.push_back({ i + h * d_r[k], j + h * d_c[k] });
                    }
                    return player;
                }
            }
        }
    }

    if (checkedcell == boardsize * boardsize) return 0;
    return 2;
}

// Đặt quân không đụng tới ngăn Redo (dùng cho Redo và khi tải ván)
static void placeRaw(int row, int col, int who) {
    _a[row][col].c = who;
    _lastRow = row;
    _lastCol = col;
    _lastPlaceTime = GetTime();
    _moveHistory.push_back({ row, col });
}

int checkboard(int row, int col) {
    if (row >= 0 && row < boardsize && col >= 0 && col < boardsize) {
        if (_a[row][col].c == 0) {
            placeRaw(row, col, _turn ? 1 : -1);
            _redoStack.clear(); // Nước đi mới -> không thể "đi tới" nữa
            return _a[row][col].c;
        }
    }
    return 0;
}

static void refreshLastMove() {
    if (!_moveHistory.empty()) {
        _lastRow = _moveHistory.back().r;
        _lastCol = _moveHistory.back().c;
    }
    else {
        _lastRow = -1;
        _lastCol = -1;
    }
}

bool undoMove(bool isBotMode) {
    if (_moveHistory.empty() || _winner != 2) return false;

    int steps = 1;
    if (isBotMode) {
        // Chế độ PvB: Xóa 2 nước (nước Bot và nước người chơi) để người chơi đi lại
        steps = (_moveHistory.size() >= 2) ? 2 : 1;
    }
    for (int s = 0; s < steps; s++) {
        CellPos last = _moveHistory.back();
        _moveHistory.pop_back();
        _a[last.r][last.c].c = 0;
        _redoStack.push_back(last);
    }
    // Lượt luôn suy ra từ số nước đã đi (X đi trước)
    _turn = (_moveHistory.size() % 2 == 0);

    refreshLastMove();
    winCells.clear();
    _winner = 2;
    return true;
}

bool redoMove(bool isBotMode) {
    if (_redoStack.empty() || _winner != 2) return false;

    int steps = 1;
    if (isBotMode) steps = (_redoStack.size() >= 2) ? 2 : 1;

    for (int s = 0; s < steps; s++) {
        CellPos m = _redoStack.back();
        _redoStack.pop_back();
        if (_a[m.r][m.c].c != 0) { _redoStack.clear(); break; }
        placeRaw(m.r, m.c, (_moveHistory.size() % 2 == 0) ? 1 : -1);
    }
    _turn = (_moveHistory.size() % 2 == 0);
    winCells.clear();
    return true;
}

// ---------------------------------------------------------------------------
// LƯU / TẢI VÁN ĐẤU
// Định dạng mới (CARO2) lưu đủ: kích thước bàn, chế độ, độ khó, nhân vật,
// thời gian lượt, luật chặn 2 đầu, chuỗi trận và toàn bộ lịch sử nước đi.
// Vẫn đọc được file kiểu cũ (chỉ có lượt + ma trận 12x12).
// ---------------------------------------------------------------------------
bool saveGameData(const string& filename) {
    if (!DirectoryExists(SAVE_DIR)) {
        MakeDirectory(SAVE_DIR);
    }
    string fullPath = filename;
    if (fullPath.find(SAVE_DIR) == string::npos) {
        fullPath = string(SAVE_DIR) + "/" + filename;
    }

    ofstream outFile(fullPath.c_str());
    if (!outFile.is_open()) return false;
    outFile << "CARO2\n";
    outFile << "size " << boardsize << "\n";
    outFile << "mode " << _botDiff << "\n";
    outFile << "chars " << _player1Char << " " << _player2Char << "\n";
    outFile << "time " << _turnTimeLimit << "\n";
    outFile << "block2 " << (_block2ends ? 1 : 0) << "\n";
    outFile << "moves " << _moveHistory.size();
    for (const CellPos& m : _moveHistory) outFile << " " << m.r << " " << m.c;
    outFile << "\n";
    outFile.close();
    return true;
}

static bool loadLegacy(ifstream& inFile) {
    // Định dạng cũ: lượt, (tùy chọn) nước cuối, rồi ma trận 12x12
    resetdata();
    inFile >> _turn;
    int r = -1, c = -1;
    streampos curPos = inFile.tellg();
    inFile >> r >> c;
    if (r >= -1 && r < boardsize && c >= -1 && c < boardsize) {
        _lastRow = r;
        _lastCol = c;
    }
    else {
        inFile.clear();
        inFile.seekg(curPos);
        _lastRow = -1;
        _lastCol = -1;
    }
    for (int i = 0; i < boardsize; i++)
        for (int j = 0; j < boardsize; j++) {
            int v = 0;
            // File hỏng / không phải file lưu: dừng lại, không nạp dữ liệu rác lên bàn cờ
            if (!(inFile >> v) || v < -1 || v > 1) { resetdata(); return false; }
            _a[i][j].c = v;
        }
    _botDiff = -1;
    return true;
}

bool loadGameData(const string& filename) {
    string fullPath = filename;
    if (fullPath.find(SAVE_DIR) == string::npos && !FileExists(fullPath.c_str())) {
        fullPath = string(SAVE_DIR) + "/" + filename;
    }

    ifstream inFile(fullPath.c_str());
    if (!inFile.is_open()) return false;

    string header;
    streampos start = inFile.tellg();
    inFile >> header;
    if (header != "CARO2") {
        inFile.clear();
        inFile.seekg(start);
        if (!loadLegacy(inFile)) return false;
    }
    else {
        int size = 12, mode = -1, c1 = 0, c2 = 1, timeLimit = 15, block2 = 1;
        int skip = 0;
        vector<CellPos> moves;
        string key;
        while (inFile >> key) {
            if (key == "size") inFile >> size;
            else if (key == "mode") inFile >> mode;
            else if (key == "chars") inFile >> c1 >> c2;
            else if (key == "time") inFile >> timeLimit;
            else if (key == "block2") inFile >> block2;
            else if (key == "series") inFile >> skip >> skip >> skip; // file lưu bản trước, bỏ qua
            else if (key == "moves") {
                int n = 0;
                inFile >> n;
                for (int k = 0; k < n && inFile; k++) {
                    CellPos m;
                    inFile >> m.r >> m.c;
                    moves.push_back(m);
                }
            }
        }
        if (size != boardsize) return false; // Chỉ hỗ trợ bàn 12x12
        resetdata();
        _botDiff = (mode >= -1 && mode <= 2) ? mode : -1;
        _player1Char = (c1 >= 0 && c1 < TOTAL_CHARS) ? c1 : 0;
        _player2Char = (c2 >= 0 && c2 < TOTAL_CHARS) ? c2 : 1;
        _turnTimeLimit = timeLimit;
        _block2ends = (block2 != 0);
        for (const CellPos& m : moves) {
            if (m.r < 0 || m.r >= boardsize || m.c < 0 || m.c >= boardsize || _a[m.r][m.c].c != 0) break;
            placeRaw(m.r, m.c, (_moveHistory.size() % 2 == 0) ? 1 : -1);
        }
        _turn = (_moveHistory.size() % 2 == 0);
        _lastPlaceTime = 0.0;
    }
    inFile.close();
    _redoStack.clear();
    winCells.clear();
    _winner = testboard();
    return true;
}
