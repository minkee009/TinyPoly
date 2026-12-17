#ifndef TINYPOLY_UI_THEME_H
#define TINYPOLY_UI_THEME_H

/* UI 색을 한곳에 모아 둠. 배경과 버튼은 보랏빛이 살짝 도는 어두운 회색,
   켜진 버튼은 노란 강조색 계열. 노란 강조색은 아이콘 점, 창 닫기 X(올림),
   툴팁·알림 테두리에 씀 */

#include <raylib.h>

#define THEME_RGB(r, g, b) { r, g, b, 255 }

/* 배경 */
#define THEME_CLEAR       THEME_RGB(12, 11, 18)     /* 창 뒤 빈 화면 */
#define THEME_PANEL       THEME_RGB(34, 32, 44)     /* 창 몸통, 상단 바 */
#define THEME_TOOLBAR     THEME_RGB(30, 28, 40)     /* 텍스처 도구줄, 팔레트 줄 */
#define THEME_CANVAS      THEME_RGB(22, 20, 30)     /* 텍스처 그리는 곳 뒤 */
#define THEME_DARK        THEME_RGB(20, 18, 28)     /* 툴팁·알림 속, 색 선택 표시 테두리 */

/* 버튼 (평소 / 올림 / 누름) */
#define THEME_BUTTON      THEME_RGB(60, 58, 78)
#define THEME_BUTTON_HOV  THEME_RGB(84, 80, 108)
#define THEME_BUTTON_PRS  THEME_RGB(110, 104, 140)
#define THEME_BUTTON_FLAT THEME_RGB(52, 50, 68)     /* raylib로 직접 그리는 버튼의 평소 색 */

/* 켜진 버튼 (평소 / 올림 / 누름): 노란 강조색 계열. 텍스처 도구줄은 평소 색만 씀 */
#define THEME_SEL         THEME_RGB(120, 104, 60)
#define THEME_SEL_HOV     THEME_RGB(146, 126, 70)
#define THEME_SEL_PRS     THEME_RGB(170, 146, 80)
#define THEME_CLOSE_HOV   THEME_RGB(255, 200, 60)   /* 창 닫기 X에 올렸을 때: 노란 강조색과 같음 */

/* 선 */
#define THEME_LINE        THEME_RGB(50, 48, 66)     /* 뷰 테두리 */
#define THEME_LINE_HI     THEME_RGB(120, 116, 150)  /* 올려 둔 뷰 테두리, 팔레트 + 칸 */
#define THEME_LINE_MID    THEME_RGB(90, 86, 110)    /* 텍스처 테두리 */

/* 강조색, 툴팁·알림 */
#define THEME_ACCENT      THEME_RGB(255, 200, 60)    /* 노란 강조색 (아이콘 점 등) */
#define THEME_TIP_BORDER  THEME_RGB(255, 200, 60)   /* 툴팁·알림 테두리: 노란 강조색과 같음 */
#define THEME_TIP_TEXT    THEME_RGB(240, 236, 228)

#endif
