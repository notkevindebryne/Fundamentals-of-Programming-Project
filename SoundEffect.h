#pragma once
#include "config.h"

// =====================================================================
// MODULE QUẢN LÝ HIỆU ỨNG ÂM THANH (SOUND EFFECTS - SFX)
// =====================================================================

// Khởi tạo và giải phóng tài nguyên âm thanh hiệu ứng
void LoadSoundEffects();
void UnloadSoundEffects();

// Các hàm phát âm thanh (tự động kiểm tra cài đặt _sound)
void PlaySfxPlace();  // Tiếng gõ quân cờ lách cách
void PlaySfxClick();  // Tiếng click nút menu/UI
void PlaySfxTick();   // Tiếng tích tắc đếm ngược 5 giây cuối
void StopSfxTick();   // Dừng tiếng tích tắc khi đánh cờ hoặc chuyển lượt
void PlaySfxWin();    // Tiếng âm thanh kết thúc trận / thắng cuộc / đầu hàng
void PlaySfxHover();       // Rê chuột vào nút
void PlaySfxError();       // Bấm nút đang bị khóa
void PlaySfxLevelUp();     // Nhân vật lên cấp
void PlaySfxAchievement(); // Mở khóa thành tích
