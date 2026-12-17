#ifndef FONT_H
#define FONT_H

#include <raylib.h>
#include <stdbool.h>

/* UI 글꼴: 한중일 글자가 되는 10px 도트 글꼴 (assets/fonts, OFL. 빌드할 때 실행 파일 안에 넣음).
   글자 그림은 쓰는 글자만 그때그때 만든다. 처음 보는 글자는 FontRequire로 모아 두었다가
   FontUpdate(그리기 밖, 프레임 시작)에서 한꺼번에 아틀라스를 다시 만든다.
   글꼴을 못 읽으면 raylib 기본 글꼴(영어만)로 그린다. */

#define FONT_SCALE 2        /* 글꼴 한 칸을 화면 몇 픽셀로 (도트 느낌을 위해 정수) */

void FontInit(void);        /* 창을 연 뒤 */
void FontShutdown(void);

/* 언어별 글자 모양 ("ja", "zh_hant"; NULL이면 기본 = 간체 모양). 바꾸면 아틀라스를 다시 만듦 */
void FontSetVariant(const char *variant);

/* text의 글자를 다음 FontUpdate에서 준비 (이미 있으면 아무것도 안 함) */
void FontRequire(const char *text);
/* 준비할 글자가 있으면 아틀라스를 다시 만든다. 그리는 중(BeginDrawing~EndDrawing)에는 부르지 말 것 */
void FontUpdate(void);

int FontLineHeight(void);                          /* 한 줄 높이 (화면 픽셀) */
int FontTextWidth(const char *text, int len);      /* len < 0이면 끝까지 */
Vector2 FontMeasure(const char *text);
/* pos는 글줄 칸의 왼쪽 위 (높이 FontLineHeight) */
void FontDraw(const char *text, Vector2 pos, Color c);

#endif
