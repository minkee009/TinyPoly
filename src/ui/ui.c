#include "ui/ui.h"
#include "ui/ui_icons.h"
#include "ui/font.h"
#include "ui/i18n.h"
#include "core/texture.h"
#include "ui/theme.h"
#include <raylib.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int TextWidth(mu_Font font, const char *text, int len) {
    (void)font;
    return FontTextWidth(text, len);
}

static int TextHeight(mu_Font font) {
    (void)font;
    return FontLineHeight();
}

static Color ToColor(mu_Color c) {
    return (Color){ c.r, c.g, c.b, c.a };
}

/* ---- 도트 둥근 모서리: 한 칸(UI_FONT_SCALE 픽셀)씩 계단으로 깎음 ----
   rad 2: 첫 줄 2칸, 둘째 줄 1칸 안쪽. 사각형을 가로 띠 몇 개로 나눠 out에 담고 개수를 돌려줌 */

#define PX UI_FONT_SCALE

static int RoundBands(int x, int y, int w, int h, int rad, bool square_bottom, int out[][4]) {
    while (rad > 0 && (w < rad * PX * 3 || h < rad * PX * 3)) rad--;
    int n = 0, top = rad * PX, bot = square_bottom ? 0 : rad * PX;
    for (int i = 0; i < rad; i++) {
        int in = (rad - i) * PX;
        out[n][0] = x + in; out[n][1] = y + i * PX; out[n][2] = w - in * 2; out[n][3] = PX; n++;
        if (!square_bottom) {
            out[n][0] = x + in; out[n][1] = y + h - (i + 1) * PX; out[n][2] = w - in * 2; out[n][3] = PX; n++;
        }
    }
    out[n][0] = x; out[n][1] = y + top; out[n][2] = w; out[n][3] = h - top - bot; n++;
    return n;
}

static void MuRoundRect(mu_Context *ctx, mu_Rect r, mu_Color c, int rad, bool square_bottom) {
    int b[8][4], n = RoundBands(r.x, r.y, r.w, r.h, rad, square_bottom, b);
    for (int i = 0; i < n; i++) mu_draw_rect(ctx, mu_rect(b[i][0], b[i][1], b[i][2], b[i][3]), c);
}

static void FillRound(Rectangle r, Color c, int rad) {
    int b[8][4], n = RoundBands((int)r.x, (int)r.y, (int)r.width, (int)r.height, rad, false, b);
    for (int i = 0; i < n; i++) DrawRectangle(b[i][0], b[i][1], b[i][2], b[i][3], c);
}

/* 버튼 상태: 그릴 때 테두리와 아래 띠 색을 고르는 데 씀 */
static bool g_sel_frame;     /* 켜진 버튼을 그리는 중 */
static bool g_disabled;      /* UIPushDisabled ~ UIPopDisabled 사이 */

/* 위아래 두 칸 띠로 채운 도트 둥근 사각형 (위 절반 top, 아래 절반 bot) */
static void MuBandRect(mu_Context *ctx, mu_Rect r, mu_Color top, mu_Color bot, int rad, bool square_bottom) {
    MuRoundRect(ctx, r, bot, rad, square_bottom);
    MuRoundRect(ctx, mu_rect(r.x, r.y, r.w, r.h / 2), top, rad, true);
}

/* microui의 기본 테두리/배경 대신. 테두리는 한 칸 두께의 도트 원호 (바깥 rad 2, 안쪽 rad 1).
   버튼과 창 제목줄은 위가 밝은 두 칸 띠. 창 제목줄은 테두리 안쪽에 그리고 아래쪽 모서리를 깎지 않음 (창 몸통과 이어지도록) */
static void DrawFrame(mu_Context *ctx, mu_Rect rect, int colorid) {
    mu_Color fill = ctx->style->colors[colorid];
    mu_Rect o = mu_rect(rect.x - 1, rect.y - 1, rect.w + 2, rect.h + 2);
    mu_Rect in = mu_rect(o.x + PX, o.y + PX, o.w - PX * 2, o.h - PX * 2);
    switch (colorid) {
    case MU_COLOR_TITLEBG:
        /* 창 테두리(WINDOWBG가 먼저 그림) 안쪽에 맞춤: 테두리를 덮지 않아야 모서리 계단이 어긋나지 않음 */
        MuBandRect(ctx, mu_rect(in.x, in.y, in.w, rect.y + rect.h - in.y), MUC(TH->title_top), MUC(TH->title_bot), 1, true);
        return;
    case MU_COLOR_SCROLLBASE:
    case MU_COLOR_SCROLLTHUMB:
        MuRoundRect(ctx, rect, fill, 2, false);
        return;
    case MU_COLOR_BUTTON:
    case MU_COLOR_BUTTONHOVER:
    case MU_COLOR_BUTTONFOCUS: {
        int k = g_disabled ? 0 : colorid - MU_COLOR_BUTTON;   /* 0 평소, 1 올림, 2 누름 */
        const Color lo[2][3] = {
            { TH->button_lo, TH->button_hov_lo, TH->button_prs_lo },
            { TH->sel_lo, TH->sel_hov_lo, TH->sel_prs_lo },
        };
        mu_Color edge = g_sel_frame ? MUC(TH->sel_edge) : k == 1 ? MUC(TH->hover_edge) : MUC(TH->button_edge);
        MuRoundRect(ctx, o, edge, 2, false);
        MuBandRect(ctx, in, g_disabled ? ctx->style->colors[MU_COLOR_BUTTON] : fill, MUC(lo[g_sel_frame][k]), 1, false);
        return;
    }
    case MU_COLOR_BASE:
    case MU_COLOR_BASEHOVER:
    case MU_COLOR_BASEFOCUS:
        MuRoundRect(ctx, o, colorid == MU_COLOR_BASEFOCUS ? MUC(TH->hover_edge) : MUC(TH->field_edge), 2, false);
        MuRoundRect(ctx, in, fill, 1, false);
        return;
    default: {
        mu_Color border = ctx->style->colors[MU_COLOR_BORDER];
        if (!fill.a) return;   /* 패널처럼 배경이 없는 틀은 그리지 않음 */
        if (!border.a) { MuRoundRect(ctx, rect, fill, 2, false); return; }
        MuRoundRect(ctx, o, border, 2, false);
        MuRoundRect(ctx, in, fill, 1, false);
        return;
    }
    }
}

void UIFillRound(Rectangle r, Color c) {
    FillRound(r, c, 2);
}

void UIDrawBar(Rectangle r) {
    int x = (int)r.x, y = (int)r.y, w = (int)r.width, h = (int)r.height;
    DrawRectangle(x, y, w, h, TH->bar_bot);
    DrawRectangle(x, y, w, (h - 2) / 2, TH->bar_top);
    DrawRectangle(x, y + h - 2, w, 2, TH->bar_line);
}

/* raylib로 바로 그리는 버튼 틀: microui 버튼과 같은 모양 */
static void DrawButtonRect(Rectangle r, bool active, bool hover) {
    Color edge = active ? TH->sel_edge : hover ? TH->hover_edge : TH->button_edge;
    Color top = active ? (hover ? TH->sel_hov : TH->sel) : TH->button;
    Color bot = active ? (hover ? TH->sel_hov_lo : TH->sel_lo)
                       : hover ? TH->button_hov_lo : TH->button_lo;
    Rectangle in = { r.x + PX, r.y + PX, r.width - PX * 2, r.height - PX * 2 };
    FillRound(r, edge, 2);
    FillRound(in, bot, 1);
    int b[8][4], n = RoundBands((int)in.x, (int)in.y, (int)in.width, (int)in.height / 2, 1, true, b);
    for (int i = 0; i < n; i++) DrawRectangle(b[i][0], b[i][1], b[i][2], b[i][3], top);
}

void UIChecker(Rectangle r, int block) {
    for (int y = 0; y < (int)r.height; y += block)
        for (int x = 0; x < (int)r.width; x += block) {
            int w = (int)r.width - x < block ? (int)r.width - x : block;
            int h = (int)r.height - y < block ? (int)r.height - y : block;
            DrawRectangle((int)r.x + x, (int)r.y + y, w, h,
                          ((x + y) / block) & 1 ? (Color){ 150, 150, 160, 255 } : (Color){ 210, 210, 216, 255 });
        }
}

/* ---- 제목줄 닫기(X)와 크기 조절 손잡이가 있는 창 ---- */

static bool g_resizable;   /* 창은 겹쳐 열지 않으므로 하나면 충분 */

bool UIBeginWindow(mu_Context *ctx, const char *title, mu_Rect rect, int opt, bool *closed) {
    *closed = false;
    mu_Container *cnt = mu_get_container(ctx, title);
    if (!cnt->open) {        /* 지난 프레임에 X를 누름: 다음에 다시 열 수 있게 되돌려 둠 */
        cnt->open = 1;
        *closed = true;
        return false;
    }
    g_resizable = !(opt & MU_OPT_NORESIZE);
    return mu_begin_window_ex(ctx, title, rect, opt) != 0;
}

void UIEndWindow(mu_Context *ctx) {
    if (g_resizable) {
        /* 몸통 clip을 잠시 빼고 오른쪽 아래 모서리에 흐린 점 삼각형 (스크롤바 위에 그려지도록 맨 끝에) */
        mu_pop_clip_rect(ctx);
        mu_Rect r = mu_get_current_container(ctx)->rect;
        mu_Color c = ctx->style->colors[MU_COLOR_TEXT];
        c.a = 70;
        static const char *art[5] = { "....X", ".....", "..X.X", ".....", "X.X.X" };
        int x0 = r.x + r.w - 5 * PX - 4, y0 = r.y + r.h - 5 * PX - 4;
        for (int j = 0; j < 5; j++)
            for (int i = 0; i < 5; i++)
                if (art[j][i] == 'X') mu_draw_rect(ctx, mu_rect(x0 + i * PX, y0 + j * PX, PX, PX), c);
        mu_push_clip_rect(ctx, mu_get_clip_rect(ctx));
    }
    g_resizable = false;
    mu_end_window(ctx);
}

void UIInit(mu_Context *ctx) {
    FontInit();
    mu_init(ctx);
    ctx->text_width = TextWidth;
    ctx->text_height = TextHeight;
    ctx->draw_frame = DrawFrame;
    ctx->style->size.y = 16;
    ctx->style->padding = 4;
    ctx->style->spacing = 3;
    UIApplyTheme(ctx);
}

void UIApplyTheme(mu_Context *ctx) {
    mu_Color *c = ctx->style->colors;
    c[MU_COLOR_TEXT]        = MUC(TH->text);
    c[MU_COLOR_BORDER]      = MUC(TH->window_edge);
    c[MU_COLOR_WINDOWBG]    = MUC(TH->panel);
    c[MU_COLOR_TITLEBG]     = MUC(TH->title_bot);
    c[MU_COLOR_TITLETEXT]   = MUC(TH->title_text);
    c[MU_COLOR_PANELBG]     = MUC(TH->field);
    c[MU_COLOR_BUTTON]      = MUC(TH->button);
    c[MU_COLOR_BUTTONHOVER] = MUC(TH->button_hov);
    c[MU_COLOR_BUTTONFOCUS] = MUC(TH->button_prs);
    c[MU_COLOR_BASE]        = MUC(TH->field);
    c[MU_COLOR_BASEHOVER]   = MUC(TH->field);
    c[MU_COLOR_BASEFOCUS]   = MUC(TH->field);
    c[MU_COLOR_SCROLLBASE]  = MUC(TH->scroll);
    c[MU_COLOR_SCROLLTHUMB] = MUC(TH->scroll_thumb);
}

void UIShutdown(void) {
    FontShutdown();
}

void UISetLanguage(Lang l) {
    I18nSetLang(l);
    FontSetVariant(LangFontVariant(l));
    /* 이 언어의 글자와 언어 이름들을 미리 준비: 메뉴나 툴팁을 처음 열 때 글자가 늦게 생기지 않게 */
    for (int id = 0; id < S_COUNT; id++) FontRequire(T((StrId)id));
    for (int i = 0; i < LANG_COUNT; i++) FontRequire(LangName((Lang)i));
    FontUpdate();
}

/* 색 선택 창의 그라데이션들 (microui 아이콘 명령을 빌려 그리는 순서를 지킴) */
static void DrawGfx(int id, mu_Rect r, Color c) {
    int x = r.x, y = r.y, w = r.w, h = r.h;
    if (id == UI_GFX_SV) {
        /* 가로: 흰색 → 색상, 세로: 투명 → 검정 */
        DrawRectangleGradientH(x, y, w, h, WHITE, (Color){ c.r, c.g, c.b, 255 });
        DrawRectangleGradientV(x, y, w, h, (Color){ 0, 0, 0, 0 }, BLACK);
    } else if (id == UI_GFX_HUE) {
        static const Color k[7] = { { 255, 0, 0, 255 }, { 255, 255, 0, 255 }, { 0, 255, 0, 255 }, { 0, 255, 255, 255 },
                                    { 0, 0, 255, 255 }, { 255, 0, 255, 255 }, { 255, 0, 0, 255 } };
        for (int i = 0; i < 6; i++) {
            int y0 = y + h * i / 6, y1 = y + h * (i + 1) / 6;
            DrawRectangleGradientV(x, y0, w, y1 - y0, k[i], k[i + 1]);
        }
    } else if (id == UI_GFX_ALPHA) {
        for (int i = 0; i * 6 < w; i++)
            for (int j = 0; j * 6 < h; j++) {
                int cw = w - i * 6 < 6 ? w - i * 6 : 6, ch = h - j * 6 < 6 ? h - j * 6 : 6;
                DrawRectangle(x + i * 6, y + j * 6, cw, ch, (i + j) & 1 ? (Color){ 150, 150, 160, 255 } : (Color){ 210, 210, 216, 255 });
            }
        DrawRectangleGradientH(x, y, w, h, (Color){ c.r, c.g, c.b, 0 }, (Color){ c.r, c.g, c.b, 255 });
    } else if (id == UI_GFX_SWATCH) {
        if (c.a < 255)
            for (int i = 0; i * 5 < w; i++)
                for (int j = 0; j * 5 < h; j++) {
                    int cw = w - i * 5 < 5 ? w - i * 5 : 5, ch = h - j * 5 < 5 ? h - j * 5 : 5;
                    DrawRectangle(x + i * 5, y + j * 5, cw, ch, (i + j) & 1 ? (Color){ 150, 150, 160, 255 } : (Color){ 210, 210, 216, 255 });
                }
        DrawRectangle(x, y, w, h, c);
    }
}

static void DrawIcon(int id, mu_Rect rect, mu_Color mc) {
    if (id >= UI_ICON_FOLDER && id < UI_ICON_END) {
        UIDrawPixelIcon(id, rect, ToColor(mc));
        return;
    }
    if (id >= UI_GFX_SV && id <= UI_GFX_SWATCH) {
        DrawGfx(id, rect, ToColor(mc));
        return;
    }
    float s  = (rect.w < rect.h ? rect.w : rect.h) * 0.5f;
    float cx = rect.x + rect.w / 2.0f;
    float cy = rect.y + rect.h / 2.0f;
    float h  = s / 2.0f;
    Color c  = ToColor(mc);

    /* DrawTriangle은 화면 기준 반시계 방향으로 꼭짓점을 넘겨야 그려짐 */
    switch (id) {
    case MU_ICON_CLOSE:   /* 창 제목줄의 X: 도트 아이콘, 올려두면 밝은 주황 */
        if (CheckCollisionPointRec(GetMousePosition(), (Rectangle){ rect.x, rect.y, rect.w, rect.h }))
            c = TH->close_hov;
        UIDrawPixelIcon(UI_ICON_CLOSE, rect, c);
        break;
    case MU_ICON_CHECK:
        DrawRectangle((int)(cx - h), (int)(cy - h), (int)(h * 2), (int)(h * 2), c);
        break;
    case MU_ICON_COLLAPSED:
        DrawTriangle((Vector2){ cx - h / 2, cy - h }, (Vector2){ cx - h / 2, cy + h },
                     (Vector2){ cx + h * 0.7f, cy }, c);
        break;
    case MU_ICON_EXPANDED:
        DrawTriangle((Vector2){ cx - h, cy - h / 2 }, (Vector2){ cx, cy + h * 0.7f },
                     (Vector2){ cx + h, cy - h / 2 }, c);
        break;
    }
}

void UIRender(mu_Context *ctx) {
    mu_Command *cmd = NULL;
    bool clipping = false;
    while (mu_next_command(ctx, &cmd)) {
        switch (cmd->type) {
        case MU_COMMAND_RECT: {
            mu_Rect r = cmd->rect.rect;
            DrawRectangle(r.x, r.y, r.w, r.h, ToColor(cmd->rect.color));
            break;
        }
        case MU_COMMAND_TEXT:
            FontDraw(cmd->text.str, (Vector2){ (float)cmd->text.pos.x, (float)cmd->text.pos.y },
                     ToColor(cmd->text.color));
            break;
        case MU_COMMAND_ICON:
            DrawIcon(cmd->icon.id, cmd->icon.rect, cmd->icon.color);
            break;
        case MU_COMMAND_CLIP: {
            mu_Rect cr = cmd->clip.rect;
            if (clipping) EndScissorMode();
            clipping = cr.w < 0x1000000;      /* microui의 "클립 없음" */
            if (clipping) BeginScissorMode(cr.x, cr.y, cr.w, cr.h);
            break;
        }
        }
    }
    if (clipping) EndScissorMode();
}

void UIInput(mu_Context *ctx) {
    Vector2 m = GetMousePosition();
    mu_input_mousemove(ctx, (int)m.x, (int)m.y);

    float wheel = GetMouseWheelMove();
    if (wheel != 0.0f) mu_input_scroll(ctx, 0, (int)(wheel * -30));

    static const struct { int rl; int mu; } buttons[] = {
        { MOUSE_BUTTON_LEFT,   MU_MOUSE_LEFT   },
        { MOUSE_BUTTON_RIGHT,  MU_MOUSE_RIGHT  },
        { MOUSE_BUTTON_MIDDLE, MU_MOUSE_MIDDLE },
    };
    for (size_t i = 0; i < sizeof buttons / sizeof buttons[0]; i++) {
        if (IsMouseButtonPressed(buttons[i].rl))  mu_input_mousedown(ctx, (int)m.x, (int)m.y, buttons[i].mu);
        if (IsMouseButtonReleased(buttons[i].rl)) mu_input_mouseup(ctx, (int)m.x, (int)m.y, buttons[i].mu);
    }

    static const struct { int rl; int mu; } keys[] = {
        { KEY_LEFT_SHIFT,   MU_KEY_SHIFT }, { KEY_RIGHT_SHIFT,   MU_KEY_SHIFT },
        { KEY_LEFT_CONTROL, MU_KEY_CTRL  }, { KEY_RIGHT_CONTROL, MU_KEY_CTRL  },
        { KEY_LEFT_ALT,     MU_KEY_ALT   }, { KEY_RIGHT_ALT,     MU_KEY_ALT   },
        { KEY_ENTER,        MU_KEY_RETURN }, { KEY_KP_ENTER,     MU_KEY_RETURN },
    };
    for (size_t i = 0; i < sizeof keys / sizeof keys[0]; i++) {
        if (IsKeyPressed(keys[i].rl))  mu_input_keydown(ctx, keys[i].mu);
        if (IsKeyReleased(keys[i].rl)) mu_input_keyup(ctx, keys[i].mu);
    }
    /* 누르고 있으면 반복되는 키 */
    static const struct { int rl; int mu; } repeat_keys[] = {
        { KEY_BACKSPACE, MU_KEY_BACKSPACE }, { KEY_DELETE, UI_KEY_DELETE },
        { KEY_LEFT, UI_KEY_LEFT }, { KEY_RIGHT, UI_KEY_RIGHT }, { KEY_HOME, UI_KEY_HOME }, { KEY_END, UI_KEY_END },
    };
    for (size_t i = 0; i < sizeof repeat_keys / sizeof repeat_keys[0]; i++) {
        if (IsKeyPressed(repeat_keys[i].rl) || IsKeyPressedRepeat(repeat_keys[i].rl)) mu_input_keydown(ctx, repeat_keys[i].mu);
        if (IsKeyReleased(repeat_keys[i].rl)) mu_input_keyup(ctx, repeat_keys[i].mu);
    }

    int cp;
    while ((cp = GetCharPressed()) > 0) {
        int len = 0;
        const char *utf8 = CodepointToUTF8(cp, &len);
        char buf[8] = { 0 };
        memcpy(buf, utf8, (size_t)len);
        mu_input_text(ctx, buf);
    }
}

/* ---- 글자 입력칸 ---- */

/* 입력 중인 칸 하나의 상태 (한 번에 하나만 입력하므로 전역 하나) */
static mu_Id g_edit_id;
static int g_caret;          /* buf 안의 바이트 위치 (utf-8 글자 경계) */
static int g_anchor;         /* 선택의 다른 끝. caret과 같으면 선택 없음 */
static int g_scroll;         /* 글자가 칸보다 길 때 왼쪽으로 민 픽셀 */
static double g_blink_from;  /* 이때부터 깜빡임을 다시 셈 (움직이면 바로 보이게) */
static bool g_drag;          /* 이 칸에서 누른 채 끌고 있음 */
static bool g_drag_wait;     /* 처음 누른 클릭: 끌기 전까지는 caret을 끝에 둠 */
static int g_press_x;
static int g_clicks;         /* 연달아 누른 횟수: 2면 단어, 3이면 전체 선택 */
static double g_click_time;

static bool UTF8Cont(char c) { return (c & 0xc0) == 0x80; }

static int CaretPrev(const char *buf, int i) {
    if (i > 0) i--;
    while (i > 0 && UTF8Cont(buf[i])) i--;
    return i;
}

static int CaretNext(const char *buf, int i) {
    if (buf[i]) i++;
    while (buf[i] && UTF8Cont(buf[i])) i++;
    return i;
}

/* x(글자 시작 기준 픽셀)에 가장 가까운 글자 경계 */
static int CaretAtX(mu_Context *ctx, const char *buf, int x) {
    int best = 0, best_d = x < 0 ? -x : x;
    for (int i = CaretNext(buf, 0); i > 0; i = CaretNext(buf, i)) {
        int d = ctx->text_width(ctx->style->font, buf, i) - x;
        if (d < 0) d = -d;
        if (d < best_d) { best = i; best_d = d; }
        if (!buf[i]) break;
    }
    return best;
}

/* x(글자 시작 기준 픽셀) 아래에 있는 글자의 시작. 글이 비었으면 0 */
static int CharAtX(mu_Context *ctx, const char *buf, int x) {
    int i = 0;
    while (buf[i]) {
        int next = CaretNext(buf, i);
        if (x < ctx->text_width(ctx->style->font, buf, next) || !buf[next]) break;
        i = next;
    }
    return i;
}

/* 단어 글자: 영문·숫자·_ 와 한글 같은 비ASCII. 나머지(. - 공백 등)는 구분 글자 */
static bool WordChar(char c) {
    return isalnum((unsigned char)c) || c == '_' || (unsigned char)c >= 0x80;
}

/* i 자리 글자가 속한 단어를 선택. 구분 글자면 그 한 글자만 */
static void SelectWord(const char *buf, int i) {
    if (!buf[i]) { g_caret = g_anchor = i; return; }
    int lo = i, hi = CaretNext(buf, i);
    if (WordChar(buf[i])) {
        while (lo > 0 && WordChar(buf[lo - 1])) lo--;
        while (buf[hi] && WordChar(buf[hi])) hi++;
    }
    g_anchor = lo;
    g_caret = hi;
}

/* 선택한 글자를 지우고 caret을 그 자리로. 지웠으면 true */
static bool DeleteSelection(char *buf) {
    int lo = mu_min(g_caret, g_anchor), hi = mu_max(g_caret, g_anchor);
    if (lo == hi) return false;
    memmove(buf + lo, buf + hi, strlen(buf + hi) + 1);
    g_caret = g_anchor = lo;
    return true;
}

/* caret 자리에 글자 넣기. 칸이 모자라면 글자 단위로 자름. 넣었으면 true */
static bool InsertText(char *buf, int bufsz, const char *text) {
    int len = (int)strlen(buf), n = (int)strlen(text);
    if (n > bufsz - len - 1) {
        n = bufsz - len - 1;
        while (n > 0 && UTF8Cont(text[n])) n--;
    }
    if (n <= 0) return false;
    memmove(buf + g_caret + n, buf + g_caret, (size_t)(len - g_caret + 1));
    memcpy(buf + g_caret, text, (size_t)n);
    g_caret += n;
    g_anchor = g_caret;
    return true;
}

int UITextbox(mu_Context *ctx, char *buf, int bufsz) {
    mu_Id id = mu_get_id(ctx, &buf, sizeof buf);
    mu_Rect r = mu_layout_next(ctx);
    mu_Font font = ctx->style->font;
    int pad = ctx->style->padding;
    bool had_focus = ctx->focus == id;
    int res = 0;
    mu_update_control(ctx, id, r, MU_OPT_HOLDFOCUS);

    if (ctx->focus == id) {
        int len = (int)strlen(buf);
        bool shift = ctx->key_down & MU_KEY_SHIFT, ctrl = ctx->key_down & MU_KEY_CTRL;
        int org = r.x + pad - g_scroll;   /* 글자 시작 x */
        /* 새로 입력을 시작하면 caret은 끝에 */
        if (g_edit_id != id) {
            g_edit_id = id;
            g_caret = g_anchor = len;
            g_scroll = 0;
            g_drag = false;
            g_clicks = 0;
            g_blink_from = GetTime();
        }
        g_caret = mu_min(g_caret, len);
        g_anchor = mu_min(g_anchor, len);

        /* 마우스: 누른 곳부터 끈 곳까지 선택. 처음 누른 클릭은 끌 때만 */
        if (ctx->mouse_pressed == MU_MOUSE_LEFT && mu_mouse_over(ctx, r)) {
            /* 같은 자리를 빨리 다시 누르면 연달아 누른 것으로 셈 */
            double now = GetTime();
            bool again = now - g_click_time < 0.4 && abs(ctx->mouse_pos.x - g_press_x) <= 4;
            g_clicks = again ? g_clicks + 1 : 1;
            g_click_time = now;
            g_drag = true;
            g_drag_wait = !had_focus;
            g_press_x = ctx->mouse_pos.x;
            if (g_clicks >= 3) {
                g_anchor = 0;
                g_caret = len;
                g_drag = false;
            } else if (g_clicks == 2) {
                SelectWord(buf, CharAtX(ctx, buf, ctx->mouse_pos.x - org));
                g_drag = false;
            } else if (had_focus) {
                g_caret = CaretAtX(ctx, buf, ctx->mouse_pos.x - org);
                if (!shift) g_anchor = g_caret;
            }
        }
        if (g_drag) {
            if (!(ctx->mouse_down & MU_MOUSE_LEFT)) g_drag = false;
            else {
                if (g_drag_wait && abs(ctx->mouse_pos.x - g_press_x) > 3) {
                    g_anchor = CaretAtX(ctx, buf, g_press_x - org);
                    g_drag_wait = false;
                }
                if (!g_drag_wait) g_caret = CaretAtX(ctx, buf, ctx->mouse_pos.x - org);
            }
            g_blink_from = GetTime();
        }

        /* 이동 키: shift면 선택을 늘림, 아니면 선택을 접고 이동 */
        int dir = (ctx->key_pressed & UI_KEY_RIGHT ? 1 : 0) - (ctx->key_pressed & UI_KEY_LEFT ? 1 : 0);
        if (dir) {
            if (!shift && g_caret != g_anchor) g_caret = dir < 0 ? mu_min(g_caret, g_anchor) : mu_max(g_caret, g_anchor);
            else g_caret = dir < 0 ? CaretPrev(buf, g_caret) : CaretNext(buf, g_caret);
        }
        if (ctx->key_pressed & UI_KEY_HOME) g_caret = 0;
        if (ctx->key_pressed & UI_KEY_END)  g_caret = len;
        if (ctx->key_pressed & (UI_KEY_LEFT | UI_KEY_RIGHT | UI_KEY_HOME | UI_KEY_END)) {
            if (!shift) g_anchor = g_caret;
            g_blink_from = GetTime();
        }

        /* ctrl+A 전체 선택, C 복사, X 잘라내기, V 붙여넣기 */
        if (ctrl && IsKeyPressed(KEY_A)) { g_anchor = 0; g_caret = len; }
        if (ctrl && (IsKeyPressed(KEY_C) || IsKeyPressed(KEY_X)) && g_caret != g_anchor) {
            int lo = mu_min(g_caret, g_anchor), hi = mu_max(g_caret, g_anchor);
            char clip[1024];
            snprintf(clip, sizeof clip, "%.*s", hi - lo, buf + lo);
            SetClipboardText(clip);
            if (IsKeyPressed(KEY_X) && DeleteSelection(buf)) res |= MU_RES_CHANGE;
        }
        if (ctrl && IsKeyPressed(KEY_V)) {
            const char *clip = GetClipboardText();
            char line[1024] = "";
            /* 첫 줄만, 제어 문자 없이 */
            int k = 0;
            for (; clip && clip[k] && clip[k] != '\n' && clip[k] != '\r' && k < (int)sizeof line - 1; k++)
                line[k] = (unsigned char)clip[k] < 32 ? ' ' : clip[k];
            line[k] = '\0';
            if (line[0]) {
                DeleteSelection(buf);
                InsertText(buf, bufsz, line);
                res |= MU_RES_CHANGE;
            }
        }

        /* 타이핑: 선택한 글자를 바꿔 넣음 */
        if (ctx->input_text[0]) {
            bool del = DeleteSelection(buf);
            if (InsertText(buf, bufsz, ctx->input_text) || del) res |= MU_RES_CHANGE;
            g_blink_from = GetTime();
        }
        /* 지우기: 선택이 있으면 선택, 없으면 caret 앞 글자 하나 */
        if (ctx->key_pressed & MU_KEY_BACKSPACE) {
            if (g_caret == g_anchor) g_anchor = CaretPrev(buf, g_caret);
            if (DeleteSelection(buf)) res |= MU_RES_CHANGE;
            g_blink_from = GetTime();
        }
        /* Delete: 선택이 있으면 선택, 없으면 caret 뒤 글자 하나 */
        if (ctx->key_pressed & UI_KEY_DELETE) {
            if (g_caret == g_anchor) g_anchor = CaretNext(buf, g_caret);
            if (DeleteSelection(buf)) res |= MU_RES_CHANGE;
            g_blink_from = GetTime();
        }
        if (ctx->key_pressed & MU_KEY_RETURN) {
            mu_set_focus(ctx, 0);
            res |= MU_RES_SUBMIT;
        }
    } else if (g_edit_id == id) {
        g_edit_id = 0;
    }

    mu_draw_control_frame(ctx, id, r, MU_COLOR_BASE, 0);
    if (ctx->focus == id) {
        mu_Color color = ctx->style->colors[MU_COLOR_TEXT];
        int avail = r.w - pad * 2 - 1;
        int textw = ctx->text_width(font, buf, -1);
        int caretx = ctx->text_width(font, buf, g_caret);
        /* caret이 보이게 밀고, 끝 뒤로 빈자리가 생기면 당겨옴 */
        if (caretx - g_scroll > avail) g_scroll = caretx - avail;
        if (caretx - g_scroll < 0) g_scroll = caretx;
        if (g_scroll > 0 && textw - g_scroll < avail) g_scroll = mu_max(0, textw - avail);
        int textx = r.x + pad - g_scroll;
        int texth = ctx->text_height(font);
        int texty = r.y + (r.h - texth) / 2;
        mu_push_clip_rect(ctx, r);
        if (g_caret != g_anchor) {
            int ax = ctx->text_width(font, buf, g_anchor);
            int x0 = mu_min(ax, caretx), x1 = mu_max(ax, caretx);
            mu_draw_rect(ctx, mu_rect(textx + x0, texty - 1, x1 - x0, texth + 2), ctx->style->colors[MU_COLOR_BUTTONFOCUS]);
        }
        mu_draw_text(ctx, font, buf, -1, mu_vec2(textx, texty), color);
        double t = GetTime() - g_blink_from;
        if (t - (double)(long)t < 0.5) mu_draw_rect(ctx, mu_rect(textx + caretx, texty, 1, texth), color);
        mu_pop_clip_rect(ctx);
    } else {
        mu_draw_control_text(ctx, buf, r, MU_COLOR_TEXT, 0);
    }
    return res;
}

/* ---- 아이콘 버튼 + 툴팁 ---- */

static char g_tip[256];      /* 복사해 둠: TK()처럼 돌려 쓰는 버퍼에서 온 글자도 있으므로 */
static mu_Id g_tip_id;
static double g_tip_since;
static bool g_tip_seen;

/* 마우스가 id 위에 머물면 tip을 툴팁으로 */
static void TrackTip(mu_Context *ctx, mu_Id id, const char *tip) {
    if (!tip || ctx->hover != id) return;
    if (g_tip_id != id) {
        g_tip_id = id;
        g_tip_since = GetTime();
    }
    snprintf(g_tip, sizeof g_tip, "%s", tip);
    g_tip_seen = true;
}

void UITip(mu_Context *ctx, const char *tip) {
    TrackTip(ctx, ctx->last_id, tip);
}

static mu_Color g_saved[4];

void UIPushDisabled(mu_Context *ctx) {
    mu_Color *c = ctx->style->colors;
    g_saved[0] = c[MU_COLOR_TEXT];
    for (int i = 0; i < 3; i++) g_saved[1 + i] = c[MU_COLOR_BUTTON + i];
    c[MU_COLOR_TEXT].a = 80;
    c[MU_COLOR_BUTTONHOVER] = c[MU_COLOR_BUTTONFOCUS] = c[MU_COLOR_BUTTON];
    g_disabled = true;
}

void UIPopDisabled(mu_Context *ctx) {
    mu_Color *c = ctx->style->colors;
    c[MU_COLOR_TEXT] = g_saved[0];
    for (int i = 0; i < 3; i++) c[MU_COLOR_BUTTON + i] = g_saved[1 + i];
    g_disabled = false;
}

/* 켜진 버튼: 파란 띠에 흰 글자로 그리도록 스타일을 잠시 바꿈 */
static mu_Color g_sel_saved[4];

static void PushSel(mu_Context *ctx) {
    mu_Color *c = ctx->style->colors;
    for (int i = 0; i < 3; i++) g_sel_saved[i] = c[MU_COLOR_BUTTON + i];
    g_sel_saved[3] = c[MU_COLOR_TEXT];
    c[MU_COLOR_BUTTON]      = MUC(TH->sel);
    c[MU_COLOR_BUTTONHOVER] = MUC(TH->sel_hov);
    c[MU_COLOR_BUTTONFOCUS] = MUC(TH->sel_prs);
    mu_Color t = MUC(TH->sel_text);
    t.a = c[MU_COLOR_TEXT].a;   /* 흐린 버튼이면 같이 흐리게 */
    c[MU_COLOR_TEXT] = t;
    g_sel_frame = true;
}

static void PopSel(mu_Context *ctx) {
    mu_Color *c = ctx->style->colors;
    for (int i = 0; i < 3; i++) c[MU_COLOR_BUTTON + i] = g_sel_saved[i];
    c[MU_COLOR_TEXT] = g_sel_saved[3];
    g_sel_frame = false;
}

bool UIIconButton(mu_Context *ctx, int icon, const char *tip, bool active) {
    /* 켜진 상태는 파란 띠로 그림 */
    if (active) PushSel(ctx);
    bool clicked = mu_button_ex(ctx, NULL, icon, MU_OPT_ALIGNCENTER) != 0;
    if (active) PopSel(ctx);

    TrackTip(ctx, ctx->last_id, tip);
    return clicked;
}

bool UISwatchButton(mu_Context *ctx, Color c, const char *tip, bool active) {
    mu_Id id = mu_get_id(ctx, tip, (int)strlen(tip));
    mu_Rect r = mu_layout_next(ctx);
    mu_update_control(ctx, id, r, 0);
    bool clicked = ctx->mouse_pressed == MU_MOUSE_LEFT && ctx->focus == id;
    if (active) PushSel(ctx);
    ctx->draw_frame(ctx, r, ctx->hover == id ? MU_COLOR_BUTTONHOVER : MU_COLOR_BUTTON);
    if (active) PopSel(ctx);
    UISwatch(ctx, mu_rect(r.x + 7, r.y + 4, r.w - 14, r.h - 8), c);
    TrackTip(ctx, id, tip);
    return clicked;
}

/* 글자 버튼인데 켜진 상태를 강조색으로 보여줌 (형식/출력 고르기 등) */
bool UIToggleButton(mu_Context *ctx, const char *label, bool active) {
    if (active) PushSel(ctx);
    bool clicked = mu_button_ex(ctx, label, 0, MU_OPT_ALIGNCENTER) != 0;
    if (active) PopSel(ctx);
    return clicked;
}

void UITooltipBegin(void) {
    g_tip_seen = false;
}

void UITooltipDraw(void) {
    if (!g_tip_seen) { g_tip_id = 0; return; }
    if (GetTime() - g_tip_since < 0.35) return;

    Vector2 ts = FontMeasure(g_tip);
    Vector2 m = GetMousePosition();
    float w = ts.x + 12, h = ts.y + 8;
    float x = m.x + 14, y = m.y + 22;
    /* 화면 밖으로 나가지 않게 */
    if (x + w > GetScreenWidth()) x = GetScreenWidth() - w - 2;
    if (y + h > GetScreenHeight()) y = m.y - h - 6;
    FillRound((Rectangle){ x - PX, y - PX, w + PX * 2, h + PX * 2 }, TH->tip_border, 2);
    FillRound((Rectangle){ x, y, w, h }, TH->tip_bg, 1);
    FontDraw(g_tip, (Vector2){ x + 6, y + 4 }, TH->tip_text);
}

/* ---- raylib로 직접 그리는 버튼 (텍스처 모드 도구줄 등) ---- */

bool UIIconButtonRect(Rectangle r, int icon, const char *tip, bool active, bool blocked) {
    Vector2 m = GetMousePosition();
    bool hover = !blocked && CheckCollisionPointRec(m, r);
    DrawButtonRect(r, active, hover);
    UIDrawPixelIcon(icon, (mu_Rect){ (int)r.x, (int)r.y, (int)r.width, (int)r.height },
                    active ? TH->sel_text : TH->text);
    if (tip && hover) {
        /* microui id와 겹치지 않게 위치로 만든 id */
        mu_Id id = 0x80000000u ^ ((mu_Id)r.x << 12) ^ (mu_Id)r.y;
        if (g_tip_id != id) {
            g_tip_id = id;
            g_tip_since = GetTime();
        }
        snprintf(g_tip, sizeof g_tip, "%s", tip);
        g_tip_seen = true;
    }
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

bool UIButtonRect(Rectangle r, const char *label, bool active, bool blocked) {
    Vector2 m = GetMousePosition();
    bool hover = !blocked && CheckCollisionPointRec(m, r);
    DrawButtonRect(r, active, hover);
    Vector2 ts = FontMeasure(label);
    FontDraw(label, (Vector2){ r.x + (int)((r.width - ts.x) / 2), r.y + (int)((r.height - ts.y) / 2) },
             active ? TH->sel_text : TH->text);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

/* ---- 색 선택 ---- */

static float Clamp01(float v) {
    return v < 0 ? 0 : v > 1 ? 1 : v;
}

/* 누르고 있는 동안 rect 안에서의 상대 위치(0~1). 잡고 있지 않으면 false */
static bool DragArea(mu_Context *ctx, const char *name, mu_Rect r, float *u, float *v) {
    mu_Id id = mu_get_id(ctx, name, (int)strlen(name));
    mu_update_control(ctx, id, r, 0);
    if (ctx->focus != id || !(ctx->mouse_down & MU_MOUSE_LEFT)) return false;
    *u = Clamp01((float)(ctx->mouse_pos.x - r.x) / (float)(r.w - 1));
    *v = Clamp01((float)(ctx->mouse_pos.y - r.y) / (float)(r.h - 1));
    return true;
}

static void Marker(mu_Context *ctx, int x, int y) {
    mu_draw_box(ctx, mu_rect(x - 3, y - 3, 7, 7), MUC(TH->dark));
    mu_draw_box(ctx, mu_rect(x - 2, y - 2, 5, 5), mu_color(255, 255, 255, 255));
}

bool UIColorPicker(mu_Context *ctx, float *h, float *s, float *v, float *alpha) {
    bool changed = false;
    float u, w;
    Color hue = ColorFromHSVA(*h, 1, 1, 255);

    mu_layout_row(ctx, 2, (int[]){ 168, 22 }, 168);
    mu_Rect sv = mu_layout_next(ctx);
    if (DragArea(ctx, "sv", sv, &u, &w)) { *s = u; *v = 1 - w; changed = true; }
    mu_draw_icon(ctx, UI_GFX_SV, sv, mu_color(hue.r, hue.g, hue.b, 255));
    Marker(ctx, sv.x + (int)(*s * (sv.w - 1)), sv.y + (int)((1 - *v) * (sv.h - 1)));

    mu_Rect hr = mu_layout_next(ctx);
    if (DragArea(ctx, "hue", hr, &u, &w)) { *h = w * 359.9f; changed = true; }
    mu_draw_icon(ctx, UI_GFX_HUE, hr, mu_color(255, 255, 255, 255));
    Marker(ctx, hr.x + hr.w / 2, hr.y + (int)(*h / 360.0f * (hr.h - 1)));

    Color full = ColorFromHSVA(*h, *s, *v, 255);
    mu_layout_row(ctx, 1, (int[]){ 193 }, 16);
    mu_Rect ar = mu_layout_next(ctx);
    if (DragArea(ctx, "alpha", ar, &u, &w)) { *alpha = u; changed = true; }
    mu_draw_icon(ctx, UI_GFX_ALPHA, ar, mu_color(full.r, full.g, full.b, 255));
    Marker(ctx, ar.x + (int)(*alpha * (ar.w - 1)), ar.y + ar.h / 2);
    return changed;
}

void UISwatch(mu_Context *ctx, mu_Rect r, Color c) {
    mu_draw_icon(ctx, UI_GFX_SWATCH, r, mu_color(c.r, c.g, c.b, c.a));
}
