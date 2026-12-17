#include "ui/font.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* 글꼴 파일: 기본(간체 모양, 모든 글자) + 언어별로 모양이 다른 글자만 담은 덧씌움 파일.
   tools/make_fonts.py가 Fusion Pixel Font 10px에서 만든다 */
#define BASE_FILE    "tinypoly-pixel-10-zh_hans.otf"
#define OVERLAY_FMT  "tinypoly-pixel-10-%s.overlay.otf"

/* 이 글꼴의 줄 높이(ascent 12 + descent 4)는 16칸, 글자 몸통은 10칸.
   16칸 크기로 읽어야 글꼴 한 칸 = 그림 한 칸이 된다.
   글자 그림은 모두 16칸 중 4~13번째 칸 안에 있다 (한중일 글자 4~12, 영문 대문자 5~11, g p y 아래 13).
   화면에는 위 4칸을 뺀 10칸을 한 줄로 쓴다. 다른 글꼴로 바꾸면 Rebuild가 넘치는 글자를 알려 줌 */
#define LOAD_PX   16
#define LINE_PX   10
#define TOP_SKIP  4

#define MAX_CP    0x30000         /* 이보다 큰 글자는 '?'로 */

static unsigned char *g_base, *g_overlay;
static int g_base_size, g_overlay_size;
static Font g_font;
static bool g_loaded;             /* g_font가 우리 아틀라스 (아니면 raylib 기본 글꼴) */

static uint8_t g_have[MAX_CP / 8];    /* 아틀라스에 있음 */
static uint8_t g_want[MAX_CP / 8];    /* 다음 FontUpdate에서 넣을 것 */
static uint8_t g_absent[MAX_CP / 8];  /* 글꼴에 없음 ('?'로 그림) */
static bool g_dirty;

static bool Bit(const uint8_t *s, int cp) { return (s[cp >> 3] >> (cp & 7)) & 1; }
static void SetBit(uint8_t *s, int cp) { s[cp >> 3] |= (uint8_t)(1 << (cp & 7)); }

/* 실행 파일 옆 fonts/ 또는 (개발 중) 작업 폴더의 assets/fonts/ */
static unsigned char *LoadFontFile(const char *name, int *size) {
    char path[1024];
    snprintf(path, sizeof path, "%sfonts/%s", GetApplicationDirectory(), name);
    if (!FileExists(path)) snprintf(path, sizeof path, "assets/fonts/%s", name);
    if (!FileExists(path)) return NULL;
    return LoadFileData(path, size);
}

static void Want(int cp) {
    if (cp < 32 || cp >= MAX_CP || Bit(g_have, cp) || Bit(g_absent, cp) || Bit(g_want, cp)) return;
    SetBit(g_want, cp);
    g_dirty = true;
}

void FontRequire(const char *text) {
    if (!g_base || !text) return;
    for (const char *p = text; *p;) {
        int n = 0, cp = GetCodepointNext(p, &n);
        Want(cp);
        p += n > 0 ? n : 1;
    }
}

static void RequireN(const char *text, int len) {
    if (!g_base) return;
    for (int i = 0; i < len && text[i];) {
        int n = 0, cp = GetCodepointNext(text + i, &n);
        Want(cp);
        i += n > 0 ? n : 1;
    }
}

/* 글꼴에 그림이 없는 빈칸 글자: 빈 그림과 폭만 */
static bool BlankGlyph(int cp, GlyphInfo *g) {
    int adv = cp == 0x3000 ? 10 : (cp == 0xA0 || (cp >= 0x2000 && cp <= 0x200A)) ? 5 : 0;
    if (!adv) return false;
    *g = (GlyphInfo){ .value = cp, .advanceX = adv };
    g->image = GenImageColor(1, 1, BLANK);
    ImageFormat(&g->image, PIXELFORMAT_UNCOMPRESSED_GRAYSCALE);
    return true;
}

/* 글자 그림이 한 줄(TOP_SKIP부터 LINE_PX칸) 밖으로 나가면 경고 (글꼴을 바꿨을 때 칸 수를 다시 맞추라고) */
static void CheckLine(const GlyphInfo *g, int count) {
    static bool warned;
    for (int i = 0; i < count && !warned; i++) {
        const Image *im = &g[i].image;
        const unsigned char *px = im->data;
        if (!px || im->format != PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) continue;
        for (int y = 0; y < im->height && !warned; y++) {
            int row = g[i].offsetY + y;
            if (row >= TOP_SKIP && row < TOP_SKIP + LINE_PX) continue;
            for (int x = 0; x < im->width; x++) {
                if (px[y * im->width + x]) {
                    TraceLog(LOG_WARNING, "FONT: glyph U+%04X row %d is outside the line (%d..%d)",
                             g[i].value, row, TOP_SKIP, TOP_SKIP + LINE_PX - 1);
                    warned = true;
                    break;
                }
            }
        }
    }
}

static void Rebuild(void) {
    int n = 0;
    for (int cp = 32; cp < MAX_CP; cp++)
        if ((Bit(g_have, cp) || Bit(g_want, cp)) && !Bit(g_absent, cp)) n++;
    int *cps = MemAlloc((unsigned)(n + 1) * sizeof(int));
    int *rest = MemAlloc((unsigned)(n + 1) * sizeof(int));
    GlyphInfo *out = MemAlloc((unsigned)(n + 1) * sizeof(GlyphInfo));
    n = 0;
    for (int cp = 32; cp < MAX_CP; cp++)
        if ((Bit(g_have, cp) || Bit(g_want, cp)) && !Bit(g_absent, cp)) cps[n++] = cp;

    /* 덧씌움 글꼴에 있으면 그것, 아니면 기본 글꼴 */
    int m = 0, nr = 0;
    GlyphInfo *ov = g_overlay ? LoadFontData(g_overlay, g_overlay_size, LOAD_PX, cps, n, FONT_BITMAP) : NULL;
    for (int i = 0; i < n; i++) {
        if (ov && ov[i].image.data) out[m++] = ov[i];
        else rest[nr++] = cps[i];
    }
    GlyphInfo *bs = nr ? LoadFontData(g_base, g_base_size, LOAD_PX, rest, nr, FONT_BITMAP) : NULL;
    for (int i = 0; i < nr; i++) {
        if (bs && bs[i].image.data) out[m++] = bs[i];
        else if (!BlankGlyph(rest[i], &out[m])) SetBit(g_absent, rest[i]);
        else m++;
    }
    MemFree(ov);
    MemFree(bs);
    MemFree(cps);
    MemFree(rest);

    CheckLine(out, m);

    memset(g_have, 0, sizeof g_have);
    memset(g_want, 0, sizeof g_want);
    for (int i = 0; i < m; i++) SetBit(g_have, out[i].value);

    Font f = { .baseSize = LOAD_PX, .glyphCount = m, .glyphPadding = 1, .glyphs = out };
    Image atlas = GenImageFontAtlas(out, &f.recs, m, LOAD_PX, 1, 0);
    f.texture = LoadTextureFromImage(atlas);
    UnloadImage(atlas);
    SetTextureFilter(f.texture, TEXTURE_FILTER_POINT);

    if (g_loaded) UnloadFont(g_font);
    g_font = f;
    g_loaded = true;
    g_dirty = false;
}

void FontInit(void) {
    g_base = LoadFontFile(BASE_FILE, &g_base_size);
    if (!g_base) {
        TraceLog(LOG_WARNING, "FONT: %s not found, using the default font (latin only)", BASE_FILE);
        return;
    }
    for (int cp = 32; cp < 127; cp++) Want(cp);
    Rebuild();
}

void FontShutdown(void) {
    if (g_loaded && IsWindowReady()) UnloadFont(g_font);   /* 창을 닫은 뒤면 GPU 쪽은 이미 사라짐 */
    g_loaded = false;
    UnloadFileData(g_base);
    UnloadFileData(g_overlay);
    g_base = g_overlay = NULL;
}

void FontSetVariant(const char *variant) {
    if (!g_base) return;
    UnloadFileData(g_overlay);
    g_overlay = NULL;
    g_overlay_size = 0;
    if (variant && variant[0]) {
        char name[128];
        snprintf(name, sizeof name, OVERLAY_FMT, variant);
        g_overlay = LoadFontFile(name, &g_overlay_size);
    }
    /* 같은 글자라도 모양이 바뀌므로 지금 있는 글자를 모두 다시 그림 */
    for (size_t i = 0; i < sizeof g_have; i++) g_want[i] |= g_have[i];
    memset(g_absent, 0, sizeof g_absent);
    g_dirty = true;
}

void FontUpdate(void) {
    if (g_base && g_dirty) Rebuild();
}

/* ---- 재기와 그리기 ---- */

static Font Current(void) {
    return g_loaded ? g_font : GetFontDefault();
}

static float DrawSize(void) {
    return g_loaded ? (float)(LOAD_PX * FONT_SCALE) : (float)(GetFontDefault().baseSize * FONT_SCALE);
}

static float Spacing(void) {
    return g_loaded ? 0.0f : (float)FONT_SCALE;    /* 이 글꼴은 글자 폭에 사이 칸이 들어 있음 */
}

int FontLineHeight(void) {
    return g_loaded ? LINE_PX * FONT_SCALE : GetFontDefault().baseSize * FONT_SCALE;
}

int FontTextWidth(const char *text, int len) {
    char buf[1024];
    if (len < 0) len = (int)strlen(text);
    if (len >= (int)sizeof buf) len = (int)sizeof buf - 1;
    memcpy(buf, text, (size_t)len);
    buf[len] = '\0';
    RequireN(buf, len);
    return (int)MeasureTextEx(Current(), buf, DrawSize(), Spacing()).x;
}

Vector2 FontMeasure(const char *text) {
    return (Vector2){ (float)FontTextWidth(text, -1), (float)FontLineHeight() };
}

void FontDraw(const char *text, Vector2 pos, Color c) {
    FontRequire(text);
    float y = g_loaded ? pos.y - TOP_SKIP * FONT_SCALE : pos.y;
    DrawTextEx(Current(), text, (Vector2){ pos.x, y }, DrawSize(), Spacing(), c);
}
