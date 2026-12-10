#define PIXEL_NO_HOOKS
#include "config.h"
#include "PixelFx.h"
#include "View.h"
#include "SoundEffect.h"
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <ctime>
#include <string>
#include <unordered_map>

int  gMusicVol = 70;
int  gSfxVol = 80;
bool gShakeOn = true;
bool gParticlesOn = true;
bool gShowFps = false;

// =====================================================================
// LOG LỖI
// =====================================================================
static FILE* gLog = nullptr;
static bool gPrevCrashed = false;
static const char* LOCK_FILE = "logs/running.lock";

static void TraceToFile(int level, const char* text, va_list args) {
    if (!gLog) return;
    const char* tag = "INFO";
    if (level == LOG_WARNING) tag = "WARN";
    else if (level == LOG_ERROR) tag = "ERROR";
    else if (level == LOG_FATAL) tag = "FATAL";
    else if (level < LOG_INFO) return;
    time_t now = time(nullptr);
    char ts[32];
    strftime(ts, sizeof(ts), "%H:%M:%S", localtime(&now));
    fprintf(gLog, "[%s] %-5s ", ts, tag);
    vfprintf(gLog, text, args);
    fputc('\n', gLog);
    if (level >= LOG_WARNING) fflush(gLog);
}

void LogInit() {
    if (!DirectoryExists("logs")) MakeDirectory("logs");
    gPrevCrashed = FileExists(LOCK_FILE);
    // Giữ log của lần chạy trước để tra lỗi
    if (FileExists("logs/game.log")) {
        remove("logs/game.prev.log");
        rename("logs/game.log", "logs/game.prev.log");
    }
    gLog = fopen("logs/game.log", "w");
    SetTraceLogLevel(LOG_INFO);
    SetTraceLogCallback(TraceToFile);
    FILE* lk = fopen(LOCK_FILE, "w");
    if (lk) { fputs("1", lk); fclose(lk); }
    LogInfo("Khoi dong game%s", gPrevCrashed ? " (lan truoc thoat bat thuong)" : "");
}

void LogShutdown() {
    LogInfo("Thoat binh thuong");
    remove(LOCK_FILE);
    if (gLog) { fclose(gLog); gLog = nullptr; }
}

bool LogPrevSessionCrashed() { return gPrevCrashed; }

void LogInfo(const char* fmt, ...) {
    va_list a;
    va_start(a, fmt);
    TraceToFile(LOG_INFO, fmt, a);
    va_end(a);
    if (gLog) fflush(gLog);
}

bool SafeWriteText(const char* path, const char* text, bool keepBackup) {
    std::string tmp = std::string(path) + ".tmp";
    FILE* f = fopen(tmp.c_str(), "w");
    if (!f) { TraceLog(LOG_ERROR, "Khong ghi duoc %s", tmp.c_str()); return false; }
    size_t n = strlen(text);
    bool ok = fwrite(text, 1, n, f) == n;
    ok = (fclose(f) == 0) && ok;
    if (!ok) { remove(tmp.c_str()); TraceLog(LOG_ERROR, "Ghi loi %s", path); return false; }
    if (keepBackup && FileExists(path)) {
        std::string bak = std::string(path) + ".bak";
        remove(bak.c_str());
        rename(path, bak.c_str());
    } else {
        remove(path);
    }
    if (rename(tmp.c_str(), path) != 0) { TraceLog(LOG_ERROR, "Doi ten loi %s", path); return false; }
    return true;
}

// =====================================================================
// INPUT
// =====================================================================
static int PadFor(int key) {
    switch (key) {
    case KEY_UP: case KEY_W: return GAMEPAD_BUTTON_LEFT_FACE_UP;
    case KEY_DOWN: case KEY_S: return GAMEPAD_BUTTON_LEFT_FACE_DOWN;
    case KEY_LEFT: case KEY_A: return GAMEPAD_BUTTON_LEFT_FACE_LEFT;
    case KEY_RIGHT: case KEY_D: return GAMEPAD_BUTTON_LEFT_FACE_RIGHT;
    case KEY_ENTER: case KEY_SPACE: return GAMEPAD_BUTTON_RIGHT_FACE_DOWN;
    case KEY_ESCAPE: return GAMEPAD_BUTTON_MIDDLE_RIGHT;
    case KEY_U: return GAMEPAD_BUTTON_LEFT_TRIGGER_1;
    case KEY_R: return GAMEPAD_BUTTON_RIGHT_TRIGGER_1;
    case KEY_Y: return GAMEPAD_BUTTON_RIGHT_FACE_UP;
    case KEY_N: return GAMEPAD_BUTTON_RIGHT_FACE_RIGHT;
    default: return -1;
    }
}

static bool IsNavKey(int key) {
    return key == KEY_UP || key == KEY_DOWN || key == KEY_LEFT || key == KEY_RIGHT ||
           key == KEY_W || key == KEY_A || key == KEY_S || key == KEY_D;
}

bool InputPressed(int key) {
    if (IsKeyPressed(key)) return true;
    if (IsNavKey(key) && IsKeyPressedRepeat(key)) return true;
    int pb = PadFor(key);
    if (pb >= 0 && IsGamepadAvailable(0) && IsGamepadButtonPressed(0, pb)) return true;
    // Nút B của tay cầm cũng là "quay lại"
    if (key == KEY_ESCAPE && IsGamepadAvailable(0) && IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT)) return true;
    return false;
}

// =====================================================================
// HẠT HIỆU ỨNG (object pool cố định, không cấp phát khi chạy)
// =====================================================================
struct Particle { float x, y, vx, vy, life, maxLife, size, gravity, spin; Color c; bool square; };
static const int MAX_PARTICLES = 600;
static Particle parts[MAX_PARTICLES];
static int partCount = 0;

static float Rnd(float a, float b) { return a + (b - a) * (float)GetRandomValue(0, 10000) / 10000.0f; }

static Particle* NewParticle() {
    if (partCount < MAX_PARTICLES) return &parts[partCount++];
    // Hết chỗ: ghi đè hạt cũ nhất (đầu mảng) để không bao giờ cấp phát thêm
    return &parts[GetRandomValue(0, MAX_PARTICLES - 1)];
}

void FxEmitBurst(Vector2 p, Color c, int count, float speed, float size) {
    if (!gParticlesOn) return;
    for (int i = 0; i < count; i++) {
        Particle* q = NewParticle();
        float a = Rnd(0, 2 * PI), s = Rnd(0.35f, 1.0f) * speed;
        *q = { p.x, p.y, cosf(a) * s, sinf(a) * s - speed * 0.25f, 0, Rnd(0.35f, 0.7f), size * Rnd(0.7f, 1.3f), 380.0f, 0, c, true };
    }
}

void FxEmitConfetti(Rectangle area, int count) {
    if (!gParticlesOn) return;
    const Color pal[6] = { {255, 205, 60, 255}, {255, 110, 90, 255}, {90, 200, 255, 255},
                           {120, 230, 120, 255}, {255, 150, 220, 255}, {255, 255, 255, 255} };
    for (int i = 0; i < count; i++) {
        Particle* q = NewParticle();
        *q = { Rnd(area.x, area.x + area.width), Rnd(area.y - 40, area.y), Rnd(-40, 40), Rnd(40, 160),
               0, Rnd(1.8f, 3.2f), Rnd(3, 6), 90.0f, Rnd(-8, 8), pal[GetRandomValue(0, 5)], true };
    }
}

void FxAmbientDust(float rate) {
    if (!gParticlesOn) return;
    static float acc = 0;
    acc += rate * GetFrameTime();
    while (acc >= 1.0f) {
        acc -= 1.0f;
        Particle* q = NewParticle();
        *q = { Rnd(0, SCREEN_WIDTH), Rnd(SCREEN_HEIGHT * 0.3f, SCREEN_HEIGHT + 10), Rnd(-6, 6), Rnd(-18, -8),
               0, Rnd(4.0f, 7.0f), (float)GetRandomValue(1, 2) * 2.0f, 0.0f, 0, Color{ 255, 240, 200, 150 }, true };
    }
}

struct FloatText { char text[32]; float x, y, life; Color c; int size; };
static FloatText floats[16];
static int floatNext = 0;

void FxFloatText(Vector2 p, const char* text, Color c, int size) {
    FloatText& f = floats[floatNext];
    floatNext = (floatNext + 1) % 16;
    snprintf(f.text, sizeof(f.text), "%s", text);
    f.x = p.x; f.y = p.y; f.life = 1.0f; f.c = c; f.size = size;
}

static float shakeTrauma = 0.0f;
void FxShake(float amount) {
    if (!gShakeOn) return;
    shakeTrauma = fminf(1.0f, shakeTrauma + amount);
}
Vector2 FxShakeOffset() {
    if (shakeTrauma <= 0.0f) return { 0, 0 };
    float s = shakeTrauma * shakeTrauma * 7.0f;
    float t = (float)GetTime() * 60.0f;
    // Làm tròn theo pixel để hình pixel không bị nhòe khi rung
    return { roundf(sinf(t * 1.7f) * s), roundf(cosf(t * 2.3f) * s) };
}

static Color flashCol = { 0, 0, 0, 0 };
static float flashLeft = 0, flashTotal = 0;
void FxFlashScreen(Color c, float seconds) { flashCol = c; flashLeft = flashTotal = seconds; }

void FxClear() { partCount = 0; for (auto& f : floats) f.life = 0; shakeTrauma = 0; }

void FxUpdateDraw() {
    float dt = fminf(GetFrameTime(), 1.0f / 20.0f);
    shakeTrauma = fmaxf(0.0f, shakeTrauma - dt * 1.8f);

    for (int i = 0; i < partCount;) {
        Particle& p = parts[i];
        p.life += dt;
        if (p.life >= p.maxLife) { parts[i] = parts[--partCount]; continue; }
        p.vy += p.gravity * dt;
        p.x += p.vx * dt;
        p.y += p.vy * dt;
        if (p.spin != 0) p.vx += sinf(p.life * p.spin) * 30.0f * dt;
        float k = 1.0f - p.life / p.maxLife;
        Color c = p.c;
        c.a = (unsigned char)(c.a * fminf(1.0f, k * 2.0f));
        float s = roundf(p.size);
        DrawRectangle((int)p.x, (int)p.y, (int)s, (int)s, c);
        i++;
    }
    for (auto& f : floats) {
        if (f.life <= 0) continue;
        f.life -= dt * 0.9f;
        f.y -= 32.0f * dt;
        float a = fminf(1.0f, f.life * 2.5f);
        int w = MeasureText(f.text, f.size);
        DrawText(f.text, (int)f.x - w / 2 + 1, (int)f.y + 1, f.size, Fade(BLACK, 0.6f * a));
        DrawText(f.text, (int)f.x - w / 2, (int)f.y, f.size, Fade(f.c, a));
    }
    if (flashLeft > 0) {
        flashLeft -= dt;
        Color c = flashCol;
        c.a = (unsigned char)(c.a * fmaxf(0.0f, flashLeft / flashTotal));
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, c);
    }
}

// =====================================================================
// CHUYỂN CẢNH PIXEL: lưới ô vuông tan dần theo thứ tự ngẫu nhiên cố định
// =====================================================================
static double transStart = -10.0;
void FxStartTransition() {
    transStart = GetTime();
    // Bụi lơ lửng của menu không theo sang màn hình khác (pháo giấy thì giữ)
    for (int i = 0; i < partCount;) {
        if (parts[i].gravity == 0.0f) parts[i] = parts[--partCount];
        else i++;
    }
}

void FxDrawTransition() {
    const float DUR = 0.38f;
    float t = (float)(GetTime() - transStart) / DUR;
    if (t < 0.0f || t >= 1.0f) return;
    const int B = 30;
    for (int gy = 0; gy * B < SCREEN_HEIGHT; gy++) {
        for (int gx = 0; gx * B < SCREEN_WIDTH; gx++) {
            unsigned h = (unsigned)(gx * 73856093u) ^ (unsigned)(gy * 19349663u);
            h = (h ^ (h >> 13)) * 0x5bd1e995u;
            float thr = (float)(h % 1000) / 1000.0f * 0.7f + (float)gy / (SCREEN_HEIGHT / B) * 0.3f;
            if (t < thr) DrawRectangle(gx * B, gy * B, B, B, Color{ 20, 12, 8, 255 });
        }
    }
}

// =====================================================================
// KHUNG / NÚT PIXEL
// =====================================================================
static Color Shade(Color c, float k) {
    auto f = [&](unsigned char v) { float r = v * k; return (unsigned char)(r > 255 ? 255 : (r < 0 ? 0 : r)); };
    return { f(c.r), f(c.g), f(c.b), c.a };
}
static Color Lighten(Color c, float k) {
    return { (unsigned char)(c.r + (255 - c.r) * k), (unsigned char)(c.g + (255 - c.g) * k),
             (unsigned char)(c.b + (255 - c.b) * k), c.a };
}

static Rectangle Snap(Rectangle r) { return { roundf(r.x), roundf(r.y), roundf(r.width), roundf(r.height) }; }

// Khối có góc bậc thang 2 nấc (kiểu pixel), các phần không chồng nhau nên màu trong suốt vẫn đều
static void SteppedFill(Rectangle r, int step, Color c) {
    r = Snap(r);
    int x = (int)r.x, y = (int)r.y, w = (int)r.width, h = (int)r.height;
    int s = step / 2;
    if (step < 2 || w < step * 2 + 2 || h < step * 2 + 2) { DrawRectangle(x, y, w, h, c); return; }
    DrawRectangle(x + step, y, w - 2 * step, s, c);
    DrawRectangle(x + s, y + s, w - 2 * s, step - s, c);
    DrawRectangle(x, y + step, w, h - 2 * step, c);
    DrawRectangle(x + s, y + h - step, w - 2 * s, step - s, c);
    DrawRectangle(x + step, y + h - s, w - 2 * step, s, c);
}

static void SteppedOutline(Rectangle r, int step, int t, Color c) {
    r = Snap(r);
    int x = (int)r.x, y = (int)r.y, w = (int)r.width, h = (int)r.height;
    int s = step / 2;
    if (step < 2 || w < step * 2 + 2 || h < step * 2 + 2) { DrawRectangleLinesEx(r, (float)t, c); return; }
    DrawRectangle(x + step, y, w - 2 * step, t, c);              // trên
    DrawRectangle(x + step, y + h - t, w - 2 * step, t, c);      // dưới
    DrawRectangle(x, y + step, t, h - 2 * step, c);              // trái
    DrawRectangle(x + w - t, y + step, t, h - 2 * step, c);      // phải
    // bậc góc
    DrawRectangle(x + s, y + s, step - s + t - t, t, c);
    DrawRectangle(x + s, y + s, t, step - s, c);
    DrawRectangle(x + w - step, y + s, step - s, t, c);
    DrawRectangle(x + w - s - t, y + s, t, step - s, c);
    DrawRectangle(x + s, y + h - s - t, step - s, t, c);
    DrawRectangle(x + s, y + h - step, t, step - s, c);
    DrawRectangle(x + w - step, y + h - s - t, step - s, t, c);
    DrawRectangle(x + w - s - t, y + h - step, t, step - s, c);
    // nối bậc với cạnh
    DrawRectangle(x + step - t, y + s, t, s + t, c);
    DrawRectangle(x + w - step, y + s, t, s + t, c);
    DrawRectangle(x + step - t, y + h - step, t, s, c);
    DrawRectangle(x + w - step, y + h - step, t, s, c);
    DrawRectangle(x + s, y + step - t, s, t, c);
    DrawRectangle(x + w - step, y + step - t, s, t, c);
    DrawRectangle(x + s, y + h - step, s, t, c);
    DrawRectangle(x + w - step, y + h - step, s, t, c);
}

static int StepFor(Rectangle r) {
    float m = fminf(r.width, r.height);
    if (m < 22) return 2;
    if (m < 60) return 4;
    return 6;
}

static bool LooksLikeButton(Rectangle r) {
    return r.height >= 20 && r.height <= 70 && r.width >= 24 && r.width <= 420;
}

// Âm thanh rê chuột: chỉ kêu khi con trỏ vừa đi vào một nút mới
// Mỗi khung hình chỉ lấy nút trên cùng (vẽ sau cùng) đang được trỏ;
// so với khung trước, khác thì mới kêu -> khung lồng nhau không kêu liên tục.
static unsigned gHoverId = 0;
static unsigned gHoverCandidate = 0;
static unsigned RectId(Rectangle r) {
    return (unsigned)((int)r.x * 73856093) ^ (unsigned)((int)r.y * 19349663) ^ (unsigned)((int)r.width * 83492791);
}
static void NoteHover(Rectangle r) {
    gHoverCandidate = RectId(r);
}

void PixelFrameEnd() {
    if (gHoverCandidate != 0 && gHoverCandidate != gHoverId) PlaySfxHover();
    gHoverId = gHoverCandidate; // = 0 khi không trỏ nút nào -> trỏ lại vẫn có tiếng
    gHoverCandidate = 0;
}

void PixelPanel(Rectangle r, Color fill, Color border, int step) {
    r = Snap(r);
    if (fill.a >= 200) SteppedFill({ r.x + 3, r.y + 4, r.width, r.height }, step, Color{ 0, 0, 0, 90 });
    SteppedFill(r, step, fill);
    if (fill.a >= 200 && r.height > 14) {
        // vát nổi: mép trên sáng, mép dưới tối
        DrawRectangle((int)r.x + step, (int)r.y + 3, (int)r.width - 2 * step, 2, Lighten(fill, 0.22f));
        DrawRectangle((int)r.x + step, (int)(r.y + r.height) - 5, (int)r.width - 2 * step, 2, Shade(fill, 0.68f));
    }
    if (border.a > 0) SteppedOutline(r, step, 2, border);
}

void PixelHookRounded(Rectangle r, float roundness, int segments, Color c) {
    (void)roundness; (void)segments;
    Vector2 m = GetGameMousePosition();
    // Bóng đổ cũ (màu đen mờ) -> bóng pixel cứng
    if (c.r < 10 && c.g < 10 && c.b < 10 && c.a < 200) {
        SteppedFill(r, StepFor(r), Color{ 0, 0, 0, (unsigned char)(c.a * 0.7f) });
        return;
    }
    Color fill = c;
    if (LooksLikeButton(r) && CheckCollisionPointRec(m, r)) {
        NoteHover(r);
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            fill = Shade(c, 0.8f);
            SteppedFill(r, StepFor(r), fill);
            DrawRectangle((int)r.x + StepFor(r), (int)r.y + 2, (int)r.width - 2 * StepFor(r), 3, Shade(c, 0.55f)); // lõm xuống
            return;
        }
        fill = Lighten(c, 0.12f);
    }
    int st = StepFor(r);
    SteppedFill(r, st, fill);
    if (fill.a >= 200 && r.height > 14) {
        DrawRectangle((int)r.x + st, (int)r.y + 2, (int)r.width - 2 * st, 2, Lighten(fill, 0.25f));
        DrawRectangle((int)r.x + st, (int)(r.y + r.height) - 4, (int)r.width - 2 * st, 2, Shade(fill, 0.65f));
    }
}

void PixelHookRoundedLines(Rectangle r, float roundness, int segments, float thick, Color c) {
    (void)roundness; (void)segments;
    int t = (int)fmaxf(1.0f, roundf(thick));
    if (t > 3) t = 3;
    Color col = c;
    if (LooksLikeButton(r) && CheckCollisionPointRec(GetGameMousePosition(), r)) col = Lighten(c, 0.35f);
    SteppedOutline(r, StepFor(r), t, col);
}

void PixelButtonDraw(Rectangle r, const char* label, int fontSize, PixelBtnStyle style, bool enabled, bool selected) {
    Vector2 m = GetGameMousePosition();
    bool hover = enabled && CheckCollisionPointRec(m, r);
    bool down = hover && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    Color base, border, text;
    switch (style) {
    case PB_PRIMARY: base = { 214, 108, 44, 255 }; border = { 255, 214, 120, 255 }; text = WHITE; break;
    case PB_DANGER:  base = { 150, 40, 32, 255 };  border = { 240, 130, 110, 255 }; text = { 255, 220, 215, 255 }; break;
    case PB_GHOST:   base = { 40, 26, 20, 220 };   border = { 160, 120, 90, 255 };  text = { 235, 215, 185, 255 }; break;
    default:         base = { 86, 60, 46, 255 };   border = { 211, 176, 131, 255 }; text = GOLD; break;
    }
    if (selected && style == PB_NORMAL) { base = { 214, 108, 44, 255 }; text = WHITE; }
    if (!enabled) { base = { 58, 50, 46, 255 }; border = { 100, 90, 84, 255 }; text = { 130, 120, 112, 255 }; }
    Rectangle q = Snap(r);
    int st = StepFor(q);
    int lift = hover && !down ? -2 : 0;
    int sink = down ? 2 : 0;
    // bóng cứng phía dưới
    SteppedFill({ q.x, q.y + 4, q.width, q.height }, st, Color{ 0, 0, 0, 110 });
    Rectangle b = { q.x, q.y + lift + sink, q.width, q.height };
    Color fill = hover ? Lighten(base, down ? 0.0f : 0.14f) : base;
    if (down) fill = Shade(base, 0.82f);
    SteppedFill(b, st, fill);
    if (!down) {
        DrawRectangle((int)b.x + st, (int)b.y + 2, (int)b.width - 2 * st, 2, Lighten(fill, 0.28f));
        DrawRectangle((int)b.x + st, (int)(b.y + b.height) - 4, (int)b.width - 2 * st, 2, Shade(fill, 0.62f));
    } else {
        DrawRectangle((int)b.x + st, (int)b.y + 2, (int)b.width - 2 * st, 3, Shade(fill, 0.6f));
    }
    SteppedOutline(b, st, 2, hover ? Lighten(border, 0.35f) : border);
    if (label && label[0]) {
        int fs = fontSize;
        while (fs > 7 && MeasureText(label, fs) > (int)b.width - 16) fs--;
        int tw = MeasureText(label, fs);
        int tx = (int)(b.x + (b.width - tw) / 2), ty = (int)(b.y + (b.height - fs) / 2);
        DrawText(label, tx + 1, ty + 1, fs, Color{ 0, 0, 0, 120 });
        DrawText(label, tx, ty, fs, hover ? WHITE : text);
    }
    if (hover) NoteHover(r);
}

bool PixelButton(Rectangle r, const char* label, int fontSize, PixelBtnStyle style, bool enabled, bool selected) {
    PixelButtonDraw(r, label, fontSize, style, enabled, selected);
    Vector2 m = GetGameMousePosition();
    bool hover = enabled && CheckCollisionPointRec(m, r);
    static unsigned pressedId = 0;
    unsigned id = RectId(r);
    if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) pressedId = id;
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        bool clicked = hover && pressedId == id;
        if (pressedId == id) pressedId = 0;
        if (clicked) { PlaySfxClick(); return true; }
    }
    if (!enabled && CheckCollisionPointRec(m, r) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) PlaySfxError();
    return false;
}

int PixelSlider(Rectangle r, int value, unsigned id) {
    static unsigned dragging = 0;
    Vector2 m = GetGameMousePosition();
    Rectangle hit = { r.x - 6, r.y - 10, r.width + 12, r.height + 20 };
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m, hit)) dragging = id;
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT) && dragging == id) { dragging = 0; PlaySfxClick(); }
    if (dragging == id) {
        float t = (m.x - r.x) / r.width;
        value = (int)roundf(fminf(fmaxf(t, 0.0f), 1.0f) * 100.0f);
    }
    // rãnh
    SteppedFill(r, 2, Color{ 30, 18, 12, 255 });
    int fillW = (int)(r.width * value / 100.0f);
    // thanh đầy chia vạch kiểu pixel
    for (int x = 0; x < fillW; x += 6) {
        int w = (x + 5 <= fillW) ? 5 : fillW - x;
        DrawRectangle((int)r.x + x + 1, (int)r.y + 2, w, (int)r.height - 4, Color{ 230, 140, 60, 255 });
    }
    SteppedOutline(r, 2, 2, Color{ 140, 100, 75, 255 });
    float kx = r.x + r.width * value / 100.0f;
    bool hot = dragging == id || CheckCollisionPointRec(m, hit);
    Rectangle knob = { roundf(kx - 7), r.y - 6, 14, r.height + 12 };
    SteppedFill({ knob.x, knob.y + 2, knob.width, knob.height }, 2, Color{ 0, 0, 0, 110 });
    SteppedFill(knob, 2, hot ? Color{ 255, 225, 150, 255 } : Color{ 240, 200, 120, 255 });
    SteppedOutline(knob, 2, 2, Color{ 92, 45, 38, 255 });
    return value;
}

bool PixelToggle(Rectangle r, bool on) {
    Vector2 m = GetGameMousePosition();
    bool hover = CheckCollisionPointRec(m, r);
    SteppedFill(r, 4, on ? Color{ 70, 150, 60, 255 } : Color{ 60, 42, 34, 255 });
    SteppedOutline(r, 4, 2, hover ? Color{ 255, 230, 170, 255 } : Color{ 211, 176, 131, 255 });
    int kw = (int)r.height - 8;
    float target = on ? (r.width - kw - 4) : 4.0f;
    static std::unordered_map<unsigned, float> pos;
    unsigned id = RectId(r);
    auto it = pos.find(id);
    float cur = (it == pos.end()) ? target : it->second;
    cur += (target - cur) * fminf(1.0f, GetFrameTime() * 18.0f);
    pos[id] = cur;
    Rectangle k = { roundf(r.x + cur), r.y + 4, (float)kw, (float)kw };
    SteppedFill(k, 2, Color{ 250, 236, 210, 255 });
    SteppedOutline(k, 2, 2, Color{ 92, 45, 38, 255 });
    DrawText(on ? Loc("BẬT", "ON") : Loc("TẮT", "OFF"), on ? (int)r.x + 8 : (int)(r.x + r.width) - 30, (int)r.y + ((int)r.height - 11) / 2, 11,
             on ? WHITE : Color{ 200, 180, 160, 255 });
    if (hover) NoteHover(r);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

int PixelTabs(Rectangle r, const char** labels, int count, int current) {
    Vector2 m = GetGameMousePosition();
    float w = r.width / count;
    static std::unordered_map<unsigned, float> under;
    unsigned id = RectId(r);
    float target = r.x + current * w;
    auto it = under.find(id);
    float cur = (it == under.end()) ? target : it->second;
    cur += (target - cur) * fminf(1.0f, GetFrameTime() * 16.0f);
    under[id] = cur;
    SteppedFill(r, 4, Color{ 30, 18, 12, 230 });
    // khối chọn trượt theo tab
    SteppedFill({ roundf(cur + 3), r.y + 3, w - 6, r.height - 6 }, 4, Color{ 214, 108, 44, 255 });
    int result = current;
    for (int i = 0; i < count; i++) {
        Rectangle t = { r.x + i * w, r.y, w, r.height };
        bool h = CheckCollisionPointRec(m, t);
        if (h && i != current) {
            SteppedOutline({ t.x + 3, t.y + 3, t.width - 6, t.height - 6 }, 4, 2, Color{ 255, 220, 160, 160 });
            NoteHover(t);
        }
        int fs = 13;
        while (fs > 8 && MeasureText(labels[i], fs) > (int)w - 12) fs--;
        int tw = MeasureText(labels[i], fs);
        DrawText(labels[i], (int)(t.x + (w - tw) / 2), (int)(t.y + (r.height - fs) / 2), fs, i == current ? WHITE : Color{ 220, 190, 150, 255 });
        if (h && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && i != current) { result = i; PlaySfxClick(); }
    }
    SteppedOutline(r, 4, 2, Color{ 211, 176, 131, 255 });
    return result;
}

// =====================================================================
// THÀNH TÍCH + CẤP ĐỘ (progress.txt)
// =====================================================================
static const AchInfo ACH[ACH_COUNT] = {
    { "Khởi đầu", "First Blood", "Thắng ván đầu tiên", "Win your first game" },
    { "Học trò ngoan", "Good Student", "Thắng Bot mức Dễ", "Beat the Easy bot" },
    { "Lớp phó học tập", "Class Monitor", "Thắng Bot mức Trung bình", "Beat the Medium bot" },
    { "Thủ khoa", "Valedictorian", "Thắng Bot mức Khó", "Beat the Hard bot" },
    { "Tốc chiến", "Blitz", "Thắng trong 9 nước của mình", "Win within 9 of your moves" },
    { "Chuỗi thắng", "On Fire", "Thắng Bot 3 ván liên tiếp", "Beat the bot 3 times in a row" },
    { "Không hối tiếc", "No Regrets", "Thắng Bot Khó không đi lại", "Beat Hard bot without undo" },
    { "Chăm chỉ", "Dedicated", "Chơi 10 ván", "Play 10 games" },
    { "Cao thủ", "Veteran", "Chơi 50 ván", "Play 50 games" },
    { "Cả lớp đều giỏi", "Whole Class", "Thắng với cả 6 nhân vật", "Win with all 6 characters" },
    { "Bất phân thắng bại", "Stalemate", "Hòa một ván đầy bàn", "Draw a full board" },
    { "Tia chớp", "Lightning", "Thắng khi giới hạn lượt 10 giây", "Win with a 10s turn limit" },
};

static unsigned gAchBits = 0;
static int gGames = 0, gStreak = 0, gBestStreak = 0;
static int gExp[TOTAL_CHARS] = { 0 };
static unsigned gCharWonMask = 0;

// Banner thành tích (hàng đợi nhỏ)
static int achQueue[8]; static int achQ = 0; static double achShownAt = -10.0; static int achShowing = -1;

const AchInfo& AchGet(int id) { return ACH[id]; }
bool AchUnlocked(int id) { return (gAchBits >> id) & 1u; }
int AchCount() { int n = 0; for (int i = 0; i < ACH_COUNT; i++) n += AchUnlocked(i); return n; }
int AchGamesPlayed() { return gGames; }
int AchBestStreak() { return gBestStreak; }

void AchUnlock(int id) {
    if (id < 0 || id >= ACH_COUNT || AchUnlocked(id)) return;
    gAchBits |= (1u << id);
    if (achQ < 8) achQueue[achQ++] = id;
    LogInfo("Mo khoa thanh tich %d", id);
}

void AchLoad() {
    FILE* f = fopen("progress.txt", "r");
    if (!f) f = fopen("progress.txt.bak", "r");
    if (!f) return;
    char key[32];
    while (fscanf(f, "%31s", key) == 1) {
        std::string k = key;
        if (k == "ach") { if (fscanf(f, "%u", &gAchBits) != 1) break; }
        else if (k == "games") { if (fscanf(f, "%d", &gGames) != 1) break; }
        else if (k == "streak") { if (fscanf(f, "%d %d", &gStreak, &gBestStreak) != 2) break; }
        else if (k == "charwon") { if (fscanf(f, "%u", &gCharWonMask) != 1) break; }
        else if (k == "exp") { for (int i = 0; i < TOTAL_CHARS; i++) if (fscanf(f, "%d", &gExp[i]) != 1) gExp[i] = 0; }
    }
    fclose(f);
}

void AchSave() {
    std::string s;
    s += "ach " + std::to_string(gAchBits) + "\n";
    s += "games " + std::to_string(gGames) + "\n";
    s += "streak " + std::to_string(gStreak) + " " + std::to_string(gBestStreak) + "\n";
    s += "charwon " + std::to_string(gCharWonMask) + "\n";
    s += "exp";
    for (int i = 0; i < TOTAL_CHARS; i++) s += " " + std::to_string(gExp[i]);
    s += "\n";
    SafeWriteText("progress.txt", s.c_str());
}

void AchReset() {
    gAchBits = 0; gGames = 0; gStreak = 0; gBestStreak = 0; gCharWonMask = 0;
    for (int& e : gExp) e = 0;
    AchSave();
}

int CharExp(int ch) { return (ch >= 0 && ch < TOTAL_CHARS) ? gExp[ch] : 0; }
// Cấp n cần tổng 50*n*(n-1) EXP: 0, 100, 300, 600, 1000...
int CharLevel(int ch) {
    int e = CharExp(ch), n = 1;
    while (50 * (n + 1) * n <= e && n < 99) n++;
    return n;
}
float CharLevelProgress(int ch) {
    int n = CharLevel(ch);
    int lo = 50 * n * (n - 1), hi = 50 * (n + 1) * n;
    return (float)(CharExp(ch) - lo) / (float)(hi - lo);
}
int CharAddExp(int ch, int amount) {
    if (ch < 0 || ch >= TOTAL_CHARS) return 0;
    int before = CharLevel(ch);
    gExp[ch] += amount;
    return CharLevel(ch) - before;
}

void AchOnMatchEnd(int winner, int botDiff, int moves, bool usedUndo) {
    gGames++;
    // Góc nhìn người chơi: đấu Bot thì người chơi là X; 2 người thì bên thắng là "người chơi"
    bool humanWon = (botDiff >= 0) ? (winner == 1) : (winner == 1 || winner == -1);
    int winnerChar = (winner == 1) ? _player1Char : (winner == -1 ? _player2Char : -1);
    if (humanWon) {
        AchUnlock(ACH_FIRST_WIN);
        if (winnerChar >= 0) gCharWonMask |= (1u << winnerChar);
        if (gCharWonMask == (1u << TOTAL_CHARS) - 1) AchUnlock(ACH_ALL_CHARS);
        int myMoves = (moves + 1) / 2;
        if (myMoves <= 9) AchUnlock(ACH_FAST_WIN);
        if (_turnTimeLimit == 10) AchUnlock(ACH_LIGHTNING);
    }
    if (botDiff >= 0) {
        if (winner == 1) {
            if (botDiff == 0) AchUnlock(ACH_BEAT_EASY);
            if (botDiff == 1) AchUnlock(ACH_BEAT_MEDIUM);
            if (botDiff == 2) { AchUnlock(ACH_BEAT_HARD); if (!usedUndo) AchUnlock(ACH_NO_UNDO_HARD); }
            gStreak++;
            if (gStreak > gBestStreak) gBestStreak = gStreak;
            if (gStreak >= 3) AchUnlock(ACH_STREAK3);
        } else {
            gStreak = 0;
        }
    }
    if (winner == 0) AchUnlock(ACH_DRAW);
    if (gGames >= 10) AchUnlock(ACH_GAMES10);
    if (gGames >= 50) AchUnlock(ACH_GAMES50);

    // EXP: thắng 30, hòa 15, thua 10 (chỉ nhân vật của người thật)
    auto give = [&](int ch, int side) {
        int amount = (winner == side) ? 30 : (winner == 0 ? 15 : 10);
        int up = CharAddExp(ch, amount);
        Vector2 at = { side == 1 ? 132.0f : 827.0f, 250.0f };
        FxFloatText(at, TextFormat("+%d EXP", amount), Color{ 140, 230, 255, 255 }, 16);
        if (up > 0) {
            FxFloatText({ at.x, at.y - 26 }, TextFormat(Loc("LÊN CẤP %d!", "LEVEL %d!"), CharLevel(ch)), Color{ 255, 214, 80, 255 }, 18);
            PlaySfxLevelUp();
        }
    };
    give(_player1Char, 1);
    if (botDiff < 0) give(_player2Char, -1);
    AchSave();
}

// Banner thành tích: trượt từ dưới lên ở góc trái (không che tiêu đề / đồng hồ / thẻ người chơi)
void DrawAchievementBanner() {
    double now = GetTime();
    if (achShowing < 0 && achQ > 0) {
        achShowing = achQueue[0];
        for (int i = 1; i < achQ; i++) achQueue[i - 1] = achQueue[i];
        achQ--;
        achShownAt = now;
        PlaySfxAchievement();
    }
    if (achShowing < 0) return;
    float t = (float)(now - achShownAt);
    if (t > 3.2f) { achShowing = -1; return; }
    float in = fminf(t / 0.25f, 1.0f), out = t > 2.9f ? (3.2f - t) / 0.3f : 1.0f;
    float y = (float)SCREEN_HEIGHT + 4.0f - 70.0f * (1.0f - (1.0f - in) * (1.0f - in)) * out;
    Rectangle r = { 12.0f, roundf(y), 250.0f, 56.0f };
    PixelPanel(r, Color{ 48, 30, 22, 245 }, GOLD, 6);
    // cúp pixel
    int cx = (int)r.x + 14, cy = (int)r.y + 10;
    DrawRectangle(cx, cy, 24, 14, GOLD);
    DrawRectangle(cx - 4, cy + 2, 4, 8, GOLD);
    DrawRectangle(cx + 24, cy + 2, 4, 8, GOLD);
    DrawRectangle(cx + 8, cy + 14, 8, 8, GOLD);
    DrawRectangle(cx + 4, cy + 22, 16, 4, Color{ 200, 150, 40, 255 });
    DrawRectangle(cx + 4, cy + 2, 4, 6, Color{ 255, 240, 170, 255 });
    const AchInfo& a = ACH[achShowing];
    DrawText(Loc("THÀNH TÍCH MỚI!", "ACHIEVEMENT UNLOCKED!"), (int)r.x + 52, (int)r.y + 10, 10, Color{ 255, 214, 120, 255 });
    const char* nm = Loc(a.nameVI, a.nameEN);
    int fs = 14;
    while (fs > 9 && MeasureText(nm, fs) > (int)r.width - 62) fs--;
    DrawText(nm, (int)r.x + 52, (int)r.y + 30, fs, WHITE);
}
