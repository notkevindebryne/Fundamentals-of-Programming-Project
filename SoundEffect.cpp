#include "SoundEffect.h"
#include "PixelFx.h"
#include <cmath>
#include <cstdlib>

static Sound sndPlace;
static Sound sndClick;
static Sound sndTick;
static Sound sndWin;
static Sound sndHover;
static Sound sndError;
static Sound sndLevel;
static Sound sndAch;

static float SfxVol() { return (float)gSfxVol / 100.0f; }
static bool soundsLoaded = false;

// Tạo sóng âm thanh tự sinh (Procedural PCM 16-bit Mono 44100Hz)
static Sound GenerateProceduralSound(int type) {
  unsigned int sampleRate = 44100;
  float duration = 0.1f;

  if (type == 1)
    duration = 0.09f; // Tiếng gõ quân cờ
  else if (type == 2)
    duration = 0.04f; // Tiếng click nút UI
  else if (type == 3)
    duration = 0.05f; // Tiếng tích tắc đếm ngược
  else if (type == 4)
    duration = 1.2f; // Tiếng thắng cuộc (chuỗi hợp âm vinh quang)
  else if (type == 5)
    duration = 0.03f; // Tiếng rê chuột qua nút (rất nhẹ)
  else if (type == 6)
    duration = 0.14f; // Tiếng báo lỗi (nút bị khóa)
  else if (type == 7)
    duration = 0.5f; // Lên cấp
  else if (type == 8)
    duration = 0.7f; // Mở khóa thành tích

  unsigned int frameCount = (unsigned int)(sampleRate * duration);
  short *samples = (short *)malloc(frameCount * sizeof(short));

  const float PI_VAL = 3.14159265358979323846f;

  for (unsigned int i = 0; i < frameCount; i++) {
    float t = (float)i / (float)sampleRate;
    float val = 0.0f;

    if (type == 1) {
      // Tiếng gõ quân cờ (Wood/Stone click): Tần số rơi nhanh từ 900Hz xuống
      // 220Hz kèm decay
      float env = expf(-t * 45.0f);
      float freq = 220.0f + 680.0f * expf(-t * 60.0f);
      float wave = sinf(2.0f * PI_VAL * freq * t);
      // Thêm chút tiếng click ban đầu
      float click =
          (t < 0.005f) ? ((float)rand() / (float)RAND_MAX * 2.0f - 1.0f) : 0.0f;
      val = (wave * 0.8f + click * 0.4f) * env;
    } else if (type == 2) {
      // Tiếng click UI nhẹ nhàng: Pop 1200Hz
      float env = expf(-t * 90.0f);
      val = sinf(2.0f * PI_VAL * 1200.0f * t) * env;
    } else if (type == 3) {
      // Tiếng tích tắc đếm ngược 5 giây cuối: Tick 880Hz
      float env = expf(-t * 70.0f);
      val = sinf(2.0f * PI_VAL * 880.0f * t) * env * 0.8f;
    } else if (type == 4) {
      // Tiếng thắng cuộc (Hợp âm C - E - G - C cao dần)
      float env = expf(-t * 2.5f);
      float n1 = (t >= 0.0f) ? sinf(2.0f * PI_VAL * 523.25f * t) *
                                   expf(-(t - 0.0f) * 3.0f)
                             : 0.0f; // C5
      float n2 = (t >= 0.15f) ? sinf(2.0f * PI_VAL * 659.25f * t) *
                                    expf(-(t - 0.15f) * 3.0f)
                              : 0.0f; // E5
      float n3 = (t >= 0.30f) ? sinf(2.0f * PI_VAL * 783.99f * t) *
                                    expf(-(t - 0.30f) * 3.0f)
                              : 0.0f; // G5
      float n4 = (t >= 0.45f) ? sinf(2.0f * PI_VAL * 1046.50f * t) *
                                    expf(-(t - 0.45f) * 2.0f)
                              : 0.0f; // C6
      val = (n1 + n2 + n3 + n4) * 0.35f * env;
    } else if (type == 5) {
      // Tick 8-bit rất ngắn
      float env = expf(-t * 160.0f);
      val = (sinf(2.0f * PI_VAL * 1800.0f * t) > 0 ? 1.0f : -1.0f) * env * 0.12f;
    } else if (type == 6) {
      // Buzz trầm sóng vuông
      float env = expf(-t * 18.0f);
      val = (sinf(2.0f * PI_VAL * 140.0f * t) > 0 ? 1.0f : -1.0f) * env * 0.25f;
    } else if (type == 7) {
      // Arpeggio 8-bit đi lên: C E G C
      const float notes[4] = {523.25f, 659.25f, 783.99f, 1046.5f};
      int k = (int)(t / 0.09f);
      if (k > 3) k = 3;
      float local = t - k * 0.09f;
      float env = expf(-local * 9.0f) * (k == 3 ? expf(-(t - 0.27f) * 4.0f) : 1.0f);
      val = (sinf(2.0f * PI_VAL * notes[k] * t) > 0 ? 1.0f : -1.0f) * env * 0.22f;
    } else if (type == 8) {
      // Chuông 2 nốt G5 -> D6
      float n1 = sinf(2.0f * PI_VAL * 783.99f * t) * expf(-t * 6.0f);
      float n2 = (t >= 0.12f) ? sinf(2.0f * PI_VAL * 1174.66f * t) * expf(-(t - 0.12f) * 4.0f) : 0.0f;
      float sh = sinf(2.0f * PI_VAL * 2349.3f * t) * expf(-t * 12.0f) * 0.2f;
      val = (n1 * 0.5f + n2 * 0.6f + sh) * 0.6f;
    }

    // Clamp biên độ âm thanh 16-bit
    if (val > 1.0f)
      val = 1.0f;
    if (val < -1.0f)
      val = -1.0f;
    samples[i] = (short)(val * 32000.0f);
  }

  Wave wave = {0};
  wave.frameCount = frameCount;
  wave.sampleRate = sampleRate;
  wave.sampleSize = 16;
  wave.channels = 1;
  wave.data = samples;

  Sound snd = LoadSoundFromWave(wave);
  UnloadWave(wave); // Giải phóng buffer tạm của wave sau khi đã nạp vào
                    // GPU/Audio Device
  return snd;
}

void LoadSoundEffects() {
  if (!IsAudioDeviceReady())
    return;

  // 1. Tiếng đặt quân cờ
  if (FileExists("assets/place.wav"))
    sndPlace = LoadSound("assets/place.wav");
  else if (FileExists("assets/place.mp3"))
    sndPlace = LoadSound("assets/place.mp3");
  else
    sndPlace = GenerateProceduralSound(1);

  // 2. Tiếng click nút UI
  if (FileExists("assets/click.wav"))
    sndClick = LoadSound("assets/click.wav");
  else if (FileExists("assets/click.mp3"))
    sndClick = LoadSound("assets/click.mp3");
  else
    sndClick = GenerateProceduralSound(2);

  // 3. Tiếng tích tắc đếm ngược
  if (FileExists("assets/tick.wav"))
    sndTick = LoadSound("assets/tick.wav");
  else if (FileExists("assets/tick.mp3"))
    sndTick = LoadSound("assets/tick.mp3");
  else
    sndTick = GenerateProceduralSound(3);

  // 4. Tiếng thắng cuộc / đầu hàng kết thúc trận
  if (FileExists("assets/win.wav"))
    sndWin = LoadSound("assets/win.wav");
  else if (FileExists("assets/win.mp3"))
    sndWin = LoadSound("assets/win.mp3");
  else
    sndWin = GenerateProceduralSound(4);

  sndHover = GenerateProceduralSound(5);
  sndError = GenerateProceduralSound(6);
  sndLevel = GenerateProceduralSound(7);
  sndAch = GenerateProceduralSound(8);

  soundsLoaded = true;
}

void UnloadSoundEffects() {
  if (!soundsLoaded)
    return;
  UnloadSound(sndPlace);
  UnloadSound(sndClick);
  UnloadSound(sndTick);
  UnloadSound(sndWin);
  UnloadSound(sndHover);
  UnloadSound(sndError);
  UnloadSound(sndLevel);
  UnloadSound(sndAch);
  soundsLoaded = false;
}

void PlaySfxPlace() {
  if (!_sound || !soundsLoaded)
    return;
  SetSoundPitch(sndPlace,
                0.95f + (float)(rand() % 10) *
                            0.01f); // Biến thiên cao độ nhẹ để nghe tự nhiên
  SetSoundVolume(sndPlace, SfxVol());
  PlaySound(sndPlace);
}

void PlaySfxClick() {
  if (!_sound || !soundsLoaded)
    return;
  SetSoundVolume(sndClick, SfxVol());
  PlaySound(sndClick);
}

void PlaySfxTick() {
  if (!_sound || !soundsLoaded)
    return;
  if (IsSoundPlaying(sndTick)) {
    StopSound(sndTick);
  }
  SetSoundVolume(sndTick, SfxVol());
  PlaySound(sndTick);
}

void StopSfxTick() {
  if (!soundsLoaded)
    return;
  if (IsSoundPlaying(sndTick)) {
    StopSound(sndTick);
  }
}

void PlaySfxWin() {
  if (!_sound || !soundsLoaded)
    return;
  StopSfxTick(); // Dừng tiếng tick đếm ngược nếu trận đấu kết thúc
  SetSoundVolume(sndWin, SfxVol());
  PlaySound(sndWin);
}

static void PlayGen(Sound& s) {
  if (!_sound || !soundsLoaded)
    return;
  SetSoundVolume(s, SfxVol());
  PlaySound(s);
}
void PlaySfxHover() {
  // Không chồng tiếng rê chuột lên nhau
  if (soundsLoaded && IsSoundPlaying(sndHover))
    return;
  PlayGen(sndHover);
}
void PlaySfxError() { PlayGen(sndError); }
void PlaySfxLevelUp() { PlayGen(sndLevel); }
void PlaySfxAchievement() { PlayGen(sndAch); }
