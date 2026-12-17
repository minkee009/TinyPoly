#include "ui/theme.h"
#include <string.h>

#define RGB(r, g, b) { r, g, b, 255 }

static const Theme THEMES[THEME_COUNT] = {
    [THEME_LIGHT] = {
        .clear = RGB(213, 218, 224), .panel = RGB(237, 240, 243), .toolbar = RGB(226, 230, 235),
        .canvas = RGB(185, 192, 200), .dark = RGB(43, 49, 57),
        .bar_top = RGB(248, 249, 251), .bar_bot = RGB(226, 230, 235), .bar_line = RGB(94, 102, 112),
        .title_top = RGB(124, 133, 143), .title_bot = RGB(105, 114, 124),
        .button = RGB(255, 255, 255), .button_lo = RGB(227, 231, 236),
        .button_hov = RGB(255, 255, 255), .button_hov_lo = RGB(236, 242, 248),
        .button_prs = RGB(221, 226, 232), .button_prs_lo = RGB(205, 211, 218),
        .button_edge = RGB(115, 123, 134), .hover_edge = RGB(58, 155, 234),
        .sel = RGB(127, 190, 241), .sel_lo = RGB(58, 155, 234),
        .sel_hov = RGB(150, 204, 246), .sel_hov_lo = RGB(80, 170, 240),
        .sel_prs = RGB(100, 172, 232), .sel_prs_lo = RGB(44, 134, 214),
        .sel_edge = RGB(31, 95, 158), .sel_text = RGB(255, 255, 255),
        .field = RGB(255, 255, 255), .field_edge = RGB(154, 162, 172),
        .scroll = RGB(220, 224, 229), .scroll_thumb = RGB(154, 162, 172),
        .window_edge = RGB(74, 81, 90), .line = RGB(94, 102, 112), .line_hi = RGB(58, 155, 234),
        .line_mid = RGB(94, 102, 112),
        .text = RGB(43, 49, 57), .text_dim = RGB(94, 102, 112), .title_text = RGB(255, 255, 255),
        .accent = RGB(240, 150, 58), .close_hov = RGB(255, 196, 120),
        .tip_border = RGB(74, 81, 90), .tip_bg = RGB(255, 255, 255), .tip_text = RGB(43, 49, 57),
        .chip = RGB(94, 102, 112), .chip_text = RGB(255, 255, 255),
        .view_bg = RGB(244, 246, 248),
    },
    /* 같은 모양을 어두운 회색으로: 띠는 위가 밝고, 테두리는 거의 검정 */
    [THEME_DARK] = {
        .clear = RGB(18, 20, 24), .panel = RGB(38, 42, 49), .toolbar = RGB(46, 50, 57),
        .canvas = RGB(26, 29, 34), .dark = RGB(15, 17, 20),
        .bar_top = RGB(60, 65, 73), .bar_bot = RGB(46, 50, 57), .bar_line = RGB(12, 13, 16),
        .title_top = RGB(78, 85, 95), .title_bot = RGB(62, 68, 77),
        .button = RGB(82, 89, 99), .button_lo = RGB(62, 67, 75),
        .button_hov = RGB(96, 104, 115), .button_hov_lo = RGB(72, 78, 87),
        .button_prs = RGB(50, 55, 62), .button_prs_lo = RGB(42, 46, 52),
        .button_edge = RGB(16, 18, 22), .hover_edge = RGB(80, 170, 240),
        .sel = RGB(96, 172, 238), .sel_lo = RGB(44, 128, 208),
        .sel_hov = RGB(118, 186, 244), .sel_hov_lo = RGB(60, 142, 222),
        .sel_prs = RGB(72, 150, 220), .sel_prs_lo = RGB(34, 108, 186),
        .sel_edge = RGB(10, 44, 80), .sel_text = RGB(255, 255, 255),
        .field = RGB(26, 29, 34), .field_edge = RGB(78, 85, 95),
        .scroll = RGB(30, 33, 38), .scroll_thumb = RGB(89, 97, 108),
        .window_edge = RGB(10, 11, 14), .line = RGB(12, 13, 16), .line_hi = RGB(80, 170, 240),
        .line_mid = RGB(89, 97, 108),
        .text = RGB(230, 233, 237), .text_dim = RGB(154, 162, 172), .title_text = RGB(255, 255, 255),
        .accent = RGB(240, 150, 58), .close_hov = RGB(255, 196, 120),
        .tip_border = RGB(120, 128, 138), .tip_bg = RGB(26, 29, 34), .tip_text = RGB(230, 233, 237),
        .chip = RGB(62, 68, 77), .chip_text = RGB(255, 255, 255),
        .view_bg = RGB(42, 46, 84),
    },
};

static ThemeKind g_kind = THEME_LIGHT;
const Theme *TH = &THEMES[THEME_LIGHT];

void ThemeSet(ThemeKind k) {
    if (k < 0 || k >= THEME_COUNT) k = THEME_LIGHT;
    g_kind = k;
    TH = &THEMES[k];
}

ThemeKind ThemeKindNow(void) {
    return g_kind;
}

const char *ThemeCode(ThemeKind k) {
    return k == THEME_DARK ? "dark" : "light";
}

ThemeKind ThemeFromCode(const char *code) {
    return code && !strcmp(code, "dark") ? THEME_DARK : THEME_LIGHT;
}
