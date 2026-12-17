#include "app/window.h"
#include <raylib.h>

/* 앱 아이콘: 쿼터뷰로 본 도트 목각 자동차 (32x32).
   tools/make_icon.py가 이 그림과 IconColor()의 색을 읽어 Windows exe 아이콘(assets/icon.ico)과
   README 그림(docs/icon.png)을 만든다. 그림이나 색을 바꾸면 스크립트를 다시 돌릴 것.
   K: 테두리, C: 지붕, T: 보닛·트렁크 윗면, L: 옆면, R: 앞면, G: 바퀴를 판 홈, .: 투명 */
#define ICON_SIZE 32
static const char *const ICON_ART[ICON_SIZE] = {
    /* ICON_ART_BEGIN */
    "................................",
    "................................",
    "................................",
    "...........KKKK.................",
    ".........KKCCCCKK...............",
    ".......KKCCCCCCCCKK.............",
    ".....KKCCCCCCCCCCCCKK...........",
    ".....KLCCCCCCCCCCCCCCKK.........",
    "...KKLLLLCCCCCCCCCCCCCCK........",
    ".KKTTLLLLLLCCCCCCCCCCRRK........",
    "KTTTTLLLLLLLLCCCCCCRRRRK........",
    "KLLTTLLLLLLLLLLCCRRRRRRK........",
    "KLLLLLLLLLLLLLLLRRRRRRRK........",
    "KLLLLLLLLLLLLLLLRRRRRRRK........",
    "KLLLLLLLLLLLLLLLRRRRRRRTK.......",
    "KLLLLLLLLLLLLLLLRRRRRTTTTKK.....",
    "KLLGGGGLLLLLLLLLRRRTTTTTTTTKK...",
    ".KGLLLLGLLLLLLLLRTTTTTTTTTTTTKK.",
    "..KLGGLGLLLLLLLLLTTTTTTTTTTTTTTK",
    "..KLGGLGLLLLLLLLLLLTTTTTTTTTTRRK",
    "..KLLLLKKLLLLLLLLLLLLTTTTTTRRRRK",
    "...KKKK..KKLLLLLLLLLLLLTTRRRRRRK",
    "...........KKLLLLLLLLLLLRRRRRRRK",
    ".............KKLLGGGGLLLRRRRRRRK",
    "...............KGLLLLGLLRRRRRRRK",
    "................KLGGLGLLRRRRRKK.",
    "................KLGGLGLLRRRKK...",
    "................KLLLLKKLRKK.....",
    ".................KKKK..KK.......",
    "................................",
    "................................",
    "................................",
    /* ICON_ART_END */
};

static Color IconColor(char ch) {
    switch (ch) {
    /* ICON_COLORS_BEGIN */
    case 'K': return (Color){ 24, 20, 36, 255 };
    case 'C': return (Color){ 246, 206, 140, 255 };
    case 'T': return (Color){ 236, 186, 112, 255 };
    case 'L': return (Color){ 206, 142, 76, 255 };
    case 'R': return (Color){ 146, 92, 52, 255 };
    case 'G': return (Color){ 150, 96, 50, 255 };
    /* ICON_COLORS_END */
    default:  return (Color){ 0, 0, 0, 0 };
    }
}

void WindowSetIcon(void) {
    /* 그림 그대로 32x32 창 아이콘 (macOS는 창 아이콘이 없어서 무시됨) */
    Image img = GenImageColor(ICON_SIZE, ICON_SIZE, BLANK);
    for (int y = 0; y < ICON_SIZE; y++)
        for (int x = 0; x < ICON_SIZE; x++)
            ImageDrawPixel(&img, x, y, IconColor(ICON_ART[y][x]));
    SetWindowIcon(img);
    UnloadImage(img);
}
