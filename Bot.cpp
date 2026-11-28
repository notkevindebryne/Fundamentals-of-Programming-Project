#include "config.h"

// ==================================================================
//                         BOT CHƠI CARO
// ==================================================================
// Bot cầm quân O (-1), người chơi cầm quân X (1) và luôn đi trước.
//
// Ý TƯỞNG CHUNG: "chấm điểm" từng ô trống. Ô nào càng giúp mình nối dài
// hàng (tấn công) hoặc càng chặn được hàng của đối thủ (phòng thủ) thì
// càng nhiều điểm.
//
//  - DỄ     : 50% đánh ô điểm cao nhất, 50% đánh bừa một ô cạnh quân cờ.
//  - THƯỜNG : luôn đánh ô điểm cao nhất (chỉ nhìn 1 nước).
//  - KHÓ    : "nghĩ trước" 4 nước (Bot - Người - Bot - Người) bằng thuật toán
//             Minimax + cắt tỉa Alpha-Beta, rồi chọn nước tốt nhất.
//
// Các hàm có chữ "static" phía trước chỉ dùng được bên trong file này
// (giống "đồ dùng riêng" của Bot), các file khác không thấy và không gọi được.
// ==================================================================

static const int BOT = -1;     // Quân của Bot
static const int HUMAN = 1;    // Quân của người chơi

static const long long WIN = 100000000;   // Điểm của một nước thắng ngay
static const long long INF = 1000000000;  // "Vô cực" dùng trong Minimax

// 4 hướng: ngang, dọc, chéo chính, chéo phụ (giống testboard trong Model.cpp)
static const int DR[4] = { 0, 1, 1, 1 };
static const int DC[4] = { 1, 0, 1, -1 };

// Bản sao bàn cờ để Bot "đánh thử" mà không làm thay đổi bàn cờ thật _a
static int g[boardsize][boardsize];

// Một nước đi: vị trí (r, c) và điểm của nó
struct Move {
	int r, c;
	long long score;
};

// Kiểm tra (r, c) có nằm trong bàn cờ không
static bool inside(int r, int c) {
	return r >= 0 && r < boardsize && c >= 0 && c < boardsize;
}

// ------------------------------------------------------------------
// Thông tin một "đường" đi qua ô (r, c) theo một hướng, giả sử đặt quân p vào (r, c)
// ------------------------------------------------------------------
struct LineInfo {
	int count;            // Số quân p liên tiếp (tính cả ô (r, c))
	int openEnds;         // Số đầu còn trống (0, 1 hoặc 2)
	bool bothOpponent;    // Cả 2 đầu đều là quân đối thủ (dùng cho luật chặn 2 đầu)
};

static LineInfo scanline(int r, int c, int k, int p) {
	LineInfo info = { 1, 0, false };
	int opponentEnds = 0;
	// s = -1: đi ngược hướng; s = +1: đi xuôi hướng
	for (int s = -1; s <= 1; s += 2) {
		int rr = r + s * DR[k];
		int cc = c + s * DC[k];
		while (inside(rr, cc) && g[rr][cc] == p) {   // Đếm quân cùng màu liên tiếp
			info.count++;
			rr += s * DR[k];
			cc += s * DC[k];
		}
		if (inside(rr, cc)) {
			if (g[rr][cc] == 0) info.openEnds++;   // Đầu này còn trống
			else opponentEnds++;                    // Đầu này bị quân địch chặn
		}
		// Ra khỏi bàn cờ: đầu bị chặn bởi mép bàn (không phải quân địch)
	}
	info.bothOpponent = (opponentEnds == 2);
	return info;
}

/**
 * @brief Đặt quân p vào (r, c) thì có thắng ngay không?
 * - Luật giống hệt testboard(): 6 quân trở lên luôn thắng; đúng 5 quân thì thắng,
 *   trừ khi bật luật chặn 2 đầu và cả 2 đầu đều là quân địch.
 */
static bool iswin(int r, int c, int p) {
	for (int k = 0; k < 4; k++) {
		LineInfo info = scanline(r, c, k, p);
		if (info.count >= 6) return true;
		if (info.count == 5 && !(_block2ends && info.bothOpponent)) return true;
	}
	return false;
}

/**
 * @brief Bảng điểm cho một hàng: càng dài và càng thoáng 2 đầu thì càng nguy hiểm.
 * - "Mở 2 đầu" (openEnds = 2) nguy hiểm hơn nhiều so với "mở 1 đầu",
 *   vì đối thủ không thể chặn cả 2 đầu cùng lúc.
 * - Bị chặn cả 2 đầu (openEnds = 0) thì không còn giá trị.
 */
static long long shapescore(int count, int openEnds) {
	if (openEnds == 0) return 0;
	if (count >= 5) return 1000000;
	if (count == 4) return openEnds == 2 ? 100000 : 10000;
	if (count == 3) return openEnds == 2 ? 5000 : 500;
	if (count == 2) return openEnds == 2 ? 300 : 50;
	return openEnds == 2 ? 10 : 1;
}

/**
 * @brief Điểm của ô (r, c) nếu đặt quân p vào đó (cộng điểm cả 4 hướng).
 */
static long long cellscore(int r, int c, int p) {
	if (iswin(r, c, p)) return WIN;
	long long total = 0;
	for (int k = 0; k < 4; k++) {
		LineInfo info = scanline(r, c, k, p);
		total += shapescore(info.count, info.openEnds);
	}
	return total;
}

/**
 * @brief Điểm của nước đi (r, c) với người đang tới lượt là p.
 * - Tấn công: cellscore(r, c, p), tức đặt quân mình vào đây thì hàng mình mạnh cỡ nào.
 * - Phòng thủ: cellscore(r, c, -p), tức nếu đối thủ đặt vào đây thì họ mạnh cỡ nào (chiếm trước để chặn).
 * - Tấn công nhân 11, phòng thủ nhân 10, nên khi hai bên ngang nhau thì ưu tiên tấn công.
 *   Ví dụ: mình thắng ngay (11 x WIN) được ưu tiên hơn chặn đối thủ thắng (10 x WIN).
 */
static long long movescore(int r, int c, int p) {
	return cellscore(r, c, p) * 11 + cellscore(r, c, -p) * 10;
}

/**
 * @brief Lấy danh sách ô trống "đáng xét": các ô cách quân cờ đã có tối đa dist ô.
 * - Không cần xét những ô ở xa, vì đánh vào đó gần như vô ích. Nhờ vậy Bot chạy nhanh hơn nhiều.
 * - Bàn cờ còn trống thì trả về ô giữa bàn.
 */
static vector<Move> candidates(int dist) {
	vector<Move> list;
	bool hasStone = false;
	for (int r = 0; r < boardsize; r++) {
		for (int c = 0; c < boardsize; c++) {
			if (g[r][c] != 0) { hasStone = true; continue; }
			// [SỬA] Không đặt tên biến là "near": windows.h có macro near (rỗng) nên
			// "bool near = false;" bị biến thành "bool = false;" -> lỗi C2513.
			bool isNear = false;
			for (int dr = -dist; dr <= dist && !isNear; dr++)
				for (int dc = -dist; dc <= dist && !isNear; dc++)
					if (inside(r + dr, c + dc) && g[r + dr][c + dc] != 0)
						isNear = true;
			if (isNear) list.push_back({ r, c, 0 });
		}
	}
	if (!hasStone) list.push_back({ boardsize / 2, boardsize / 2, 0 });
	return list;
}

/**
 * @brief Lấy các nước đi đã chấm điểm và xếp từ tốt đến kém, giữ lại tối đa limit nước.
 */
static vector<Move> orderedmoves(int p, int limit) {
	vector<Move> list = candidates(2);
	for (auto& m : list)
		m.score = movescore(m.r, m.c, p);
	sort(list.begin(), list.end(), [](const Move& a, const Move& b) {
		return a.score > b.score;   // Điểm cao xếp trước
	});
	if ((int)list.size() > limit) list.resize(limit);
	return list;
}

/**
 * @brief Đánh giá cả bàn cờ theo góc nhìn của Bot: số dương là Bot đang lợi, số âm là người chơi đang lợi.
 * - Duyệt từng "hàng quân liên tiếp" (chỉ tính từ quân đầu tiên của hàng để khỏi đếm trùng),
 *   tra bảng shapescore rồi cộng (quân Bot) hoặc trừ (quân người).
 */
static long long evaluateboard() {
	long long total = 0;
	for (int r = 0; r < boardsize; r++) {
		for (int c = 0; c < boardsize; c++) {
			int p = g[r][c];
			if (p == 0) continue;
			for (int k = 0; k < 4; k++) {
				int pr = r - DR[k], pc = c - DC[k];
				if (inside(pr, pc) && g[pr][pc] == p) continue;   // Không phải quân đầu hàng

				int count = 0, rr = r, cc = c;
				while (inside(rr, cc) && g[rr][cc] == p) {
					count++;
					rr += DR[k];
					cc += DC[k];
				}
				int openEnds = 0;
				if (inside(pr, pc) && g[pr][pc] == 0) openEnds++;
				if (inside(rr, cc) && g[rr][cc] == 0) openEnds++;

				long long s = shapescore(count, openEnds);
				total += (p == BOT) ? s : -s;
			}
		}
	}
	return total;
}

/**
 * @brief Thuật toán Minimax có cắt tỉa Alpha-Beta.
 * - Minimax: Bot (MAX) chọn nước làm điểm LỚN nhất; người chơi (MIN) được giả sử
 *   cũng chơi giỏi nhất, tức chọn nước làm điểm NHỎ nhất. Hai bên thay phiên "đánh thử" trên bảng g.
 * - Alpha-Beta: alpha là điểm tốt nhất Bot chắc chắn đạt được, beta là điểm tốt nhất người chơi
 *   chắc chắn đạt được. Khi alpha >= beta thì nhánh đang xét chắc chắn không được chọn,
 *   nên bỏ qua luôn ("cắt tỉa"). Kết quả không đổi, nhưng nhanh hơn rất nhiều.
 *
 * @param depth Số nước còn được nghĩ tiếp
 * @param player Người tới lượt (BOT hoặc HUMAN)
 * @param ply Đang ở nước thứ mấy tính từ hiện tại (thắng càng sớm càng được nhiều điểm)
 */
static long long alphabeta(int depth, long long alpha, long long beta, int player, int ply) {
	if (depth == 0) return evaluateboard();

	vector<Move> moves = orderedmoves(player, 8);
	if (moves.empty()) return 0;   // Hết chỗ đánh: hòa

	long long best = (player == BOT) ? -INF : INF;
	for (auto& m : moves) {
		long long value;
		if (iswin(m.r, m.c, player)) {
			value = (player == BOT) ? (WIN - ply) : -(WIN - ply);   // Thắng ngay, không cần nghĩ tiếp
		}
		else {
			g[m.r][m.c] = player;                                    // Đánh thử
			value = alphabeta(depth - 1, alpha, beta, -player, ply + 1);
			g[m.r][m.c] = 0;                                         // Gỡ nước đánh thử
		}

		if (player == BOT) {
			best = std::max(best, value);
			alpha = std::max(alpha, best);
		}
		else {
			best = std::min(best, value);
			beta = std::min(beta, best);
		}
		if (alpha >= beta) break;   // Cắt tỉa
	}
	return best;
}

// ---------------------- 3 MỨC ĐỘ ----------------------

// Mức THƯỜNG: chọn ô điểm cao nhất; nếu nhiều ô bằng điểm nhau thì chọn ngẫu nhiên một ô
static Move mediummove() {
	vector<Move> list = candidates(2);
	long long bestScore = -1;
	vector<Move> bests;
	for (auto& m : list) {
		m.score = movescore(m.r, m.c, BOT);
		if (m.score > bestScore) {
			bestScore = m.score;
			bests.clear();
		}
		if (m.score == bestScore) bests.push_back(m);
	}
	return bests[rand() % bests.size()];
}

// Mức DỄ: tung đồng xu. 50% đánh như mức Thường, 50% đánh bừa một ô cạnh quân cờ
static Move easymove() {
	if (rand() % 2 == 0) return mediummove();
	vector<Move> list = candidates(1);
	return list[rand() % list.size()];
}

// Mức KHÓ: thử từng nước tốt, mỗi nước nghĩ tiếp 3 nước nữa bằng Minimax
static Move hardmove() {
	vector<Move> moves = orderedmoves(BOT, 10);
	if (iswin(moves[0].r, moves[0].c, BOT)) return moves[0];   // Thắng được ngay thì đánh luôn

	Move bestMove = moves[0];
	long long bestValue = -INF;
	for (auto& m : moves) {
		g[m.r][m.c] = BOT;
		long long value = alphabeta(3, bestValue, INF, HUMAN, 1);
		g[m.r][m.c] = 0;
		if (value > bestValue) {
			bestValue = value;
			bestMove = m;
		}
	}
	return bestMove;
}

/**
 * @brief Hàm duy nhất các file khác gọi: tính nước đi của Bot.
 * @param level 1 = Dễ, 2 = Thường, 3 = Khó
 * @param r, c  [ra] Hàng và cột Bot chọn đánh
 */
void botmove(int level, int& r, int& c) {
	// Chép bàn cờ thật sang bản nháp g
	for (int i = 0; i < boardsize; i++)
		for (int j = 0; j < boardsize; j++)
			g[i][j] = _a[i][j].c;

	Move m;
	if (level == 1) m = easymove();
	else if (level == 2) m = mediummove();
	else m = hardmove();

	r = m.r;
	c = m.c;
}

/**
 * @brief [MỚI] Gợi ý nước đi tốt nhất cho người chơi player (dùng bộ não của mức Khó).
 * - Bot luôn "nghĩ" mình là quân O (-1). Muốn gợi ý cho X thì ta lật dấu cả bàn cờ:
 *   quân X thành -1, quân O thành 1. Bot nghĩ cho "O" trên bàn đã lật, tức là nghĩ cho X thật.
 * @param player 1 = gợi ý cho X, -1 = gợi ý cho O
 */
void suggestmove(int player, int& r, int& c) {
	int sign = (player == BOT) ? 1 : -1;
	for (int i = 0; i < boardsize; i++)
		for (int j = 0; j < boardsize; j++)
			g[i][j] = _a[i][j].c * sign;

	Move m = hardmove();
	r = m.r;
	c = m.c;
}
