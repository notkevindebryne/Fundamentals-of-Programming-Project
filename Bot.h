#pragma once
#include "config.h"

// Tìm nước đi cho Bot (O) ngay lập tức, chặn luồng gọi (giữ cho tương thích)
void ComputerMove(int& outR, int& outC);

// Tìm nước đi trên luồng riêng để cửa sổ không bị đứng hình.
// forWho: -1 = tìm cho O (Bot), 1 = tìm cho X (dùng cho Gợi ý)
// diff: 0 Dễ, 1 Trung bình, 2 Khó
void BotStart(int forWho, int diff);
bool BotIsBusy();                     // Đang tính toán?
bool BotPoll(int& outR, int& outC);   // true khi đã có kết quả (chỉ trả 1 lần)
void BotCancel();                     // Hủy và chờ luồng dừng hẳn
