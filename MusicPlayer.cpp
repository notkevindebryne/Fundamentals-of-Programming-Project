#include "MusicPlayer.h"
#include "View.h"

// =====================================================================
// MUSIC PLAYER - Cửa sổ nghe nhạc cổ điển (Retro Music Player)
// =====================================================================

struct Song {
    const char* title;
    const char* artist;
    const char* musicPath;
    const char* coverPath;
};

static const int SONG_COUNT = 5;

static Song songs[SONG_COUNT] = {
    {"Chuyển Kênh", "Ngọt", "assets/song1.mp3", "assets/cover1.png"},
    {"Đá Tan",      "Ngọt", "assets/song2.mp3", "assets/cover2.png"},
    {"Lần Cuối",    "Ngọt", "assets/song3.mp3", "assets/cover3.png"},
    {"Thấy Chưa",   "Ngọt", "assets/song4.mp3", "assets/cover4.png"},
    {"Mất Tích",    "Ngọt", "assets/song5.mp3", "assets/cover5.png"}
};

// Kích thước và tọa độ cửa sổ nhạc (vừa vặn màn hình 960x540)
static const int PW = 480, PH = 490;
static const int PX = (SCREEN_WIDTH - PW) / 2;
static const int PY = (SCREEN_HEIGHT - PH) / 2;

static const int TITLE_H = 38;
static const int PAD_L = 25;
static const int CONTENT_W = 430; // Căn đều 2 bên, không cần thanh cuộn
static const int FRAME_B = 14;
static const int ART_Y = 48, ART_H = 170;
static const int INFO_Y = 226, INFO_H = 50;
static const int LIST_Y = 284, LIST_H = 185;
static const int ROW_H = 31;

static const int MP_FONT = 14;
static const float MP_SPACING = 1.0f;

static const Color COL_TEXT_DARK  = { 70, 30, 22, 255 };
static const Color COL_TEXT_MID   = { 110, 56, 40, 255 };
static const Color COL_TEXT_LIGHT = { 255, 236, 205, 255 };
static const Color COL_ROW_NOW    = { 232, 160, 86, 255 };
static const Color COL_ROW_HOVER  = { 240, 205, 150, 255 };
static const Color COL_BORDER     = { 92, 45, 38, 255 };

// Trạng thái phát nhạc
static int currentSong = 0;
static int playState = 0; // 0 = STOPPED, 1 = PLAYING, 2 = PAUSED
static bool playerOpen = false;
static bool justOpened = false;

static Music songMusic[SONG_COUNT];
static bool songLoaded[SONG_COUNT];
static Texture2D songCover[SONG_COUNT];
static bool coverLoaded[SONG_COUNT];

static Texture2D texMpTitle, texMpPlay, texMpPlayHover, texMpClose, texMpTile, texMpFrame, texMpInfo;

static Rectangle Rc(int x, int y, int w, int h) {
    return { (float)x, (float)y, (float)w, (float)h };
}

static void DrawNineSlice(Texture2D tex, Rectangle dst, int l, int t, int r, int b) {
    float w = (float)tex.width, h = (float)tex.height;
    if (w <= 0 || h <= 0) return;
    float sx[4] = { 0.0f, (float)l, w - r, w };
    float sy[4] = { 0.0f, (float)t, h - b, h };
    float dx[4] = { dst.x, dst.x + l, dst.x + dst.width - r, dst.x + dst.width };
    float dy[4] = { dst.y, dst.y + t, dst.y + dst.height - b, dst.y + dst.height };
    for (int j = 0; j < 3; j++) {
        for (int i = 0; i < 3; i++) {
            Rectangle src = { sx[i], sy[j], sx[i + 1] - sx[i], sy[j + 1] - sy[j] };
            Rectangle out = { dx[i], dy[j], dx[i + 1] - dx[i], dy[j + 1] - dy[j] };
            if (src.width <= 0 || src.height <= 0 || out.width <= 0 || out.height <= 0) continue;
            DrawTexturePro(tex, src, out, { 0.0f, 0.0f }, 0.0f, WHITE);
        }
    }
}

static void DrawStretch(Texture2D tex, Rectangle dst) {
    if (tex.width <= 0 || tex.height <= 0) return;
    Rectangle src = { 0.0f, 0.0f, (float)tex.width, (float)tex.height };
    DrawTexturePro(tex, src, dst, { 0.0f, 0.0f }, 0.0f, WHITE);
}

static string FitText(const string& text, float maxW) {
    if (MeasureTextFx(fontPixel, text.c_str(), (float)MP_FONT, MP_SPACING).x <= maxW) return text;
    string s = text;
    while (s.size() > 1) {
        s.pop_back();
        string t = s + "..";
        if (MeasureTextFx(fontPixel, t.c_str(), (float)MP_FONT, MP_SPACING).x <= maxW) return t;
    }
    return s;
}

static void DrawMpText(const string& text, int x, int y, Color col) {
    DrawTextFx(fontPixel, text.c_str(), { (float)x, (float)y }, (float)MP_FONT, MP_SPACING, col);
}

static void PlaySong(int idx) {
    if (idx < 0 || idx >= SONG_COUNT) return;
    if (songLoaded[currentSong]) StopMusicStream(songMusic[currentSong]);
    currentSong = idx;
    if (songLoaded[currentSong]) {
        PlayMusicStream(songMusic[currentSong]);
        playState = 1;
    }
    else {
        playState = 0;
    }
}

static void StopPlayback();

void MusicTogglePlayback() {
    if (playState == 0) {
        PlaySong(currentSong);
    }
    else {
        StopPlayback();
    }
}

static void SelectSong(int idx) {
    if (idx < 0 || idx >= SONG_COUNT || idx == currentSong) return;

    bool wasPlaying = (playState == 1);
    if (playState != 0 && songLoaded[currentSong]) {
        StopMusicStream(songMusic[currentSong]);
    }
    currentSong = idx;
    playState = 0;
    if (wasPlaying) PlaySong(currentSong);
}

void MusicStep(int dir) {
    int next = currentSong + dir;
    if (next < 0) next = SONG_COUNT - 1;
    if (next >= SONG_COUNT) next = 0;
    PlaySong(next);
}

static void StopPlayback() {
    if (songLoaded[currentSong]) StopMusicStream(songMusic[currentSong]);
    playState = 0;
}

void LoadMusicPlayer() {
    texMpTitle = LoadTexture("assets/mp_titlebar.png");
    texMpPlay = LoadTexture("assets/nut_play_nhac_normal.png");
    texMpPlayHover = LoadTexture("assets/nut_play_nhac_hover.png");
    texMpClose = LoadTexture("assets/mp_btn_close.png");
    texMpTile  = LoadTexture("assets/mp_paper_tile.png");
    texMpFrame = LoadTexture("assets/mp_frame.png");
    texMpInfo  = LoadTexture("assets/mp_infobox.png");

    for (int i = 0; i < SONG_COUNT; i++) {
        songLoaded[i] = false;
        coverLoaded[i] = false;

        if (FileExists(songs[i].coverPath)) {
            songCover[i] = LoadTexture(songs[i].coverPath);
            coverLoaded[i] = (songCover[i].id > 0);
        }

        if (IsAudioDeviceReady() && FileExists(songs[i].musicPath)) {
            songMusic[i] = LoadMusicStream(songs[i].musicPath);
            songLoaded[i] = (songMusic[i].frameCount > 0);
            if (songLoaded[i]) songMusic[i].looping = false;
        }
    }
}

void UnloadMusicPlayer() {
    for (int i = 0; i < SONG_COUNT; i++) {
        if (songLoaded[i]) {
            StopMusicStream(songMusic[i]);
            UnloadMusicStream(songMusic[i]);
        }
        if (coverLoaded[i]) {
            UnloadTexture(songCover[i]);
        }
        songLoaded[i] = false;
        coverLoaded[i] = false;
    }
    UnloadTexture(texMpTitle);
    UnloadTexture(texMpPlay);
    UnloadTexture(texMpPlayHover);
    UnloadTexture(texMpClose);
    UnloadTexture(texMpTile);
    UnloadTexture(texMpFrame);
    UnloadTexture(texMpInfo);
}

void OpenMusicPlayer() {
    playerOpen = true;
    justOpened = true;
}

void CloseMusicPlayer() {
    playerOpen = false;
}

bool IsMusicPlayerOpen() {
    return playerOpen;
}

void UpdateMusicPlayer() {
    if (IsAudioDeviceReady()) {
        SetMasterVolume(_sound ? 1.0f : 0.0f);
    }

    if (playState == 1 && songLoaded[currentSong]) {
        UpdateMusicStream(songMusic[currentSong]);
        if (!IsMusicStreamPlaying(songMusic[currentSong])) {
            MusicStep(1); // Tự động chuyển bài tiếp theo
        }
    }
}

// ---- Bố cục cửa sổ nhạc kiểu kính: bìa + điều khiển bên trái, danh sách cuộn bên phải ----
static Rectangle MpWin()      { return { 110.0f, 50.0f, 740.0f, 440.0f }; }
static Rectangle MpCover()    { Rectangle w = MpWin(); return { w.x + 32, w.y + 68, 240, 240 }; }
static Rectangle MpListView() { Rectangle w = MpWin(); return { w.x + 304, w.y + 70, w.width - 332, w.height - 98 }; }
static Rectangle MpClose()    { Rectangle w = MpWin(); return { w.x + w.width - 58, w.y + 16, 40, 40 }; }
static Rectangle MpCtrl(int k) { Rectangle c = MpCover(); return { c.x + 6 + k * 84.0f, c.y + c.height + 48, 70, 44 }; } // 0 lùi, 1 phát, 2 tới
static const float MP_ROW_H = 64.0f;
static const unsigned MP_SCROLL_ID = 0x5C011u;
static float gMpListOff = 0.0f;

static Rectangle MpRow(int i) {
    Rectangle v = MpListView();
    return { v.x + 10, v.y + 10 + i * MP_ROW_H - gMpListOff, v.width - 34, MP_ROW_H - 8 };
}

void HandleMusicPlayerInput() {
    if (!playerOpen) return;

    Vector2 m = GetGameMousePosition();
    bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool down = IsMouseButtonDown(MOUSE_BUTTON_LEFT);

    if (justOpened) {
        if (!down) justOpened = false;
        return;
    }
    if (IsKeyPressed(KEY_SPACE)) MusicTogglePlayback();
    if (IsKeyPressed(KEY_RIGHT)) MusicStep(1);
    if (IsKeyPressed(KEY_LEFT)) MusicStep(-1);
    if (!clicked) return;

    if (CheckCollisionPointRec(m, MpClose()) || !CheckCollisionPointRec(m, MpWin())) {
        playerOpen = false;
        return;
    }
    if (CheckCollisionPointRec(m, MpCtrl(0))) { MusicStep(-1); return; }
    if (CheckCollisionPointRec(m, MpCtrl(1))) { MusicTogglePlayback(); return; }
    if (CheckCollisionPointRec(m, MpCtrl(2))) { MusicStep(1); return; }

    Rectangle v = MpListView();
    if (!CheckCollisionPointRec(m, v) || m.x > v.x + v.width - 22) return; // vùng thanh cuộn
    for (int i = 0; i < SONG_COUNT; i++) {
        if (CheckCollisionPointRec(m, MpRow(i))) {
            if (i == currentSong) MusicTogglePlayback();
            else { SelectSong(i); if (playState == 0) PlaySong(i); }
            return;
        }
    }
}

void DrawMusicPlayer() {
    if (!playerOpen) return;
    Vector2 mouse = GetGameMousePosition();
    static double openedAt = 0.0;
    if (justOpened) openedAt = GetTime();

    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(Color{ 5, 6, 20, 255 }, 0.32f));

    Rectangle win = MpWin();
    GlassPanel(UIScaleRect(win, UIPopScale(openedAt)), 34.0f, GLASS_CLEAR);
    UIText(Loc("Âm nhạc", "Music"), win.x + 30, win.y + 22, 24, WHITE);

    Rectangle btnClose = MpClose();
    bool hClose = CheckCollisionPointRec(mouse, btnClose);
    GlassButton(btnClose, "", 10, hClose, hClose ? GLASS_DANGER : GLASS_CLEAR);
    Vector2 cc = { btnClose.x + 20.0f, btnClose.y + 20.0f };
    DrawLineEx({ cc.x - 6, cc.y - 6 }, { cc.x + 6, cc.y + 6 }, 2.4f, WHITE);
    DrawLineEx({ cc.x + 6, cc.y - 6 }, { cc.x - 6, cc.y + 6 }, 2.4f, WHITE);

    // Ảnh bìa
    Rectangle cover = MpCover();
    if (coverLoaded[currentSong]) DrawImageRounded(songCover[currentSong], cover, 24.0f);
    else GlassFill(cover, 24.0f, Color{ 255, 255, 255, 30 });
    GlassStroke(cover, 24.0f, 1.0f, Color{ 255, 255, 255, 60 });

    // Tên bài, ca sĩ, thời gian, thanh tiến trình
    float tx = cover.x;
    UIText(songs[currentSong].title, tx, cover.y + cover.height + 6, 17, WHITE, 0, cover.width - 90);
    string timeStr = "";
    float prog = 0.0f;
    if (songLoaded[currentSong]) {
        int tp = (int)GetMusicTimePlayed(songMusic[currentSong]);
        int len = (int)GetMusicTimeLength(songMusic[currentSong]);
        if (tp > len) tp = len;
        if (len > 0) prog = (float)tp / (float)len;
        timeStr = TextFormat("%d:%02d / %d:%02d", tp / 60, tp % 60, len / 60, len % 60);
    }
    if (!timeStr.empty()) UIText(timeStr.c_str(), cover.x + cover.width, cover.y + cover.height + 9, 11, UI_TEXT2, 2);
    Rectangle track = { tx, cover.y + cover.height + 36, cover.width, 5 };
    GlassFill(track, 2.5f, Color{ 255, 255, 255, 45 });
    if (prog > 0.0f) GlassFill({ track.x, track.y, track.width * prog, track.height }, 2.5f, WHITE);

    // Nút lùi / phát / tới
    for (int k = 0; k < 3; k++) {
        Rectangle r = MpCtrl(k);
        bool h = CheckCollisionPointRec(mouse, r);
        GlassButton(r, "", 10, h, (k == 1) ? GLASS_ACCENT : GLASS_CLEAR);
        Vector2 c = { r.x + r.width * 0.5f, r.y + r.height * 0.5f };
        if (k == 1) {
            if (playState == 1) {
                DrawRectangleRec({ c.x - 7.0f, c.y - 8.0f, 5.0f, 16.0f }, WHITE);
                DrawRectangleRec({ c.x + 2.0f, c.y - 8.0f, 5.0f, 16.0f }, WHITE);
            } else {
                DrawTriangle({ c.x - 6.0f, c.y - 9.0f }, { c.x - 6.0f, c.y + 9.0f }, { c.x + 9.0f, c.y }, WHITE);
            }
        } else {
            float d = (k == 0) ? -1.0f : 1.0f;
            for (int j = 0; j < 2; j++) {
                float ox = c.x + d * (j * 8.0f - 4.0f);
                if (d > 0) DrawTriangle({ ox - 5, c.y - 7 }, { ox - 5, c.y + 7 }, { ox + 5, c.y }, WHITE);
                else DrawTriangle({ ox + 5, c.y - 7 }, { ox - 5, c.y }, { ox + 5, c.y + 7 }, WHITE);
            }
        }
    }

    // Danh sách bài hát có thanh cuộn
    Rectangle view = MpListView();
    GlassPanel(view, 24.0f, GLASS_DARK);
    float contentH = 20.0f + SONG_COUNT * MP_ROW_H;
    gMpListOff = GlassScrollBegin(MP_SCROLL_ID, view, contentH);
    int hot = -1;
    for (int i = 0; i < SONG_COUNT; i++) {
        Rectangle row = MpRow(i);
        bool hov = CheckCollisionPointRec(mouse, row) && CheckCollisionPointRec(mouse, view);
        if (hov) hot = i;
        if (i == currentSong) GlassFill(row, 16.0f, Color{ 10, 132, 255, 150 });
        Rectangle thumb = { row.x + 8, row.y + 6, row.height - 12, row.height - 12 };
        if (coverLoaded[i]) DrawImageRounded(songCover[i], thumb, 10.0f);
        else GlassFill(thumb, 10.0f, Color{ 255, 255, 255, 40 });
        UIText(songs[i].title, thumb.x + thumb.width + 14, row.y + 10, 16, WHITE, 0, row.width - thumb.width - 80);
        UIText(songs[i].artist, thumb.x + thumb.width + 14, row.y + 33, 11, (i == currentSong) ? Color{ 255, 255, 255, 210 } : UI_TEXT2);
        if (i == currentSong && playState == 1) {
            for (int k = 0; k < 3; k++) {
                float hgt = 5.0f + 10.0f * (0.5f + 0.5f * sinf((float)GetTime() * 8.0f + k * 1.7f));
                DrawRectangleRec({ row.x + row.width - 34.0f + k * 7.0f, row.y + row.height * 0.5f + 8.0f - hgt, 4.0f, hgt }, WHITE);
            }
        }
    }
    GlassSelection(0x5C012u, hot >= 0 ? MpRow(hot) : MpRow(currentSong), 16.0f, hot >= 0 && hot != currentSong);
    GlassScrollEnd(MP_SCROLL_ID, view, contentH);
    UIText(Loc("Space: phát / dừng  ·  ← →: đổi bài  ·  ESC: đóng", "Space: play / stop  ·  ← →: change song  ·  ESC: close"),
           win.x + win.width * 0.5f, win.y + win.height - 22, 10, UI_TEXT2, 1);
}