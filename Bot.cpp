#include "Bot.h"
#include <cstring>
#include <cstdlib>
#include <thread>
#include <atomic>

// =========================================================================
// BOT CHẠY TRÊN LUỒNG RIÊNG
// Bot tìm kiếm trên một BẢN SAO của bàn cờ (gBotBoard) để luồng vẽ không
// bao giờ thấy các quân "thử" mà thuật toán đặt tạm trong lúc tìm kiếm.
// =========================================================================
static _point gBotBoard[MAX_BOARD][MAX_BOARD];
static int gDiff = 1;
static std::atomic<bool> gCancel(false);
static std::atomic<bool> gDone(false);
static std::thread gWorker;
static int gResultR = -1, gResultC = -1;

// forWho = -1: tìm nước cho O (Bot). forWho = 1: tìm nước cho X (đảo màu quân)
static void SnapshotBoard(int forWho) {
    for (int i = 0; i < MAX_BOARD; i++)
        for (int j = 0; j < MAX_BOARD; j++) {
            gBotBoard[i][j] = _a[i][j];
            if (forWho == 1) gBotBoard[i][j].c = -gBotBoard[i][j].c;
        }
}

// Từ đây trở xuống mọi truy cập "_a" của thuật toán đều đi vào bản sao
#define _a gBotBoard

static const int BOT = -1;        // Quân của Bot là O (-1)
static const int HUMAN = 1;       // Quân của Người là X (1)
static const int WIN_COUNT = 5;
static const int MAX_MOVES = MAX_BOARD * MAX_BOARD;

static const int DI[4] = { 0, 1, 1, 1 };
static const int DJ[4] = { 1, 0, 1, -1 };

static bool InBoard(int r, int c) {
    return r >= 0 && r < boardsize && c >= 0 && c < boardsize;
}

static bool IsBlocked(int r, int c, int who) {
    return !InBoard(r, c) || (_a[r][c].c == -who);
}

static bool WouldWin(int r, int c, int who) {
    if (!InBoard(r, c) || _a[r][c].c != 0) return false;
    _a[r][c].c = who;
    bool win = false;
    for (int d = 0; d < 4; d++) {
        int count = 1;
        int h1 = 1;
        while (InBoard(r - h1 * DI[d], c - h1 * DJ[d]) && _a[r - h1 * DI[d]][c - h1 * DJ[d]].c == who) {
            count++;
            h1++;
        }
        int h2 = 1;
        while (InBoard(r + h2 * DI[d], c + h2 * DJ[d]) && _a[r + h2 * DI[d]][c + h2 * DJ[d]].c == who) {
            count++;
            h2++;
        }
        if (count >= 5) {
            if (_block2ends) {
                bool headBlocked = IsBlocked(r - h1 * DI[d], c - h1 * DJ[d], who);
                bool tailBlocked = IsBlocked(r + h2 * DI[d], c + h2 * DJ[d], who);
                if (headBlocked && tailBlocked) continue;
            }
            win = true;
            break;
        }
    }
    _a[r][c].c = 0;
    return win;
}

static int ForkScore(int r, int c, int who) {
    if (!InBoard(r, c) || _a[r][c].c != 0) return 0;
    int total = 0;
    for (int d = 0; d < 4; d++) {
        for (int offset = 0; offset < WIN_COUNT; offset++) {
            int si = r - DI[d] * offset;
            int sj = c - DJ[d] * offset;
            int ei = si + DI[d] * (WIN_COUNT - 1);
            int ej = sj + DJ[d] * (WIN_COUNT - 1);
            if (!InBoard(si, sj) || !InBoard(ei, ej)) continue;

            int nWho = 0, nOpp = 0;
            for (int k = 0; k < WIN_COUNT; k++) {
                int cell = _a[si + DI[d] * k][sj + DJ[d] * k].c;
                if (cell == who) nWho++;
                else if (cell == -who) nOpp++;
            }
            if (nOpp == 0) {
                if (nWho == 4) total += 100000;
                else if (nWho == 3) total += 5000;
                else if (nWho == 2) total += 500;
                else if (nWho == 1) total += 50;
            }
        }
    }
    return total;
}

static int CellScore(int r, int c, int who) {
    return ForkScore(r, c, who);
}

static bool NearStone(int r, int c, int dist) {
    for (int dr = -dist; dr <= dist; dr++) {
        for (int dc = -dist; dc <= dist; dc++) {
            if (dr == 0 && dc == 0) continue;
            int nr = r + dr, nc = c + dc;
            if (InBoard(nr, nc) && _a[nr][nc].c != 0) return true;
        }
    }
    return false;
}

// =========================================================================
// BOT CHO LUẬT CHẶN 2 ĐẦU (Negamax + Alpha-Beta + Defenders)
// =========================================================================
namespace Block2 {
    const int ME = BOT;      // -1
    const int OPP = HUMAN;   // 1

    const int WIN_SCORE = 1000000;
    const int INF_SCORE = 2000000;
    const int WINDOW_SCORE[6] = { 0, 10, 100, 1000, 10000, 100000 };
    const int MAX_CAND = 12;

    const int EASY_DEPTH = 1, EASY_MS = 50;
    const int NORMAL_DEPTH = 3, NORMAL_MS = 300;
    const int HARD_DEPTH = 12, HARD_MS = 1800;

    int gEval = 0;
    int gNear[MAX_BOARD][MAX_BOARD];
    unsigned long long gDeadline = 0;
    bool gTimeUp = false;
    unsigned long gNodes = 0;
    int gRootI = -1, gRootJ = -1;
    int gHintI = -1, gHintJ = -1;
    int gLastDepth = 0;

    int EvalWindow(int i, int j, int di, int dj) {
        int nMe = 0, nOpp = 0;
        for (int k = 0; k < WIN_COUNT; k++) {
            int c = _a[i + di * k][j + dj * k].c;
            if (c == ME) nMe++;
            else if (c == OPP) nOpp++;
        }
        if ((nMe > 0 && nOpp > 0) || (nMe == 0 && nOpp == 0)) return 0;

        int who = (nMe > 0) ? ME : OPP;
        if (_block2ends) {
            bool b1 = IsBlocked(i - di, j - dj, who);
            bool b2 = IsBlocked(i + di * WIN_COUNT, j + dj * WIN_COUNT, who);
            if (b1 && b2) return 0;
        }
        if (nMe > 0) return WINDOW_SCORE[nMe];
        return -WINDOW_SCORE[nOpp] * 11 / 10;
    }

    int EvalBoard() {
        int total = 0;
        for (int i = 0; i < boardsize; i++)
            for (int j = 0; j < boardsize; j++)
                for (int d = 0; d < 4; d++) {
                    int ei = i + DI[d] * (WIN_COUNT - 1);
                    int ej = j + DJ[d] * (WIN_COUNT - 1);
                    if (!InBoard(ei, ej)) continue;
                    total += EvalWindow(i, j, DI[d], DJ[d]);
                }
        return total;
    }

    int WindowsAround(int i, int j) {
        int total = 0;
        for (int d = 0; d < 4; d++)
            for (int t = -1; t <= WIN_COUNT; t++) {
                int si = i - DI[d] * t, sj = j - DJ[d] * t;
                int ei = si + DI[d] * (WIN_COUNT - 1), ej = sj + DJ[d] * (WIN_COUNT - 1);
                if (!InBoard(si, sj) || !InBoard(ei, ej)) continue;
                total += EvalWindow(si, sj, DI[d], DJ[d]);
            }
        return total;
    }

    void AddNear(int i, int j, int delta) {
        for (int a = -2; a <= 2; a++)
            for (int b = -2; b <= 2; b++)
                if (InBoard(i + a, j + b)) gNear[i + a][j + b] += delta;
    }

    void SearchPut(int i, int j, int who) {
        int before = WindowsAround(i, j);
        _a[i][j].c = who;
        gEval += WindowsAround(i, j) - before;
        AddNear(i, j, +1);
    }

    void SearchRemove(int i, int j) {
        int before = WindowsAround(i, j);
        _a[i][j].c = 0;
        gEval += WindowsAround(i, j) - before;
        AddNear(i, j, -1);
    }

    struct Cand { int i, j, order; bool win, oppWin; };

    void SortCands(Cand* c, int n) {
        for (int a = 1; a < n; a++) {
            Cand t = c[a];
            int b = a - 1;
            while (b >= 0 && c[b].order < t.order) { c[b + 1] = c[b]; b--; }
            c[b + 1] = t;
        }
    }

    int Gen(Cand* out, int who, int hintI, int hintJ) {
        int n = 0;
        for (int i = 0; i < boardsize; i++)
            for (int j = 0; j < boardsize; j++) {
                if (_a[i][j].c != 0 || gNear[i][j] == 0) continue;
                Cand& c = out[n++];
                c.i = i;
                c.j = j;
                c.win = WouldWin(i, j, who);
                c.oppWin = WouldWin(i, j, -who);
                c.order = ForkScore(i, j, who) + ForkScore(i, j, -who);
                if (c.win) c.order += 100000000;
                else if (c.oppWin) c.order += 50000000;
                else if (i == hintI && j == hintJ) c.order += 10000000;
            }
        SortCands(out, n);
        return n;
    }

    int Defenders(Cand* out, const int* wi, const int* wj, int wn, int who) {
        bool mark[MAX_BOARD][MAX_BOARD] = {};
        int n = 0;
        for (int w = 0; w < wn; w++)
            for (int d = 0; d < 4; d++)
                for (int s = -WIN_COUNT; s <= WIN_COUNT; s++) {
                    int a = wi[w] + DI[d] * s, b = wj[w] + DJ[d] * s;
                    if (!InBoard(a, b) || _a[a][b].c != 0 || mark[a][b]) continue;
                    mark[a][b] = true;

                    _a[a][b].c = who;
                    bool ok = true;
                    for (int x = 0; x < wn && ok; x++)
                        if (_a[wi[x]][wj[x]].c == 0 && WouldWin(wi[x], wj[x], -who)) ok = false;
                    _a[a][b].c = 0;

                    if (ok) {
                        out[n].i = a;
                        out[n].j = b;
                        out[n].win = out[n].oppWin = false;
                        out[n].order = ForkScore(a, b, who) + ForkScore(a, b, -who);
                        n++;
                    }
                }
        SortCands(out, n);
        return n;
    }

    int Search(int depth, int alpha, int beta, int who, int ply) {
        if ((++gNodes & 1023) == 0 && (gCancel || (unsigned long long)(GetTime() * 1000) > gDeadline)) gTimeUp = true;
        if (gTimeUp) return 0;
        if (depth <= 0) return (who == ME) ? gEval : -gEval;

        Cand cand[MAX_MOVES];
        int n = Gen(cand, who, ply == 0 ? gHintI : -1, ply == 0 ? gHintJ : -1);
        if (n == 0) return 0;

        if (cand[0].win) return WIN_SCORE - ply - 1;

        int wi[16], wj[16], wn = 0;
        for (int k = 0; k < n && wn < 16; k++)
            if (cand[k].oppWin) { wi[wn] = cand[k].i; wj[wn] = cand[k].j; wn++; }

        int ext = 0;
        if (wn > 0) {
            n = Defenders(cand, wi, wj, wn, who);
            if (n == 0) return -(WIN_SCORE - ply - 2);
            ext = 1;
        }
        else if (n > MAX_CAND) n = MAX_CAND;

        int best = -INF_SCORE;
        for (int k = 0; k < n; k++) {
            int i = cand[k].i, j = cand[k].j;
            SearchPut(i, j, who);
            int s = -Search(depth - 1 + ext, -beta, -alpha, -who, ply + 1);
            SearchRemove(i, j);
            if (gTimeUp) return 0;

            if (s > best) {
                best = s;
                if (ply == 0) { gRootI = i; gRootJ = j; }
            }
            if (best > alpha) alpha = best;
            if (alpha >= beta) break;
        }
        return best;
    }

    void ChooseMove(int maxDepth, int ms, bool sloppy, int* bi, int* bj) {
        int countStones = 0, firstI = -1, firstJ = -1;
        for (int i = 0; i < boardsize; i++)
            for (int j = 0; j < boardsize; j++)
                if (_a[i][j].c != 0) {
                    countStones++;
                    if (_a[i][j].c == OPP) { firstI = i; firstJ = j; }
                }

        if (countStones == 1 && firstI != -1) {
            int ci[8], cj[8], cn = 0;
            for (int a = -1; a <= 1; a++)
                for (int b = -1; b <= 1; b++) {
                    int ni = firstI + a, nj = firstJ + b;
                    if ((a != 0 || b != 0) && InBoard(ni, nj) && _a[ni][nj].c == 0) {
                        ci[cn] = ni; cj[cn] = nj; cn++;
                    }
                }
            if (cn > 0) { int r = rand() % cn; *bi = ci[r]; *bj = cj[r]; return; }
        }

        gEval = EvalBoard();
        memset(gNear, 0, sizeof(gNear));
        for (int i = 0; i < boardsize; i++)
            for (int j = 0; j < boardsize; j++)
                if (_a[i][j].c != 0) AddNear(i, j, +1);

        Cand cand[MAX_MOVES];
        int n = Gen(cand, ME, -1, -1);
        if (n == 0) {
            *bi = boardsize / 2;
            *bj = boardsize / 2;
            gLastDepth = 0;
            return;
        }
        *bi = cand[0].i;
        *bj = cand[0].j;
        gLastDepth = 0;

        if (sloppy && rand() % 100 < 30) {
            int r = rand() % n;
            *bi = cand[r].i;
            *bj = cand[r].j;
            return;
        }
        if (cand[0].win) return;

        gDeadline = (unsigned long long)(GetTime() * 1000) + (unsigned long long)ms;
        gTimeUp = false;
        gNodes = 0;
        gHintI = gHintJ = -1;
        for (int depth = 1; depth <= maxDepth; depth++) {
            gRootI = gRootJ = -1;
            int s = Search(depth, -INF_SCORE, INF_SCORE, ME, 0);
            if (gTimeUp) break;
            if (gRootI >= 0) {
                *bi = gRootI; *bj = gRootJ;
                gHintI = gRootI; gHintJ = gRootJ;
                gLastDepth = depth;
            }
            if (s > WIN_SCORE - 1000 || s < -WIN_SCORE + 1000) break;
        }
    }

    void Choose(int* bi, int* bj) {
        if (gDiff == 0)      ChooseMove(EASY_DEPTH, EASY_MS, true, bi, bj);
        else if (gDiff == 1) ChooseMove(NORMAL_DEPTH, NORMAL_MS, false, bi, bj);
        else                    ChooseMove(HARD_DEPTH, HARD_MS, false, bi, bj);
    }
}

// =========================================================================
// BOT CHO LUẬT TỰ DO (Zobrist Hash + Bảng chuyển vị Transposition Table)
// =========================================================================
typedef unsigned long long u64;

static const int WIN_SCORE_STD = 1000000;
static const int INF_SCORE_STD = 2000000;
static const int FIVE_SCORE_STD = 100000;
static const int WINDOW_SCORE_STD[6] = { 0, 10, 100, 1000, 10000, 100000 };
static const int MAX_CAND_STD = 12;

static const int NORMAL_DEPTH_STD = 3, NORMAL_MS_STD = 300;
static const int HARD_DEPTH_STD = 12, HARD_MS_STD = 1800;

static u64 gZobrist[MAX_BOARD][MAX_BOARD][2];
static u64 gHash = 0;
static int gEvalStd = 0;
static int gNearStd[MAX_BOARD][MAX_BOARD];

static unsigned long long gDeadlineStd = 0;
static bool gTimeUpStd = false;
static unsigned long gNodesStd = 0;
static int gRootIStd = -1, gRootJStd = -1;

enum { TT_EXACT = 0, TT_LOWER, TT_UPPER };
struct TTEntry {
    u64   key;
    int   score;
    short depth;
    short move;
    char  flag;
};
static const int TT_SIZE = 1 << 18;
static TTEntry gTT[TT_SIZE];

static u64 Rand64() {
    static u64 x = 88172645463325252ULL;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    return x;
}

static void InitZobrist() {
    static bool done = false;
    if (done) return;
    done = true;
    for (int i = 0; i < MAX_BOARD; i++)
        for (int j = 0; j < MAX_BOARD; j++) {
            gZobrist[i][j][0] = Rand64();
            gZobrist[i][j][1] = Rand64();
        }
}

static int EvalWindowStd(int i, int j, int di, int dj) {
    int nBot = 0, nHum = 0;
    for (int k = 0; k < WIN_COUNT; k++) {
        int c = _a[i + di * k][j + dj * k].c;
        if (c == BOT) nBot++;
        else if (c == HUMAN) nHum++;
    }
    if (nBot > 0 && nHum > 0) return 0;
    if (nBot > 0) return WINDOW_SCORE_STD[nBot];
    if (nHum > 0) return -WINDOW_SCORE_STD[nHum] * 11 / 10;
    return 0;
}

static int EvalBoardStd() {
    int total = 0;
    for (int i = 0; i < boardsize; i++)
        for (int j = 0; j < boardsize; j++)
            for (int d = 0; d < 4; d++) {
                int ei = i + DI[d] * (WIN_COUNT - 1);
                int ej = j + DJ[d] * (WIN_COUNT - 1);
                if (!InBoard(ei, ej)) continue;
                total += EvalWindowStd(i, j, DI[d], DJ[d]);
            }
    return total;
}

static int WindowsAroundStd(int i, int j) {
    int total = 0;
    for (int d = 0; d < 4; d++)
        for (int k = 0; k < WIN_COUNT; k++) {
            int si = i - DI[d] * k, sj = j - DJ[d] * k;
            int ei = si + DI[d] * (WIN_COUNT - 1), ej = sj + DJ[d] * (WIN_COUNT - 1);
            if (!InBoard(si, sj) || !InBoard(ei, ej)) continue;
            total += EvalWindowStd(si, sj, DI[d], DJ[d]);
        }
    return total;
}

static void AddNearStd(int i, int j, int delta) {
    for (int a = -2; a <= 2; a++)
        for (int b = -2; b <= 2; b++)
            if (InBoard(i + a, j + b)) gNearStd[i + a][j + b] += delta;
}

static void SearchPutStd(int i, int j, int who) {
    int before = WindowsAroundStd(i, j);
    _a[i][j].c = who;
    gHash ^= gZobrist[i][j][who == BOT ? 1 : 0];
    gEvalStd += WindowsAroundStd(i, j) - before;
    AddNearStd(i, j, +1);
}

static void SearchRemoveStd(int i, int j) {
    int who = _a[i][j].c;
    int before = WindowsAroundStd(i, j);
    _a[i][j].c = 0;
    gHash ^= gZobrist[i][j][who == BOT ? 1 : 0];
    gEvalStd += WindowsAroundStd(i, j) - before;
    AddNearStd(i, j, -1);
}

struct CandStd { int i, j, atk, def, order; };

static int GenCandidatesStd(CandStd* out, int who, int ttMove) {
    int n = 0;
    for (int i = 0; i < boardsize; i++)
        for (int j = 0; j < boardsize; j++) {
            if (_a[i][j].c != 0 || gNearStd[i][j] == 0) continue;
            CandStd& c = out[n++];
            c.i = i;
            c.j = j;
            c.atk = ForkScore(i, j, who);
            c.def = ForkScore(i, j, -who);
            c.order = c.atk + c.def;
            if (c.atk >= FIVE_SCORE_STD) c.order += 100000000;
            else if (c.def >= FIVE_SCORE_STD) c.order += 50000000;
            else if (i * boardsize + j == ttMove) c.order += 10000000;
        }

    for (int a = 1; a < n; a++) {
        CandStd t = out[a];
        int b = a - 1;
        while (b >= 0 && out[b].order < t.order) { out[b + 1] = out[b]; b--; }
        out[b + 1] = t;
    }
    return n;
}

static int SearchStd(int depth, int alpha, int beta, int who, int ply) {
    if ((++gNodesStd & 2047) == 0 && (gCancel || (unsigned long long)(GetTime() * 1000) > gDeadlineStd)) gTimeUpStd = true;
    if (gTimeUpStd) return 0;

    if (depth <= 0) return (who == BOT) ? gEvalStd : -gEvalStd;

    int alphaOrig = alpha;
    int ttMove = -1;
    TTEntry& e = gTT[gHash & (TT_SIZE - 1)];
    if (e.key == gHash) {
        ttMove = e.move;
        if (ply > 0 && e.depth >= depth) {
            if (e.flag == TT_EXACT) return e.score;
            if (e.flag == TT_LOWER) { if (e.score > alpha) alpha = e.score; }
            else { if (e.score < beta) beta = e.score; }
            if (alpha >= beta) return e.score;
        }
    }

    CandStd cand[MAX_MOVES];
    int n = GenCandidatesStd(cand, who, ttMove);
    if (n == 0) return 0;

    if (cand[0].atk >= FIVE_SCORE_STD) return WIN_SCORE_STD - ply - 1;
    int ext = 0;
    if (cand[0].def >= FIVE_SCORE_STD) {
        if (n >= 2 && cand[1].def >= FIVE_SCORE_STD)
            return -(WIN_SCORE_STD - ply - 2);
        n = 1;
        ext = 1;
    }
    else if (n > MAX_CAND_STD) n = MAX_CAND_STD;

    int best = -INF_SCORE_STD, bestMove = -1;
    for (int k = 0; k < n; k++) {
        int i = cand[k].i, j = cand[k].j;
        SearchPutStd(i, j, who);
        int s = -SearchStd(depth - 1 + ext, -beta, -alpha, -who, ply + 1);
        SearchRemoveStd(i, j);
        if (gTimeUpStd) return 0;

        if (s > best) {
            best = s;
            bestMove = i * boardsize + j;
            if (ply == 0) { gRootIStd = i; gRootJStd = j; }
        }
        if (best > alpha) alpha = best;
        if (alpha >= beta) break;
    }

    e.key = gHash;
    e.score = best;
    e.depth = (short)depth;
    e.move = (short)bestMove;
    e.flag = (best <= alphaOrig) ? TT_UPPER : (best >= beta ? TT_LOWER : TT_EXACT);
    return best;
}

static void ChooseBotMoveStd(int maxDepth, int ms, int* bi, int* bj) {
    InitZobrist();

    gHash = 0;
    gEvalStd = EvalBoardStd();
    memset(gNearStd, 0, sizeof(gNearStd));
    memset(gTT, 0, sizeof(gTT));
    for (int i = 0; i < boardsize; i++)
        for (int j = 0; j < boardsize; j++)
            if (_a[i][j].c != 0) {
                gHash ^= gZobrist[i][j][_a[i][j].c == BOT ? 1 : 0];
                AddNearStd(i, j, +1);
            }

    CandStd cand[MAX_MOVES];
    int n = GenCandidatesStd(cand, BOT, -1);
    if (n == 0) {
        *bi = boardsize / 2;
        *bj = boardsize / 2;
        return;
    }
    *bi = cand[0].i;
    *bj = cand[0].j;
    if (cand[0].atk >= FIVE_SCORE_STD || cand[0].def >= FIVE_SCORE_STD) return;

    gDeadlineStd = (unsigned long long)(GetTime() * 1000) + (unsigned long long)ms;
    gTimeUpStd = false;
    gNodesStd = 0;
    for (int depth = 1; depth <= maxDepth; depth++) {
        int s = SearchStd(depth, -INF_SCORE_STD, INF_SCORE_STD, BOT, 0);
        if (gTimeUpStd) break;
        *bi = gRootIStd;
        *bj = gRootJStd;
        if (s > WIN_SCORE_STD - 1000 || s < -WIN_SCORE_STD + 1000) break;
    }
}

static void ComputeOnSnapshot(int& outR, int& outC) {
    int bi = -1, bj = -1;

    if (_block2ends) {
        Block2::Choose(&bi, &bj);
        outR = bi;
        outC = bj;
        return;
    }

    if (gDiff == 0) {
        int stones = 0;
        for (int i = 0; i < boardsize; i++)
            for (int j = 0; j < boardsize; j++)
                if (_a[i][j].c != 0) stones++;

        if (stones > 0 && rand() % 100 < 35) {
            int ci[MAX_MOVES], cj[MAX_MOVES], cn = 0;
            for (int i = 0; i < boardsize; i++)
                for (int j = 0; j < boardsize; j++)
                    if (_a[i][j].c == 0 && NearStone(i, j, 2)) {
                        ci[cn] = i; cj[cn] = j; cn++;
                    }
            if (cn > 0) {
                int r = rand() % cn;
                bi = ci[r]; bj = cj[r];
            }
        }
        if (bi < 0) {
            int bestScore = -1, n = 0;
            for (int i = 0; i < boardsize; i++)
                for (int j = 0; j < boardsize; j++) {
                    if (_a[i][j].c != 0) continue;
                    int s = CellScore(i, j, BOT) + CellScore(i, j, HUMAN) * 7 / 10 + rand() % 250;
                    if (s > bestScore) {
                        bestScore = s; bi = i; bj = j; n = 1;
                    }
                    else if (s == bestScore) {
                        n++;
                        if (rand() % n == 0) { bi = i; bj = j; }
                    }
                }
        }
    }
    else if (gDiff == 1) {
        ChooseBotMoveStd(NORMAL_DEPTH_STD, NORMAL_MS_STD, &bi, &bj);
    }
    else {
        ChooseBotMoveStd(HARD_DEPTH_STD, HARD_MS_STD, &bi, &bj);
    }

    if (bi < 0 || bj < 0) {
        bi = boardsize / 2;
        bj = boardsize / 2;
    }
    outR = bi;
    outC = bj;
}

#undef _a

// =========================================================================
// API CÔNG KHAI
// =========================================================================
void ComputerMove(int& outR, int& outC) {
    BotCancel();
    SnapshotBoard(-1);
    gDiff = (_botDiff >= 0) ? _botDiff : 1;
    gCancel = false;
    ComputeOnSnapshot(outR, outC);
}

void BotStart(int forWho, int diff) {
    BotCancel();
    SnapshotBoard(forWho);
    gDiff = diff;
    gCancel = false;
    gDone = false;
    gResultR = gResultC = -1;
    gWorker = std::thread([]() {
        int r = -1, c = -1;
        ComputeOnSnapshot(r, c);
        gResultR = r;
        gResultC = c;
        gDone = true;
    });
}

bool BotIsBusy() {
    return gWorker.joinable() && !gDone;
}

bool BotPoll(int& outR, int& outC) {
    if (!gWorker.joinable() || !gDone) return false;
    gWorker.join();
    outR = gResultR;
    outC = gResultC;
    return !gCancel;
}

void BotCancel() {
    if (gWorker.joinable()) {
        gCancel = true;
        gWorker.join();
    }
    gDone = false;
}
