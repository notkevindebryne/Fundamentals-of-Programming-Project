#define GLASS_NO_HOOKS
#include "config.h"
#include "View.h"
#include "rlgl.h"
#include <cmath>
#include <unordered_map>
#include <vector>

const char* gGlassShotPath = nullptr;
int gGlassShotFrames = 30;

// ---------------------------------------------------------------------
// Shader
// ---------------------------------------------------------------------
static const char* UI_VS = R"(#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;
uniform mat4 mvp;
out vec2 fragTexCoord;
out vec4 fragColor;
out vec2 fragPos;
void main() {
    fragTexCoord = vertexTexCoord;
    fragColor = vertexColor;
    fragPos = vertexPosition.xy;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)";

static const char* UI_FS = R"(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
in vec2 fragPos;
uniform sampler2D texture0;
uniform sampler2D backdrop;
uniform vec4 rect;
uniform float radius;
uniform int mode;
uniform vec4 tint;
uniform vec4 params;
uniform vec2 res;
uniform float time;
uniform vec2 mouse;
uniform float hover;
out vec4 finalColor;

float sdRound(vec2 p, vec2 b, float r) {
    vec2 q = abs(p) - b + r;
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}
float sdSeg(vec2 p, vec2 a, vec2 b) {
    vec2 pa = p - a, ba = b - a;
    float h = clamp(dot(pa, ba) / dot(ba, ba), 0.0, 1.0);
    return length(pa - ba * h);
}
float hash(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }
vec3 bd(vec2 pos) {
    vec2 uv = clamp(pos / res, vec2(0.002), vec2(0.998));
    return texture(backdrop, vec2(uv.x, 1.0 - uv.y)).rgb;
}
vec3 blob(vec2 uv, vec2 c, float r, vec3 col) {
    vec2 q = (uv - c) * vec2(res.x / res.y, 1.0);
    return col * exp(-dot(q, q) / (r * r));
}

void main() {
    // ---- Nền gradient động ----
    if (mode == 5) {
        vec2 uv = fragPos / res;
        float t = time * 0.08;
        vec3 col = mix(vec3(0.035, 0.045, 0.13), vec3(0.075, 0.03, 0.13), uv.y);
        col += blob(uv, vec2(0.20 + 0.10 * sin(t * 1.3), 0.28 + 0.12 * cos(t * 1.1)), 0.42, vec3(0.10, 0.36, 1.00) * 0.85);
        col += blob(uv, vec2(0.78 + 0.10 * cos(t * 0.9), 0.22 + 0.10 * sin(t * 1.7)), 0.40, vec3(0.62, 0.22, 0.95) * 0.80);
        col += blob(uv, vec2(0.60 + 0.14 * sin(t * 1.2 + 2.0), 0.84 + 0.08 * cos(t * 1.4)), 0.38, vec3(1.00, 0.28, 0.52) * 0.70);
        col += blob(uv, vec2(0.10 + 0.08 * cos(t * 1.5 + 1.0), 0.86 + 0.08 * sin(t * 1.0)), 0.33, vec3(0.05, 0.75, 0.85) * 0.55);
        col += blob(uv, vec2(0.96 + 0.05 * sin(t * 0.8), 0.68 + 0.12 * cos(t * 1.3 + 0.5)), 0.28, vec3(1.00, 0.60, 0.25) * 0.40);
        col = 1.0 - exp(-col * 1.15);
        col += (hash(fragPos * 1.7 + fract(time)) - 0.5) / 180.0;
        finalColor = vec4(col, 1.0);
        return;
    }

    vec2 hb = rect.zw * 0.5;
    vec2 p = fragPos - (rect.xy + hb);

    // ---- Quân cờ X / O (vector, có quầng sáng) ----
    if (mode == 6 || mode == 7) {
        float s = min(hb.x, hb.y);
        float th = s * 0.15;
        float dX;
        if (mode == 6) {
            float a = s * 0.5;
            dX = min(sdSeg(p, vec2(-a, -a), vec2(a, a)), sdSeg(p, vec2(a, -a), vec2(-a, a))) - th;
        } else {
            dX = abs(length(p) - s * 0.5) - th;
        }
        float aa = max(fwidth(dX), 0.02) * 0.75;
        float sA = 1.0 - smoothstep(-aa, aa, dX);
        float gA = exp(-max(dX, 0.0) / (s * 0.16)) * 0.38 * (1.0 - sA);
        vec3 sc = mix(tint.rgb * 1.15 + 0.10, tint.rgb * 0.78, clamp(p.y / s * 0.5 + 0.5, 0.0, 1.0));
        float spec = (1.0 - smoothstep(0.0, th * 0.55, abs(dX + th * 1.25))) * 0.45 * step(p.y, s * 0.2);
        sc += spec;
        vec3 outc = (sc * sA + tint.rgb * gA) / max(sA + gA, 1e-4);
        finalColor = vec4(min(outc, vec3(1.0)), (sA + gA) * fragColor.a * tint.a);
        return;
    }

    float r = min(radius, min(hb.x, hb.y));
    float d = sdRound(p, hb, r);
    float aa = max(fwidth(d), 0.02) * 0.75;
    float inside = 1.0 - smoothstep(-aa, aa, d);

    if (mode == 1) { // bóng đổ mềm
        float a = 1.0 - smoothstep(-params.w, params.w, d);
        finalColor = vec4(0.0, 0.0, 0.0, tint.a * a * a * fragColor.a);
        return;
    }
    if (mode == 2) { // viền phía trong mép
        float t = params.z;
        float s = 1.0 - smoothstep(t * 0.5 - aa, t * 0.5 + aa, abs(d + t * 0.5));
        finalColor = vec4(tint.rgb, tint.a * s * fragColor.a);
        return;
    }
    if (mode == 3) { // tô đặc bo góc
        finalColor = vec4(tint.rgb, tint.a * inside * fragColor.a);
        return;
    }
    if (mode == 4) { // ảnh cắt bo góc
        vec4 img = texture(texture0, fragTexCoord) * fragColor;
        finalColor = vec4(img.rgb, img.a * inside);
        return;
    }

    // ---- mode 0: kính lỏng ----
    vec2 e = vec2(0.5, 0.0);
    vec2 g = vec2(sdRound(p + e.xy, hb, r) - sdRound(p - e.xy, hb, r),
                  sdRound(p + e.yx, hb, r) - sdRound(p - e.yx, hb, r));
    vec2 n = g / max(length(g), 1e-4);
    float bezel = max(params.y, 1.0);
    float edge = clamp(1.0 + d / bezel, 0.0, 1.0);
    float bend = pow(edge, 2.2);
    vec2 off = -n * bend * params.x;          // bẻ cong nền ở mép như thấu kính
    vec3 col;
    col.r = bd(fragPos + off * 1.20).r;        // tách màu nhẹ ở mép
    col.g = bd(fragPos + off).g;
    col.b = bd(fragPos + off * 0.80).b;
    float l = dot(col, vec3(0.299, 0.587, 0.114));
    col = mix(vec3(l), col, 1.10) * 0.94;      // rực nhẹ, tối nhẹ cho chữ trắng nổi
    col = mix(col, tint.rgb, tint.a);          // phủ màu kính
    float ty = clamp((fragPos.y - rect.y) / max(rect.w, 1.0), 0.0, 1.0);
    col += vec3(0.06) * (1.0 - ty) * (1.0 - ty);
    col += vec3(0.09) * edge * edge;
    vec2 L = normalize(vec2(-0.55, -0.85));
    float rim = 1.0 - smoothstep(0.0, 1.3, abs(d + 0.85));
    float lit = 0.22 + 0.95 * pow(max(dot(n, L), 0.0), 1.6) + 0.45 * pow(max(dot(n, -L), 0.0), 2.0);
    col += vec3(rim * lit * params.z);
    // Vệt sáng đi theo con trỏ khi rê chuột lên kính
    float md = length(fragPos - mouse);
    float spot = exp(-(md * md) / (params.w * params.w + 1.0));
    col += vec3(0.14) * hover * spot;
    col += vec3(rim * hover * spot * 1.1);
    col += (hash(fragPos) - 0.5) / 255.0;
    finalColor = vec4(col, inside * fragColor.a);
}
)";

static const char* BLUR_FS = R"(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform vec2 dir;
out vec4 finalColor;
void main() {
    float w[5] = float[](0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216);
    vec3 c = texture(texture0, fragTexCoord).rgb * w[0];
    for (int i = 1; i < 5; i++) {
        c += texture(texture0, fragTexCoord + dir * float(i)).rgb * w[i];
        c += texture(texture0, fragTexCoord - dir * float(i)).rgb * w[i];
    }
    finalColor = vec4(c, 1.0);
}
)";

static Shader shUI = { 0 }, shBlur = { 0 };
static int locRect, locRadius, locMode, locTint, locParams, locRes, locTime, locBackdrop, locDir, locMouse, locHover;
static float gCurHover = 0.0f;

static RenderTexture2D rtScene = { 0 }, rtBlurA = { 0 }, rtBlurB = { 0 };
static const int BLUR_W = 320, BLUR_H = 180;
static float gScale = 1.0f;
static Camera2D sceneCam = { 0 };
static bool inFrame = false, blurValid = false;
static std::vector<Rectangle> glassRects;
static bool scissorOn = false;
static int scX = 0, scY = 0, scW = 0, scH = 0;
static unsigned gFrame = 0;
static int shotCount = 0;

struct SpringState { float x, v; unsigned frame; };
static std::unordered_map<unsigned, SpringState> springs;

void GlassInit() {
    shUI = LoadShaderFromMemory(UI_VS, UI_FS);
    locRect = GetShaderLocation(shUI, "rect");
    locRadius = GetShaderLocation(shUI, "radius");
    locMode = GetShaderLocation(shUI, "mode");
    locTint = GetShaderLocation(shUI, "tint");
    locParams = GetShaderLocation(shUI, "params");
    locRes = GetShaderLocation(shUI, "res");
    locTime = GetShaderLocation(shUI, "time");
    locBackdrop = GetShaderLocation(shUI, "backdrop");
    locMouse = GetShaderLocation(shUI, "mouse");
    locHover = GetShaderLocation(shUI, "hover");

    shBlur = LoadShaderFromMemory(nullptr, BLUR_FS);
    locDir = GetShaderLocation(shBlur, "dir");

    rtBlurA = LoadRenderTexture(BLUR_W, BLUR_H);
    rtBlurB = LoadRenderTexture(BLUR_W, BLUR_H);
    SetTextureFilter(rtBlurA.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(rtBlurB.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(rtBlurA.texture, TEXTURE_WRAP_CLAMP);
    SetTextureWrap(rtBlurB.texture, TEXTURE_WRAP_CLAMP);
}

void GlassShutdown() {
    UnloadShader(shUI);
    UnloadShader(shBlur);
    if (rtScene.id) UnloadRenderTexture(rtScene);
    UnloadRenderTexture(rtBlurA);
    UnloadRenderTexture(rtBlurB);
}

float GlassRenderScale() { return gScale; }

// ---------------------------------------------------------------------
// Khung hình
// ---------------------------------------------------------------------
void GlassBeginFrame(float screenZoom) {
    float s = screenZoom;
    if (s < 1.0f) s = 1.0f;
    if (s > 3.0f) s = 3.0f;
    int w = (int)ceilf(SCREEN_WIDTH * s);
    int h = (int)ceilf(SCREEN_HEIGHT * s);
    if (rtScene.id == 0 || rtScene.texture.width != w || rtScene.texture.height != h) {
        if (rtScene.id) UnloadRenderTexture(rtScene);
        rtScene = LoadRenderTexture(w, h);
        GenTextureMipmaps(&rtScene.texture);
        SetTextureFilter(rtScene.texture, TEXTURE_FILTER_TRILINEAR);
        SetTextureWrap(rtScene.texture, TEXTURE_WRAP_CLAMP);
    }
    gScale = (float)w / (float)SCREEN_WIDTH;
    sceneCam = { { 0.0f, 0.0f }, { 0.0f, 0.0f }, 0.0f, gScale };

    BeginTextureMode(rtScene);
    ClearBackground(BLACK);
    BeginMode2D(sceneCam);
    inFrame = true;
    blurValid = false;
    glassRects.clear();
    gFrame++;
}

void GlassEndFrame(Rectangle dest) {
    if (scissorOn) { EndScissorMode(); scissorOn = false; }
    EndMode2D();
    EndTextureMode();
    inFrame = false;

    if (gGlassShotPath && ++shotCount >= gGlassShotFrames) {
        shotCount = 0;
        Image img = LoadImageFromTexture(rtScene.texture);
        ImageFlipVertical(&img);
        ExportImage(img, gGlassShotPath);
        UnloadImage(img);
        BeginDrawing();
        EndDrawing();
        throw GlassShotDone{};
    }

    if (dest.width < (float)rtScene.texture.width - 1.0f) GenTextureMipmaps(&rtScene.texture);
    BeginDrawing();
    ClearBackground(BLACK);
    DrawTexturePro(rtScene.texture, { 0.0f, 0.0f, (float)rtScene.texture.width, -(float)rtScene.texture.height },
                   dest, { 0.0f, 0.0f }, 0.0f, WHITE);
    EndDrawing();
}

// Làm mờ những gì đã vẽ tới lúc này -> nền cho tấm kính
static void RebuildBlur() {
    rlDrawRenderBatchActive();
    bool sc = scissorOn;
    if (sc) EndScissorMode();
    EndMode2D();
    EndTextureMode();

    GenTextureMipmaps(&rtScene.texture);
    BeginTextureMode(rtBlurA);
    ClearBackground(BLACK);
    DrawTexturePro(rtScene.texture, { 0.0f, 0.0f, (float)rtScene.texture.width, -(float)rtScene.texture.height },
                   { 0.0f, 0.0f, (float)BLUR_W, (float)BLUR_H }, { 0.0f, 0.0f }, 0.0f, WHITE);
    EndTextureMode();

    Rectangle src = { 0.0f, 0.0f, (float)BLUR_W, -(float)BLUR_H };
    Rectangle dst = { 0.0f, 0.0f, (float)BLUR_W, (float)BLUR_H };
    for (int it = 0; it < 2; it++) {
        float dh[2] = { 1.8f / BLUR_W, 0.0f };
        float dv[2] = { 0.0f, 1.8f / BLUR_H };
        BeginTextureMode(rtBlurB);
        BeginShaderMode(shBlur);
        SetShaderValue(shBlur, locDir, dh, SHADER_UNIFORM_VEC2);
        DrawTexturePro(rtBlurA.texture, src, dst, { 0.0f, 0.0f }, 0.0f, WHITE);
        EndShaderMode();
        EndTextureMode();
        BeginTextureMode(rtBlurA);
        BeginShaderMode(shBlur);
        SetShaderValue(shBlur, locDir, dv, SHADER_UNIFORM_VEC2);
        DrawTexturePro(rtBlurB.texture, src, dst, { 0.0f, 0.0f }, 0.0f, WHITE);
        EndShaderMode();
        EndTextureMode();
    }

    BeginTextureMode(rtScene);
    BeginMode2D(sceneCam);
    if (sc) BeginScissorMode((int)(scX * gScale), (int)(scY * gScale), (int)(scW * gScale), (int)(scH * gScale));
}

static void EnsureBackdrop(Rectangle r) {
    if (!inFrame) return;
    bool need = !blurValid;
    if (!need && r.width * r.height > 28000.0f) {
        for (const Rectangle& g : glassRects) {
            if (CheckCollisionRecs(g, r)) { need = true; break; }
        }
    }
    if (need) {
        RebuildBlur();
        blurValid = true;
    }
    glassRects.push_back(r);
}

static void UIDraw(int mode, Rectangle quad, Rectangle r, float radius, Color tint, Vector4 params,
                   Color vcol, const Texture2D* img = nullptr) {
    BeginShaderMode(shUI);
    float rc[4] = { r.x, r.y, r.width, r.height };
    float tn[4] = { tint.r / 255.0f, tint.g / 255.0f, tint.b / 255.0f, tint.a / 255.0f };
    float pr[4] = { params.x, params.y, params.z, params.w };
    float rs[2] = { (float)SCREEN_WIDTH, (float)SCREEN_HEIGHT };
    float tm = (float)GetTime();
    SetShaderValue(shUI, locRect, rc, SHADER_UNIFORM_VEC4);
    SetShaderValue(shUI, locRadius, &radius, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shUI, locMode, &mode, SHADER_UNIFORM_INT);
    SetShaderValue(shUI, locTint, tn, SHADER_UNIFORM_VEC4);
    SetShaderValue(shUI, locParams, pr, SHADER_UNIFORM_VEC4);
    SetShaderValue(shUI, locRes, rs, SHADER_UNIFORM_VEC2);
    SetShaderValue(shUI, locTime, &tm, SHADER_UNIFORM_FLOAT);
    if (mode == 0) {
        Vector2 mp = GetGameMousePosition();
        float mv[2] = { mp.x, mp.y };
        SetShaderValue(shUI, locMouse, mv, SHADER_UNIFORM_VEC2);
        SetShaderValue(shUI, locHover, &gCurHover, SHADER_UNIFORM_FLOAT);
    }
    if (mode == 0) SetShaderValueTexture(shUI, locBackdrop, rtBlurA.texture);
    if (img) {
        DrawTexturePro(*img, { 0.0f, 0.0f, (float)img->width, (float)img->height }, quad, { 0.0f, 0.0f }, 0.0f, vcol);
    } else {
        DrawRectangleRec(quad, vcol);
    }
    EndShaderMode();
}

// ---------------------------------------------------------------------
// Hình vẽ cơ bản
// ---------------------------------------------------------------------
void DrawWallpaper() {
    Rectangle full = { 0.0f, 0.0f, (float)SCREEN_WIDTH, (float)SCREEN_HEIGHT };
    UIDraw(5, full, full, 0.0f, WHITE, { 0, 0, 0, 0 }, WHITE);
}

void GlassShadow(Rectangle r, float radius, float blur, float alpha, float offsetY) {
    if (alpha <= 0.0f) return;
    Rectangle s = { r.x, r.y + offsetY, r.width, r.height };
    Rectangle q = { s.x - blur * 2.0f, s.y - blur * 2.0f, s.width + blur * 4.0f, s.height + blur * 4.0f };
    unsigned char a = (unsigned char)(fminf(alpha, 1.0f) * 255.0f);
    UIDraw(1, q, s, radius, Color{ 0, 0, 0, a }, { 0, 0, 0, blur }, WHITE);
}

void GlassStroke(Rectangle r, float radius, float thick, Color c) {
    UIDraw(2, r, r, radius, c, { 0, 0, thick, 0 }, WHITE);
}

void GlassFill(Rectangle r, float radius, Color c) {
    UIDraw(3, r, r, radius, c, { 0, 0, 0, 0 }, WHITE);
}

void DrawImageRounded(Texture2D tex, Rectangle dst, float radius, Color tint) {
    if (tex.id == 0) { GlassFill(dst, radius, Color{ 0, 0, 0, 80 }); return; }
    UIDraw(4, dst, dst, radius, WHITE, { 0, 0, 0, 0 }, tint, &tex);
}

static void PanelImpl(Rectangle r, float radius, Color tint, float alpha, Rectangle hoverRect) {
    if (alpha <= 0.0f) return;
    EnsureBackdrop(r);
    bool inside = inFrame && CheckCollisionPointRec(GetGameMousePosition(), hoverRect);
    float hv = GlassSpring(GlassRectId(hoverRect, 31), inside ? 1.0f : 0.0f, 220.0f, 24.0f);
    if (fminf(hoverRect.width, hoverRect.height) > 150.0f) hv *= 0.35f;
    gCurHover = fmaxf(hv, 0.0f);
    float m = fminf(r.width, r.height);
    float big = (m > 120.0f) ? 1.0f : 0.0f;
    GlassShadow(r, radius, 8.0f + 10.0f * big, (0.20f + 0.12f * big) * alpha, 3.0f + 4.0f * big);
    float bezel = fminf(20.0f, m * 0.38f);
    float refr = fminf(18.0f, bezel * 0.95f);
    unsigned char va = (unsigned char)(fminf(alpha, 1.0f) * 255.0f);
    float spotR = fminf(fmaxf(m * 0.9f, 40.0f), 140.0f);
    UIDraw(0, r, r, radius, tint, { refr, bezel, 0.55f, spotR }, Color{ 255, 255, 255, va });
    gCurHover = 0.0f;
}

void GlassPanelTint(Rectangle r, float radius, Color tint, float alpha) {
    PanelImpl(r, radius, tint, alpha, r);
}

static Color ToneTint(GlassTone tone) {
    switch (tone) {
    case GLASS_LIGHT:   return Color{ 70, 66, 100, 60 };
    case GLASS_DARK:    return Color{ 10, 10, 24, 125 };
    case GLASS_ACCENT:  return Color{ 10, 122, 255, 165 };
    case GLASS_DANGER:  return Color{ 240, 60, 52, 165 };
    case GLASS_SUCCESS: return Color{ 40, 185, 85, 165 };
    case GLASS_GOLD:    return Color{ 230, 160, 20, 190 };
    default:            return Color{ 22, 18, 38, 88 };
    }
}

void GlassPanel(Rectangle r, float radius, GlassTone tone, float alpha) {
    GlassPanelTint(r, radius, ToneTint(tone), alpha);
}

unsigned GlassRectId(Rectangle r, unsigned salt) {
    unsigned h = 2166136261u ^ salt;
    int v[4] = { (int)r.x, (int)r.y, (int)r.width, (int)r.height };
    for (int i = 0; i < 4; i++) { h ^= (unsigned)v[i]; h *= 16777619u; }
    return h;
}

float GlassSpring(unsigned id, float target, float stiffness, float damping) {
    auto it = springs.find(id);
    if (it == springs.end()) {
        springs[id] = { target, 0.0f, gFrame };
        return target;
    }
    SpringState& s = it->second;
    if (s.frame != gFrame) {
        float dt = GetFrameTime();
        if (dt > 1.0f / 30.0f) dt = 1.0f / 30.0f;
        if (dt <= 0.0f) dt = 1.0f / 60.0f;
        // 2 bước nhỏ cho ổn định
        for (int k = 0; k < 2; k++) {
            float h = dt * 0.5f;
            float a = -stiffness * (s.x - target) - damping * s.v;
            s.v += a * h;
            s.x += s.v * h;
        }
        s.frame = gFrame;
    }
    return s.x;
}

static Rectangle ScaleRect(Rectangle r, float s) {
    float w = r.width * s, h = r.height * s;
    return { r.x + (r.width - w) * 0.5f, r.y + (r.height - h) * 0.5f, w, h };
}

void GlassButton(Rectangle r, const char* label, int fontSize, bool hovered, GlassTone tone, Color textColor) {
    unsigned id = GlassRectId(r, 77);
    bool down = hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    float s = GlassSpring(id, hovered ? (down ? 0.96f : 1.045f) : 1.0f);
    Rectangle q = ScaleRect(r, s);
    GlassTone t = tone;
    if (hovered && tone == GLASS_CLEAR) t = GLASS_LIGHT;
    float rad = (q.height <= 64.0f) ? q.height * 0.5f : 18.0f;
    PanelImpl(q, rad, ToneTint(t), 1.0f, r);
    if (label && label[0]) {
        int fs = fontSize;
        while (fs > 7 && MeasureText(label, fs) > (int)q.width - 22) --fs;
        DrawText(label, (int)(q.x + (q.width - MeasureText(label, fs)) / 2.0f), (int)(q.y + (q.height - fs) / 2.0f), fs, textColor);
    }
}

void DrawStone(Rectangle cell, int who, float alpha, float scale) {
    if (who == 0) return;
    Rectangle q = ScaleRect(cell, scale);
    Color c = (who == 1) ? Color{ 255, 92, 128, 255 } : Color{ 80, 200, 255, 255 };
    c.a = (unsigned char)(fminf(fmaxf(alpha, 0.0f), 1.0f) * 255.0f);
    UIDraw(who == 1 ? 6 : 7, q, q, 0.0f, c, { 0, 0, 0, 0 }, WHITE);
}

// ---------------------------------------------------------------------
// Ánh xạ màu kiểu cũ (gỗ/nâu) sang kính
// ---------------------------------------------------------------------
static void ToHSV(Color c, float& h, float& s, float& v) {
    float r = c.r / 255.0f, g = c.g / 255.0f, b = c.b / 255.0f;
    float mx = fmaxf(r, fmaxf(g, b)), mn = fminf(r, fminf(g, b));
    v = mx;
    float d = mx - mn;
    s = (mx > 0.0f) ? d / mx : 0.0f;
    if (d <= 0.00001f) { h = 0.0f; return; }
    if (mx == r) h = 60.0f * fmodf((g - b) / d, 6.0f);
    else if (mx == g) h = 60.0f * ((b - r) / d + 2.0f);
    else h = 60.0f * ((r - g) / d + 4.0f);
    if (h < 0.0f) h += 360.0f;
}

static bool SameRGB(Color a, Color b) { return a.r == b.r && a.g == b.g && a.b == b.b; }

// Màu chữ: trắng; chữ phụ trắng hơi trong
static Color InkFor(Color c) {
    if (c.r >= 236 && c.g >= 236 && c.b >= 236) {
        if (c.a < 230) return Color{ 255, 255, 255, 215 };      // chữ phụ
        return Color{ 255, 255, 255, c.a };                     // chữ chính
    }
    return c;
}

Color GlassTextColor(Color c) {
    if (SameRGB(c, GOLD)) return Color{ 255, 205, 120, c.a };
    if (c.r == 255 && c.g == 185 && c.b == 60) return Color{ 255, 205, 120, c.a };
    if (c.r >= 236 && c.g >= 236 && c.b >= 236) return InkFor(c);
    if (SameRGB(c, SKYBLUE)) return Color{ 100, 210, 255, c.a };
    if (SameRGB(c, GREEN)) return Color{ 48, 209, 88, c.a };
    if (SameRGB(c, RED)) return Color{ 255, 69, 58, c.a };
    if (SameRGB(c, ORANGE)) return Color{ 255, 159, 10, c.a };
    if (SameRGB(c, LIGHTGRAY)) return Color{ 235, 235, 245, (unsigned char)(c.a * 0.65f) };
    float lum = (0.299f * c.r + 0.587f * c.g + 0.114f * c.b) / 255.0f;
    if (lum < 0.42f) return Color{ 255, 255, 255, c.a };
    return c;
}

static Color MapPanelTint(Color c) {
    float h, s, v;
    ToHSV(c, h, s, v);
    if (v < 0.17f) return Color{ 10, 10, 24, 125 };                 // khung tối bên trong
    if (s < 0.25f || v < 0.45f) return Color{ 22, 18, 38, 88 }; // nâu / tối -> kính trong
    if (h >= 15.0f && h < 50.0f) return Color{ 10, 120, 240, 195 };  // cam (hover cũ) -> xanh nhấn
    if (h < 15.0f || h >= 330.0f) {
        if (v > 0.78f) return Color{ 235, 60, 50, 195 };          // đỏ đậm -> nút nguy hiểm
        return Color{ 70, 66, 100, 60 };                           // đỏ nâu (hover nút quay lại)
    }
    if (h >= 80.0f && h < 170.0f) return Color{ 40, 180, 80, 190 };
    if (h >= 170.0f && h < 260.0f) return Color{ 10, 120, 240, 195 };
    return Color{ c.r, c.g, c.b, 180 };
}

static Color MapSolid(Color c) {
    if (SameRGB(c, GREEN)) return Color{ 48, 209, 88, c.a };
    if (SameRGB(c, ORANGE)) return Color{ 255, 159, 10, c.a };
    if (SameRGB(c, RED)) return Color{ 255, 69, 58, c.a };
    if (SameRGB(c, GOLD)) return Color{ 255, 255, 255, c.a };
    if (c.r == 255 && c.g == 185 && c.b == 60) return Color{ 255, 255, 255, c.a };
    float h, s, v;
    ToHSV(c, h, s, v);
    if (v < 0.45f || s < 0.2f) return Color{ 255, 255, 255, 40 };
    return c;
}

static float RadiusFromRoundness(Rectangle r, float roundness) {
    float m = fminf(r.width, r.height);
    if (r.height <= 52.0f) return r.height * 0.5f;          // nút -> hình viên thuốc
    float rad = roundness * m * 0.5f * 1.8f;
    if (rad < 12.0f) rad = 12.0f;
    if (rad > m * 0.5f) rad = m * 0.5f;
    return rad;
}

static float HoverScale(Rectangle r) {
    if (!inFrame || r.height > 64.0f || r.width > 360.0f) return 1.0f;
    bool hovered = CheckCollisionPointRec(GetGameMousePosition(), r);
    bool down = hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    return GlassSpring(GlassRectId(r, 11), hovered ? (down ? 0.965f : 1.04f) : 1.0f);
}

void GlassHookRounded(Rectangle r, float roundness, int segments, Color c) {
    (void)segments;
    float h, s, v;
    ToHSV(c, h, s, v);
    float rad = RadiusFromRoundness(r, roundness);
    if (c.a < 235 && v < 0.08f) {                               // khung bóng đổ kiểu cũ
        GlassShadow(r, rad, 14.0f, (c.a / 255.0f) * 0.55f, 2.0f);
        return;
    }
    if (r.height < 14.0f || r.width < 14.0f) {                  // thanh nhỏ (tiến trình...)
        GlassFill(r, fminf(r.width, r.height) * 0.5f, MapSolid(c));
        return;
    }
    float sc = HoverScale(r);
    Rectangle q = ScaleRect(r, sc);
    PanelImpl(q, rad * sc, MapPanelTint(c), c.a / 255.0f, r);
}

void GlassHookRoundedLines(Rectangle r, float roundness, int segments, float thick, Color c) {
    (void)segments;
    float h, s, v;
    ToHSV(c, h, s, v);
    if (r.height < 14.0f || r.width < 14.0f) return;
    Color out;
    if (v > 0.8f && s < 0.12f) out = Color{ 255, 255, 255, 50 };          // viền trắng -> rất mảnh
    else if (v > 0.8f && s > 0.5f) out = GlassTextColor(c);                // vàng/xanh: viền chọn
    else return;                                                           // viền nâu: kính đã có viền sáng
    float sc = HoverScale(r);
    Rectangle q = ScaleRect(r, sc);
    GlassStroke(q, RadiusFromRoundness(r, roundness) * sc, fmaxf(1.2f, thick * 0.8f), out);
}

void GlassBeginScissor(int x, int y, int w, int h) {
    scX = x; scY = y; scW = w; scH = h;
    rlDrawRenderBatchActive();
    BeginScissorMode((int)(x * gScale), (int)(y * gScale), (int)(w * gScale), (int)(h * gScale));
    scissorOn = true;
}

void GlassEndScissor() {
    EndScissorMode();
    scissorOn = false;
}

// ---------------------------------------------------------------------
// Tiện ích giao diện: chữ, ô chọn trượt, công tắc, thanh cuộn, hiệu ứng hiện
// ---------------------------------------------------------------------
int UIFit(const char* text, int size, int minSize, float maxW) {
    int fs = size;
    while (fs > minSize && MeasureText(text, fs) > (int)maxW) --fs;
    return fs;
}

void UIText(const char* text, float x, float y, int size, Color c, int align, float maxW) {
    // Tiêu đề lớn màu mật ong
    if (size >= 22 && c.r >= 236 && c.g >= 236 && c.b >= 236) c = Color{ 255, 205, 120, c.a };
    int fs = (maxW > 0.0f) ? UIFit(text, size, 7, maxW) : size;
    float w = (float)MeasureText(text, fs);
    float dx = (align == 1) ? -w * 0.5f : (align == 2 ? -w : 0.0f);
    float dy = (float)(size - fs) * 0.5f;
    if (size >= 22) {
        // Viền tối mềm quanh tiêu đề để nổi trên ảnh nền sáng
        Color o = { 60, 30, 10, (unsigned char)(c.a * 0.55f) };
        const float d = 1.6f;
        const float offs[8][2] = { {-d,0},{d,0},{0,-d},{0,d},{-d,-d},{d,-d},{-d,d},{d,d} };
        for (auto& q : offs) DrawTextEx(fontPixel, text, { x + dx + q[0], y + dy + q[1] - fs * FONT_YOFF }, fs * FONT_SCALE, 1.0f, o);
    }
    DrawText(text, (int)(x + dx), (int)(y + dy), fs, c);
}

void GlassSelection(unsigned group, Rectangle target, float radius, bool visible) {
    const float k = 340.0f, d = 30.0f;
    float x = GlassSpring(group * 8u + 1u, target.x, k, d);
    float y = GlassSpring(group * 8u + 2u, target.y, k, d);
    float w = GlassSpring(group * 8u + 3u, target.width, k, d);
    float h = GlassSpring(group * 8u + 4u, target.height, k, d);
    float a = GlassSpring(group * 8u + 5u, visible ? 1.0f : 0.0f, 200.0f, 24.0f);
    if (a < 0.02f) return;
    a = fminf(a, 1.0f);
    Rectangle r = { x - 3.0f, y - 3.0f, w + 6.0f, h + 6.0f };
    float rad = fminf(radius + 3.0f, r.height * 0.5f);
    GlassFill(r, rad, Color{ 255, 255, 255, (unsigned char)(26 * a) });
    GlassStroke(r, rad, 2.0f, Color{ 255, 255, 255, (unsigned char)(200 * a) });
}

bool UISwitch(Rectangle r, bool on, unsigned id) {
    float t = GlassSpring(id, on ? 1.0f : 0.0f, 300.0f, 26.0f);
    Color off = { 255, 255, 255, 46 };
    Color onc = UI_GREEN;
    Color fill = { (unsigned char)(off.r + (onc.r - off.r) * t), (unsigned char)(off.g + (onc.g - off.g) * t),
                   (unsigned char)(off.b + (onc.b - off.b) * t), (unsigned char)(off.a + (230 - off.a) * t) };
    GlassFill(r, r.height * 0.5f, fill);
    GlassStroke(r, r.height * 0.5f, 1.0f, Color{ 255, 255, 255, 70 });
    float kr = r.height * 0.5f - 3.0f;
    float kx = r.x + 3.0f + kr + (r.width - 6.0f - kr * 2.0f) * t;
    DrawCircleV({ kx, r.y + r.height * 0.5f + 1.5f }, kr, Color{ 0, 0, 0, 50 });
    DrawCircleV({ kx, r.y + r.height * 0.5f }, kr, WHITE);
    return on;
}

float UIPopScale(double t0) {
    float t = (float)((GetTime() - t0) / 0.32);
    if (t >= 1.0f) return 1.0f;
    if (t < 0.0f) t = 0.0f;
    const float c1 = 1.70158f, c3 = c1 + 1.0f;
    float e = 1.0f + c3 * powf(t - 1.0f, 3.0f) + c1 * powf(t - 1.0f, 2.0f);
    return 0.9f + 0.1f * e;
}

Rectangle UIScaleRect(Rectangle r, float s) { return ScaleRect(r, s); }

struct ScrollState { float off, target; bool drag; float grabY, grabOff; };
static std::unordered_map<unsigned, ScrollState> scrolls;

float GlassScrollBegin(unsigned id, Rectangle view, float contentH) {
    ScrollState& s = scrolls[id];
    float maxOff = fmaxf(0.0f, contentH - view.height);
    Vector2 m = GetGameMousePosition();
    if (CheckCollisionPointRec(m, view)) {
        float wv = GetMouseWheelMove();
        if (wv != 0.0f) s.target -= wv * 52.0f;
    }
    if (maxOff > 0.0f) {
        Rectangle track = { view.x + view.width - 10.0f, view.y + 8.0f, 6.0f, view.height - 16.0f };
        float th = fmaxf(32.0f, track.height * view.height / contentH);
        Rectangle hit = { track.x - 8.0f, track.y, track.width + 14.0f, track.height };
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m, hit)) {
            float ty = track.y + (track.height - th) * (s.target / maxOff);
            if (m.y < ty || m.y > ty + th) {
                s.target = ((m.y - track.y - th * 0.5f) / fmaxf(1.0f, track.height - th)) * maxOff;
            }
            s.drag = true;
            s.grabY = m.y;
            s.grabOff = fminf(fmaxf(s.target, 0.0f), maxOff);
        }
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) s.drag = false;
        if (s.drag) s.target = s.grabOff + (m.y - s.grabY) * maxOff / fmaxf(1.0f, track.height - th);
    } else {
        s.drag = false;
    }
    s.target = fminf(fmaxf(s.target, 0.0f), maxOff);
    float dt = GetFrameTime();
    s.off += (s.target - s.off) * (1.0f - expf(-dt * 16.0f));
    if (fabsf(s.target - s.off) < 0.3f) s.off = s.target;
    GlassBeginScissor((int)view.x, (int)view.y, (int)view.width, (int)view.height);
    return s.off;
}

bool GlassScrollDragging(unsigned id) {
    auto it = scrolls.find(id);
    return it != scrolls.end() && it->second.drag;
}

void GlassScrollTo(unsigned id, float off) {
    scrolls[id].target = off;
}

void GlassScrollEnd(unsigned id, Rectangle view, float contentH) {
    GlassEndScissor();
    ScrollState& s = scrolls[id];
    float maxOff = fmaxf(0.0f, contentH - view.height);
    if (maxOff <= 0.0f) return;
    Vector2 m = GetGameMousePosition();
    Rectangle track = { view.x + view.width - 10.0f, view.y + 8.0f, 6.0f, view.height - 16.0f };
    float th = fmaxf(32.0f, track.height * view.height / contentH);
    float ty = track.y + (track.height - th) * (s.off / maxOff);
    bool hot = s.drag || CheckCollisionPointRec(m, { track.x - 8.0f, track.y, track.width + 14.0f, track.height });
    float w = GlassSpring(id * 3u + 7u, hot ? 8.0f : 5.0f, 300.0f, 26.0f);
    Rectangle tr = { track.x + track.width - w, track.y, w, track.height };
    GlassFill(tr, w * 0.5f, Color{ 255, 255, 255, 30 });
    GlassFill({ tr.x, ty, w, th }, w * 0.5f, Color{ 255, 255, 255, (unsigned char)(hot ? 230 : 160) });
}
