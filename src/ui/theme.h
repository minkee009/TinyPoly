#ifndef TINYPOLY_UI_THEME_H
#define TINYPOLY_UI_THEME_H

/* UI 색을 한곳에 모아 둠. 휴대용 게임기 메뉴 같은 실버 계열로 라이트와 다크 두 벌.
   버튼·바·창 제목줄은 위아래 두 칸 띠(위가 밝음)로 칠해서 도트식 광택을 냄.
   켜진 버튼은 파란 띠, 아이콘의 강조 점은 주황. 색은 theme.c에 있고 TH로 읽는다 */

#include <raylib.h>

typedef enum { THEME_LIGHT, THEME_DARK, THEME_COUNT } ThemeKind;

typedef struct {
    /* 배경 */
    Color clear;        /* 창 뒤 빈 화면 */
    Color panel;        /* 창 몸통 */
    Color toolbar;      /* 텍스처 도구줄, 팔레트 줄 */
    Color canvas;       /* 텍스처 그리는 곳 뒤 */
    Color dark;         /* 색 선택 표시 테두리 등 진한 선 */
    /* 띠 두 칸 (위 / 아래): 상단 바, 창 제목줄 */
    Color bar_top, bar_bot, bar_line;
    Color title_top, title_bot;
    /* 버튼 (평소 / 올림 / 누름): 위 띠와 아래 띠(_lo), 테두리 */
    Color button, button_lo, button_hov, button_hov_lo, button_prs, button_prs_lo;
    Color button_edge, hover_edge;
    /* 켜진 버튼: 파란 띠 */
    Color sel, sel_lo, sel_hov, sel_hov_lo, sel_prs, sel_prs_lo, sel_edge, sel_text;
    /* 입력칸, 스크롤바 */
    Color field, field_edge, scroll, scroll_thumb;
    /* 선 */
    Color window_edge;  /* 창 테두리 */
    Color line;         /* 뷰 테두리 */
    Color line_hi;      /* 올려 둔 뷰 테두리 */
    Color line_mid;     /* 텍스처 테두리, 팔레트 + 칸 */
    /* 글자 */
    Color text, text_dim, title_text;
    /* 강조색, 툴팁·알림, 뷰 이름 딱지 */
    Color accent;       /* 주황 강조색 (아이콘 점) */
    Color close_hov;    /* 창 닫기 X에 올렸을 때 */
    Color tip_border, tip_bg, tip_text;
    Color chip, chip_text;
    Color view_bg;      /* 뷰 배경 (장면 배경색이 기본값일 때) */
} Theme;

extern const Theme *TH;            /* 지금 테마 */
void ThemeSet(ThemeKind k);
ThemeKind ThemeKindNow(void);
const char *ThemeCode(ThemeKind k);         /* 설정 파일에 쓰는 이름: "light", "dark" */
ThemeKind ThemeFromCode(const char *code);  /* 모르는 이름이면 THEME_LIGHT */

#endif
