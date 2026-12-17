#ifndef TINYPOLY_UI_THEME_H
#define TINYPOLY_UI_THEME_H

/* UI 색을 한곳에 모아 둠. 배경과 버튼은 스틸 블루 쪽으로 살짝 푸른 회색,
   창 UI에서 켜진 버튼은 스틸 블루. 노란 강조색은 아이콘 점, 툴팁·알림 테두리, 텍스처 도구줄에서 그대로 씀 */

#include <raylib.h>

#define THEME_RGB(r, g, b) { r, g, b, 255 }

/* 배경 */
#define THEME_CLEAR       THEME_RGB(11, 14, 18)     /* 창 뒤 빈 화면 */
#define THEME_PANEL       THEME_RGB(32, 36, 44)     /* 창 몸통, 상단 바 */
#define THEME_TOOLBAR     THEME_RGB(28, 32, 40)     /* 텍스처 도구줄, 팔레트 줄 */
#define THEME_CANVAS      THEME_RGB(20, 24, 30)     /* 텍스처 그리는 곳 뒤 */
#define THEME_DARK        THEME_RGB(18, 22, 28)     /* 툴팁·알림 속, 색 선택 표시 테두리 */

/* 버튼 (평소 / 올림 / 누름) */
#define THEME_BUTTON      THEME_RGB(58, 65, 78)
#define THEME_BUTTON_HOV  THEME_RGB(80, 90, 108)
#define THEME_BUTTON_PRS  THEME_RGB(104, 117, 140)
#define THEME_BUTTON_FLAT THEME_RGB(50, 57, 68)     /* raylib로 직접 그리는 버튼의 평소 색 */

/* 창 UI에서 켜진 버튼 (평소 / 올림 / 누름): 스틸 블루 */
#define THEME_SEL         THEME_RGB(58, 92, 150)
#define THEME_SEL_HOV     THEME_RGB(71, 112, 183)
#define THEME_SEL_PRS     THEME_RGB(82, 131, 213)

/* 텍스처 도구줄에서 켜진 버튼: 노란 강조색 계열 */
#define THEME_TOOL_ON     THEME_RGB(120, 104, 60)

/* 선 */
#define THEME_LINE        THEME_RGB(48, 55, 66)     /* 뷰 테두리 */
#define THEME_LINE_HI     THEME_RGB(116, 129, 150)  /* 올려 둔 뷰 테두리, 팔레트 + 칸 */
#define THEME_LINE_MID    THEME_RGB(86, 95, 110)    /* 텍스처 테두리 */

/* 강조색과 글자 */
#define THEME_ACCENT      THEME_RGB(255, 200, 60)
#define THEME_TIP_TEXT    THEME_RGB(240, 236, 228)

#endif
