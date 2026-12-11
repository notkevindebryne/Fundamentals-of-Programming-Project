#include "Model.h"
#include <filesystem>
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
static MatchStart matchStart;

const MatchStart& GetMatchStart() {
    return matchStart;
}

int StoneForMove(size_t index) {
    return (matchStart.xTurn == (index % 2 == 0)) ? 1 : -1;
}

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
    matchStart = {};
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
        _lastRow = matchStart.lastMove.r;
        _lastCol = matchStart.lastMove.c;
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
    _turn = StoneForMove(_moveHistory.size()) == 1;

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
        placeRaw(m.r, m.c, StoneForMove(_moveHistory.size()));
    }
    _turn = StoneForMove(_moveHistory.size()) == 1;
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

    const string temporaryPath = fullPath + ".tmp";
    ofstream outFile(temporaryPath.c_str());
    if (!outFile.is_open()) return false;
    outFile << "CARO2\n";
    outFile << "size " << boardsize << "\n";
    outFile << "mode " << _botDiff << "\n";
    outFile << "chars " << _player1Char << " " << _player2Char << "\n";
    outFile << "time " << _turnTimeLimit << "\n";
    outFile << "block2 " << (_block2ends ? 1 : 0) << "\n";
    if (matchStart.hasSnapshot) {
        outFile << "base " << matchStart.xTurn << " " << matchStart.lastMove.r << " " << matchStart.lastMove.c;
        for (const auto& row : matchStart.board)
            for (int stone : row) outFile << " " << stone;
        outFile << "\n";
    }
    outFile << "moves " << _moveHistory.size();
    for (const CellPos& m : _moveHistory) outFile << " " << m.r << " " << m.c;
    outFile << "\n";
    outFile.close();
    std::error_code error;
    if (!outFile.fail()) {
        std::filesystem::rename(temporaryPath, fullPath, error);
        if (!error) return true;
    }
    std::filesystem::remove(temporaryPath, error);
    return false;
}

static bool loadLegacy(ifstream& inFile) {
    // Định dạng cũ: lượt, (tùy chọn) nước cuối, rồi ma trận 12x12
    bool turn;
    if (!(inFile >> turn)) return false;
    vector<int> values;
    int value;
    while (inFile >> value) {
        values.push_back(value);
        if (values.size() > boardsize * boardsize + 2) return false;
    }
    if (inFile.bad() || !inFile.eof()) return false;
    const bool hasLastMove = values.size() == boardsize * boardsize + 2;
    if (!hasLastMove && values.size() != boardsize * boardsize) return false;
    const int offset = hasLastMove ? 2 : 0;
    if (hasLastMove && (values[0] < -1 || values[0] >= boardsize ||
                        values[1] < -1 || values[1] >= boardsize)) return false;
    for (size_t i = offset; i < values.size(); ++i) {
        if (values[i] < -1 || values[i] > 1) return false;
    }
    resetdata();
    matchStart.hasSnapshot = true;
    _turn = matchStart.xTurn = turn;
    if (hasLastMove) {
        _lastRow = values[0];
        _lastCol = values[1];
        matchStart.lastMove = {_lastRow, _lastCol};
    }
    for (int i = 0; i < boardsize; i++)
        for (int j = 0; j < boardsize; j++) {
            _a[i][j].c = matchStart.board[i][j] = values[offset + i * boardsize + j];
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
        bool hasMoves = false;
        MatchStart base;
        bool occupied[MAX_BOARD][MAX_BOARD] = {};
        vector<CellPos> moves;
        string key;
        while (inFile >> key) {
            if (key == "size") inFile >> size;
            else if (key == "mode") inFile >> mode;
            else if (key == "chars") inFile >> c1 >> c2;
            else if (key == "time") inFile >> timeLimit;
            else if (key == "block2") inFile >> block2;
            else if (key == "series") inFile >> skip >> skip >> skip; // file lưu bản trước, bỏ qua
            else if (key == "base") {
                if (base.hasSnapshot || !(inFile >> base.xTurn >> base.lastMove.r >> base.lastMove.c) ||
                    base.lastMove.r < -1 || base.lastMove.r >= boardsize ||
                    base.lastMove.c < -1 || base.lastMove.c >= boardsize) return false;
                base.hasSnapshot = true;
                for (auto& row : base.board)
                    for (int& stone : row)
                        if (!(inFile >> stone) || stone < -1 || stone > 1) return false;
            }
            else if (key == "moves") {
                int n;
                if (hasMoves || !(inFile >> n) || n < 0 || n > boardsize * boardsize) return false;
                hasMoves = true;
                for (int k = 0; k < n; k++) {
                    CellPos m{};
                    if (!(inFile >> m.r >> m.c) || m.r < 0 || m.r >= boardsize ||
                        m.c < 0 || m.c >= boardsize || occupied[m.r][m.c]) return false;
                    occupied[m.r][m.c] = true;
                    moves.push_back(m);
                }
            }
            else return false;
            if (!inFile) return false;
        }
        if (!hasMoves || size != boardsize || inFile.bad()) return false;
        for (const CellPos& move : moves)
            if (base.board[move.r][move.c] != 0) return false;
        resetdata();
        matchStart = base;
        for (int r = 0; r < boardsize; ++r)
            for (int c = 0; c < boardsize; ++c)
                _a[r][c].c = matchStart.board[r][c];
        refreshLastMove();
        _botDiff = (mode >= -1 && mode <= 2) ? mode : -1;
        _player1Char = (c1 >= 0 && c1 < TOTAL_CHARS) ? c1 : 0;
        _player2Char = (c2 >= 0 && c2 < TOTAL_CHARS) ? c2 : 1;
        _turnTimeLimit = timeLimit;
        _block2ends = (block2 != 0);
        for (const CellPos& m : moves) {
            placeRaw(m.r, m.c, StoneForMove(_moveHistory.size()));
        }
        _turn = StoneForMove(_moveHistory.size()) == 1;
        _lastPlaceTime = 0.0;
    }
    inFile.close();
    _redoStack.clear();
    winCells.clear();
    _winner = testboard();
    return true;
}
