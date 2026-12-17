#include "ui/panel_settings.h"
#include "ui/ui.h"
#include "ui/i18n.h"

void PanelSettings(App *a) {
    mu_Context *ctx = a->ui;
    bool closed;
    mu_Rect start = mu_rect(GetScreenWidth() - 250, TOPBAR_H + 30, 230, 196);
    if (!UIBeginWindow(ctx, T(S_SETTINGS), start, MU_OPT_NORESIZE | MU_OPT_NOSCROLL, &closed)) {
        if (closed) a->show_settings = 0;
        return;
    }

    /* 언어: 지구본 + "언어", 아래에 각 언어를 그 언어로 쓴 이름 (어느 언어로 되어 있어도 찾을 수 있게) */
    mu_layout_row(ctx, 2, (int[]){ 26, -1 }, 0);
    mu_draw_icon(ctx, UI_ICON_GLOBE, mu_layout_next(ctx), ctx->style->colors[MU_COLOR_TEXT]);
    mu_label(ctx, T(S_LANGUAGE));
    mu_layout_row(ctx, 1, (int[]){ -1 }, 0);
    Lang cur = I18nLang();
    for (int i = 0; i < LANG_COUNT; i++)
        if (UIToggleButton(ctx, LangName((Lang)i), cur == (Lang)i) && cur != (Lang)i) AppSetLanguage(a, (Lang)i);

    UIEndWindow(ctx);
}
