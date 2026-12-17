#ifndef UI_ICONS_H
#define UI_ICONS_H

#include "ui/ui.h"

/* 도트 아이콘 그림 (UI_ICON_FOLDER ~ UI_ICON_END-1)을 rect 가운데에 그림.
   그림 칸 하나는 UI_FONT_SCALE 픽셀. X는 c, A는 강조색 */
void UIDrawPixelIcon(int id, mu_Rect rect, Color c);

#endif
