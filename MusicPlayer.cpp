#include "MusicPlayer.h"
#include "View.h"
#include "PixelFx.h"
#include "SoundEffect.h"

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
static const int TITLE_BUTTON_SIZE = 26;
static const int PAD_L = 25;
static const int CONTENT_W = 430; // Căn đều 2 bên, không cần thanh cuộn
static const int FRAME_B = 14;
static const int ART_Y = 48, ART_H = 170;
static const int INFO_Y = 226, INFO_H = 62;
static const int LIST_Y = 296, LIST_H = 185;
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
enum class Playback { Stopped, Playing, Muted };
static Playback playState = Playback::Stopped;
static bool playbackEnabled = true;
static bool playerOpen = false;
static bool justOpened = false;
static double songStartedAt = 0.0; // để tăng âm lượng dần (fade-in) khi đổi bài

static Music songMusic[SONG_COUNT];
static bool songLoaded[SONG_COUNT];
static Texture2D songCover[SONG_COUNT];
static bool coverLoaded[SONG_COUNT];

static Texture2D texMpTitle, texMpPlay, texMpPlayHover, texMpClose, texMpTile, texMpFrame, texMpInfo;

static Rectangle Rc(int x, int y, int w, int h) {
    return { (float)x, (float)y, (float)w, (float)h };
}

static Rectangle TitleButton(int indexFromRight) {
    return Rc(PX + PW - 8 - TITLE_BUTTON_SIZE - indexFromRight * (TITLE_BUTTON_SIZE + 4),
              PY + (TITLE_H - TITLE_BUTTON_SIZE) / 2, TITLE_BUTTON_SIZE, TITLE_BUTTON_SIZE);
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

static void DrawCover(Texture2D tex, Rectangle frame) {
    if (tex.width <= 0 || tex.height <= 0) return;
    const float scaleX = frame.width / tex.width;
    const float scaleY = frame.height / tex.height;
    const float scale = scaleX < scaleY ? scaleX : scaleY;
    const float width = tex.width * scale;
    const float height = tex.height * scale;
    Rectangle dst = { frame.x + (frame.width - width) / 2, frame.y + (frame.height - height) / 2, width, height };
    Rectangle src = { 0, 0, (float)tex.width, (float)tex.height };
    DrawTexturePro(tex, src, dst, { 0.0f, 0.0f }, 0.0f, WHITE);
}

static string FitText(const string& text, float maxW) {
    if (MeasureTextFx(fontPixel, text.c_str(), (float)MP_FONT, MP_SPACING).x <= maxW) return text;
    string s = text;
    while (s.size() > 1) {
        size_t end = s.size() - 1;
        while (end > 0 && (static_cast<unsigned char>(s[end]) & 0xC0) == 0x80) --end;
        s.resize(end);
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
        SetMusicVolume(songMusic[currentSong], 0.0f);
        PlayMusicStream(songMusic[currentSong]);
        songStartedAt = GetTime();
        playState = Playback::Playing;
    }
    else {
        playState = Playback::Stopped;
    }
}

static void StopPlayback();

void MusicTogglePlayback() {
    playbackEnabled = !playbackEnabled;
    if (!playbackEnabled) StopPlayback();
}

static void SelectSong(int idx) {
    if (idx < 0 || idx >= SONG_COUNT || idx == currentSong) return;

    StopPlayback();
    currentSong = idx;
}

void MusicStep(int dir) {
    for (int step = 1; step <= SONG_COUNT; ++step) {
        int next = (currentSong + (dir < 0 ? -step : step) + SONG_COUNT) % SONG_COUNT;
        if (songLoaded[next]) {
            PlaySong(next);
            return;
        }
    }
}

static void StopPlayback() {
    if (songLoaded[currentSong]) StopMusicStream(songMusic[currentSong]);
    playState = Playback::Stopped;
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

    if (!_sound) {
        if (playState == Playback::Playing) {
            PauseMusicStream(songMusic[currentSong]);
            playState = Playback::Muted;
        }
        return;
    }
    if (!playbackEnabled) return;
    if (playState == Playback::Muted) {
        ResumeMusicStream(songMusic[currentSong]);
        playState = Playback::Playing;
    }
    if (playState == Playback::Stopped) {
        if (songLoaded[currentSong]) PlaySong(currentSong);
        else MusicStep(1);
    }
    if (playState == Playback::Playing) {
        // Âm lượng nhạc riêng (cài đặt), tăng dần 0.8s đầu và giảm dần 1.2s cuối bài
        float vol = (float)gMusicVol / 100.0f;
        float in = (float)((GetTime() - songStartedAt) / 0.8);
        float left = GetMusicTimeLength(songMusic[currentSong]) - GetMusicTimePlayed(songMusic[currentSong]);
        float out = left / 1.2f;
        float k = in < out ? in : out;
        if (k < 1.0f) vol *= (k > 0.0f ? k : 0.0f);
        SetMusicVolume(songMusic[currentSong], vol);
        UpdateMusicStream(songMusic[currentSong]);
        if (!IsMusicStreamPlaying(songMusic[currentSong])) {
            MusicStep(1); // Tự động chuyển bài tiếp theo
        }
    }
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

    if (!clicked) return;

    // Nút Play/Pause và đóng, cùng kích thước và căn hàng
    Rectangle btnClose = TitleButton(0);
    Rectangle btnPlay = TitleButton(1);
    if (CheckCollisionPointRec(m, btnClose)) {
        playerOpen = false;
        return;
    }
    if (CheckCollisionPointRec(m, btnPlay)) {
        PlaySfxClick();
        MusicTogglePlayback();
        return;
    }

    // Click danh sách bài hát
    for (int i = 0; i < SONG_COUNT; i++) {
        Rectangle row = Rc(PX + PAD_L + FRAME_B + 2, PY + LIST_Y + FRAME_B + 4 + ROW_H * i, CONTENT_W - 2 * FRAME_B - 4, ROW_H - 2);
        if (CheckCollisionPointRec(m, row)) {
            SelectSong(i);
            return;
        }
    }
}

void DrawMusicPlayer() {
    if (!playerOpen) return;
    Vector2 mouse = GetGameMousePosition();

    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.45f));
    DrawRectangle(PX + 6, PY + 6, PW, PH, Fade(BLACK, 0.35f));

    Rectangle body = Rc(PX, PY + TITLE_H, PW, PH - TITLE_H);
    // Lát giấy nền và tự cắt ô cuối cho vừa khung. Không dùng BeginScissorMode
    // vì nó tính theo pixel màn hình thật, sai khi cửa sổ phóng to / toàn màn hình.
    if (texMpTile.width > 0 && texMpTile.height > 0) {
        for (int y = 0; y < (int)body.height; y += texMpTile.height) {
            for (int x = 0; x < (int)body.width; x += texMpTile.width) {
                float w = (float)texMpTile.width, h = (float)texMpTile.height;
                if (x + w > body.width) w = body.width - x;
                if (y + h > body.height) h = body.height - y;
                DrawTextureRec(texMpTile, { 0.0f, 0.0f, w, h }, { body.x + x, body.y + y }, WHITE);
            }
        }
    }
    else {
        DrawRectangleRec(body, RAYWHITE);
    }
    DrawRectangleLinesEx(body, 2.0f, COL_BORDER);

    // Tiêu đề & 2 nút
    DrawNineSlice(texMpTitle, Rc(PX, PY, PW, TITLE_H), 14, 0, 14, 0);
    DrawMpText(Loc("TRÌNH PHÁT NHẠC", "MUSIC PLAYER"), PX + 14, PY + (TITLE_H - MP_FONT) / 2, COL_TEXT_LIGHT);

    Rectangle btnClose = TitleButton(0);
    Rectangle btnPlay = TitleButton(1);
    Rectangle buttonSource = { 0.0f, 0.0f, (float)texMpPlay.width, (float)texMpPlay.height };
    bool isPlayHovered = CheckCollisionPointRec(mouse, btnPlay);
    bool isCloseHovered = CheckCollisionPointRec(mouse, btnClose);
    DrawTexturePro(isPlayHovered ? texMpPlayHover : texMpPlay, buttonSource, btnPlay, { 0.0f, 0.0f }, 0.0f, WHITE);
    if (_sound && playState == Playback::Playing) {
        DrawRectangle((int)btnPlay.x + 7, (int)btnPlay.y + 7, 12, 12, Color{ 225, 178, 115, 255 });
        DrawRectangle((int)btnPlay.x + 9, (int)btnPlay.y + 9, 8, 8, COL_TEXT_DARK);
    }
    DrawTexture(texMpClose, (int)btnClose.x, (int)btnClose.y, isCloseHovered ? Color{ 225, 200, 170, 255 } : WHITE);

    // Khung ảnh bìa
    DrawNineSlice(texMpFrame, Rc(PX + PAD_L, PY + ART_Y, CONTENT_W, ART_H), FRAME_B, FRAME_B, FRAME_B, FRAME_B);
    Rectangle cover = Rc(PX + PAD_L + FRAME_B, PY + ART_Y + FRAME_B, CONTENT_W - 2 * FRAME_B, ART_H - 2 * FRAME_B);
    DrawRectangleRec(cover, Color{ 63, 40, 30, 255 });
    if (coverLoaded[currentSong]) DrawCover(songCover[currentSong], cover);

    // Thông tin bài hát
    DrawNineSlice(texMpInfo, Rc(PX + PAD_L, PY + INFO_Y, CONTENT_W, INFO_H), 11, 10, 11, 10);
    int tx = PX + PAD_L + 16;
    float maxW = CONTENT_W - 32;
    DrawMpText(FitText(songs[currentSong].title, maxW), tx, PY + INFO_Y + 15, COL_TEXT_DARK);

    string timeStr = "";
    if (songLoaded[currentSong]) {
        int t = (int)GetMusicTimePlayed(songMusic[currentSong]);
        int len = (int)GetMusicTimeLength(songMusic[currentSong]);
        if (t > len) t = len;
        timeStr = TextFormat("%d:%02d/%d:%02d", t / 60, t % 60, len / 60, len % 60);
    }
    float timeW = timeStr.empty() ? 0.0f : MeasureTextFx(fontPixel, timeStr.c_str(), (float)MP_FONT, MP_SPACING).x;
    DrawMpText(FitText(songs[currentSong].artist, maxW - timeW - 12), tx, PY + INFO_Y + 36, COL_TEXT_MID);
    if (!timeStr.empty()) {
        DrawMpText(timeStr, tx + (int)(maxW - timeW), PY + INFO_Y + 36, COL_TEXT_MID);
    }

    // Danh sách bài hát (Đều đặn, không cần thanh cuộn)
    DrawNineSlice(texMpFrame, Rc(PX + PAD_L, PY + LIST_Y, CONTENT_W, LIST_H), FRAME_B, FRAME_B, FRAME_B, FRAME_B);
    for (int i = 0; i < SONG_COUNT; i++) {
        Rectangle row = Rc(PX + PAD_L + FRAME_B + 2, PY + LIST_Y + FRAME_B + 4 + ROW_H * i, CONTENT_W - 2 * FRAME_B - 4, ROW_H - 2);
        if (i == currentSong) DrawRectangleRec(row, COL_ROW_NOW);
        else if (CheckCollisionPointRec(mouse, row)) DrawRectangleRec(row, COL_ROW_HOVER);
        string label = string(TextFormat("%d. ", i + 1)) + songs[i].title;
        DrawMpText(FitText(label, row.width - 20), (int)row.x + 8, (int)row.y + 8, COL_TEXT_DARK);
    }
}
