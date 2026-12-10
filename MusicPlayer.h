#pragma once
#include "config.h"

// =====================================================================
// MODULE QUẢN LÝ NHẠC VÀ ÂM THANH (MUSIC PLAYER)
// =====================================================================

void LoadMusicPlayer();
void UnloadMusicPlayer();

void OpenMusicPlayer();
void CloseMusicPlayer();
bool IsMusicPlayerOpen();

void UpdateMusicPlayer();
void DrawMusicPlayer();
void HandleMusicPlayerInput();

void MusicTogglePlayback();
void MusicStep(int dir);
