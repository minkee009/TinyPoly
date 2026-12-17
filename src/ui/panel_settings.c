#include "ui/panel_settings.h"
#include "ui/ui.h"
#include "ui/i18n.h"
#include "ui/theme.h"

void PanelSettings(App *a) {
    mu_Context *ctx = a->ui;
    bool closed;
    mu_Rect start = mu_rect(GetScreenWidth() - 250, TOPBAR_H + 30, 230, 226);
    if (!UIBeginWindow(ctx, T(S_SETTINGS), start, MU_OPT_NORESIZE | MU_OPT_NOSCROLL, &closed)) {
        if (closed) a->show_settings = 0;
        return;
    }

    /* 테마: 해(밝게) / 달(어둡게) 아이콘 버튼. 글자는 툴팁으로 */
    mu_layout_row(ctx, 2, (int[]){ 109, -1 }, 22);
    ThemeKind th = ThemeKindNow();
    if (UIIconButton(ctx, UI_ICON_SUN, T(S_THEME_LIGHT), th == THEME_LIGHT) && th != THEME_LIGHT) AppSetTheme(a, THEME_LIGHT);
    if (UIIconButton(ctx, UI_ICON_MOON, T(S_THEME_DARK), th == THEME_DARK) && th != THEME_DARK) AppSetTheme(a, THEME_DARK);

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
