#include "ui/panels.h"
#include "core/io.h"
#include "model/model.h"
#include "app/project.h"
#include "core/texture.h"
#include "ui/ui.h"
#include "ui/font.h"
#include "ui/i18n.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

void PanelTopbar(App *a) {
    mu_Context *ctx = a->ui;
    mu_Container *cnt = mu_get_container(ctx, "top");
    cnt->rect = mu_rect(0, 0, GetScreenWidth(), TOPBAR_H);
    /* 배경은 화면 끝까지 붙도록 AppDraw에서 네모로 칠함 (둥근 모서리 없이) */
    if (!mu_begin_window_ex(ctx, "top", cnt->rect,
                            MU_OPT_NOTITLE | MU_OPT_NORESIZE | MU_OPT_NOCLOSE | MU_OPT_NOSCROLL | MU_OPT_NOFRAME))
        return;
    /* [파일]  ·  [모델][텍스처]  ·  [추가][되돌리기][다시]  ·  [프로젝트][렌더][음영]  파일 이름  [설정]
       빈 칸(label "")으로 묶음 사이를 띄운다 */
    const int B = 34, GAP = 22, sp = ctx->style->spacing;
    mu_layout_row(ctx, 15, (int[]){ B, GAP, B, B, GAP, B, B, B, GAP, B, B, B, 12, -(B + sp + 4), B }, 22);
    if (UIIconButton(ctx, UI_ICON_FOLDER, T(S_FILE), a->menu == MENU_FILE)) AppOpenMenu(a, MENU_FILE);
    mu_label(ctx, "");
    if (UIIconButton(ctx, UI_ICON_CUBE, TK(S_MODEL_MODE, "tab"), a->mode == MODE_MODEL)) a->mode = MODE_MODEL;
    if (UIIconButton(ctx, UI_ICON_BRUSH, TK(S_TEXTURE_MODE, "tab"), a->mode == MODE_TEXTURE)) a->mode = MODE_TEXTURE;
    mu_label(ctx, "");
    if (UIIconButton(ctx, UI_ICON_PLUS, T(S_ADD_MESH), a->menu == MENU_ADD)) {
        a->add_at = (Vector3){ 0 };
        a->add_up = (Vector3){ 0, 1, 0 };
        AppOpenMenu(a, MENU_ADD);
    }
    if (UIIconButton(ctx, UI_ICON_UNDO, TK(S_UNDO, "ctrl+z"), false)) AppUndo(a);
    if (UIIconButton(ctx, UI_ICON_REDO, TK(S_REDO, "ctrl+y"), false)) AppRedo(a);
    mu_label(ctx, "");
    if (UIIconButton(ctx, UI_ICON_LIST, TK(S_PROJECT, "O"), a->show_overview)) a->show_overview = !a->show_overview;
    static const int rm_icon[RENDER_COUNT] = { UI_ICON_RENDER_TEX, UI_ICON_RENDER_COLOR, UI_ICON_RENDER_WIRE };
    static const StrId rm_tip[RENDER_COUNT] = { S_RENDER_TEX, S_RENDER_COLOR, S_RENDER_WIRE };
    if (UIIconButton(ctx, rm_icon[a->render_mode], TK(rm_tip[a->render_mode], "M"), false))
        a->render_mode = (a->render_mode + 1) % RENDER_COUNT;
    if (UIIconButton(ctx, UI_ICON_SHADE, TK(a->shading ? S_SHADING_ON : S_SHADING_OFF, "L"), a->shading))
        a->shading = !a->shading;
    mu_label(ctx, "");
    char buf[300];
    snprintf(buf, sizeof buf, "%s%s", GetFileName(a->path), a->dirty ? " *" : "");   /* 전체 경로는 창 제목에 */
    mu_label(ctx, buf);
    if (UIIconButton(ctx, UI_ICON_GEAR, T(S_SETTINGS), a->show_settings)) a->show_settings = !a->show_settings;
    mu_end_window(ctx);
}

/* 왼쪽은 무엇을 골랐는지, 그다음 동작, 구분선 뒤는 설정 (우클릭 메뉴와 같은 기능) */
void PanelSelectionBar(App *a, int *top) {
    mu_Context *ctx = a->ui;
    Object *o = AppActive(a);
    if (!o) return;
    int nf = ObjCountSelected(o, true), nv = ObjCountSelected(o, false);

    char label[48];
    if (nf) snprintf(label, sizeof label, T(nf == 1 ? S_N_FACE_1 : S_N_FACES), nf);
    else if (nv) snprintf(label, sizeof label, T(nv == 1 ? S_N_VERT_1 : S_N_VERTS), nv);
    else {
        /* 이름은 16바이트까지, utf-8 글자 중간에서 자르지 않게 */
        int n = (int)strlen(o->name);
        if (n > 16) for (n = 16; n > 0 && (o->name[n] & 0xC0) == 0x80; n--) {}
        snprintf(label, sizeof label, "%.*s", n, o->name);
    }
    const int B = 34, SEP = 9, L = ctx->text_width(NULL, label, -1) + 14;
    const int sp = ctx->style->spacing, pad = ctx->style->padding;
    int w = nf ? L + B * 4 + SEP + sp * 5 : L + B * 3 + sp * 3;
    w += pad * 2;
    int h = 22 + pad * 2;
    mu_Container *cnt = mu_get_container(ctx, "selection");
    cnt->rect = mu_rect((GetScreenWidth() - w) / 2, GetScreenHeight() - h - 14, w, h);
    *top = cnt->rect.y;
    if (!mu_begin_window_ex(ctx, "selection", cnt->rect,
                            MU_OPT_NOTITLE | MU_OPT_NORESIZE | MU_OPT_NOCLOSE | MU_OPT_NOSCROLL))
        return;
    if (nf) {
        mu_layout_row(ctx, 6, (int[]){ L, B, B, SEP, B, B }, 22);
        mu_label(ctx, label);
        if (UIIconButton(ctx, UI_ICON_EXTRUDE, TK(S_EXTRUDE, "E"), false)) ModelExtrude(a);
        if (UIIconButton(ctx, UI_ICON_DEL_FACE, TK(S_DELETE_FACE, "X"), false)) ModelDeleteFaces(a);
        mu_Rect r = mu_layout_next(ctx);
        mu_draw_rect(ctx, mu_rect(r.x + r.w / 2 - 1, r.y + 3, 2, r.h - 6), mu_color(84, 80, 108, 255));
        o = AppActive(a);
        Face *f = o ? ObjFirstSelectedFace(o) : NULL;
        if (f && UISwatchButton(ctx, f->color, T(S_TIP_FACE_COLOR), a->menu == MENU_FACECOLOR))
            AppOpenMenu(a, MENU_FACECOLOR);
        if (UIIconButton(ctx, UI_ICON_MORE, TK(S_TIP_FACE_OPTS, "F"), a->menu == MENU_FACEOPTS))
            AppOpenMenu(a, MENU_FACEOPTS);
    } else if (nv) {
        mu_layout_row(ctx, 4, (int[]){ L, B, B, B }, 22);
        mu_label(ctx, label);
        if (nv < 2) UIPushDisabled(ctx);
        bool merge = UIIconButton(ctx, UI_ICON_MERGE, T(nv < 2 ? S_MERGE_NEED : S_MERGE_VERTS), false);
        if (nv < 2) UIPopDisabled(ctx);
        else if (merge) ModelMerge(a);
        if (UIIconButton(ctx, UI_ICON_SNAP, T(S_SNAP), false)) ModelSnap(a);
        if (UIIconButton(ctx, UI_ICON_DEL_VERT, TK(S_DELETE_VERT, "del"), false)) ModelDeleteVerts(a);
    } else {
        mu_layout_row(ctx, 4, (int[]){ L, B, B, B }, 22);
        mu_label(ctx, label);
        if (UIIconButton(ctx, UI_ICON_CENTER, T(S_CENTER_ORIGIN), false)) ModelCenterOrigin(a);
        if (UIIconButton(ctx, UI_ICON_CLONE, T(S_CLONE_MESH), false)) ModelClone(a);
        if (UIIconButton(ctx, UI_ICON_TRASH, TK(S_DELETE_MESH, "ctrl+x"), false)) ModelDeleteMesh(a);
    }
    mu_end_window(ctx);
}

void PanelOverview(App *a) {
    mu_Context *ctx = a->ui;
    bool closed;
    if (!UIBeginWindow(ctx, TK(S_PROJECT, "O"), mu_rect(GetScreenWidth() - 320, TOPBAR_H + 30, 300, 420), 0, &closed)) {
        if (closed) a->show_overview = 0;
        return;
    }
    Scene *s = &a->scene;
    static double last_click;
    static int last_idx = -1;
    int del_idx = -1;   /* 목록을 다 그린 뒤에 지움 */
    for (int i = 0; i < s->count; i++) {
        Object *o = &s->objs[i];
        mu_push_id(ctx, &i, sizeof i);
        mu_layout_row(ctx, 4, (int[]){ 30, 30, -34, -1 }, 0);
        if (UIIconButton(ctx, o->hidden ? UI_ICON_EYE_OFF : UI_ICON_EYE,
                           T(o->hidden ? S_TIP_HIDDEN : S_TIP_VISIBLE), false)) {
            AppMark(a);
            s->objs[i].hidden = !s->objs[i].hidden;
        }
        o = &s->objs[i];
        if (UIIconButton(ctx, o->locked ? UI_ICON_LOCK : UI_ICON_UNLOCK,
                           T(o->locked ? S_TIP_LOCKED : S_TIP_UNLOCKED), o->locked)) {
            AppMark(a);
            s->objs[i].locked = !s->objs[i].locked;
        }
        o = &s->objs[i];
        if (a->rename_idx == i) {
            int res = UITextbox(ctx, o->name, sizeof o->name);
            if (res & MU_RES_CHANGE) a->dirty = true;
            if (res & MU_RES_SUBMIT) a->rename_idx = -1;
        } else {
            char label[48];
            snprintf(label, sizeof label, i == s->active ? "> %s" : "%s", o->name);
            if (mu_button_ex(ctx, label, 0, 0)) {
                /* 더블클릭: 이름 바꾸기 */
                if (last_idx == i && GetTime() - last_click < 0.4) a->rename_idx = i;
                last_idx = i;
                last_click = GetTime();
                AppSelectMesh(a, i);
            }
            /* 우클릭: 그 메쉬를 고르고 메쉬 메뉴 */
            if (ctx->mouse_pressed == MU_MOUSE_RIGHT && mu_mouse_over(ctx, ctx->last_rect)) {
                if (i != s->active) AppSelectMesh(a, i);
                AppOpenMenu(a, MENU_MESH);
            }
        }
        if (UIIconButton(ctx, UI_ICON_TRASH, T(S_DELETE_MESH), false)) del_idx = i;
        mu_pop_id(ctx);
    }
    if (del_idx >= 0) {
        if (del_idx != s->active) AppSelectMesh(a, del_idx);
        a->rename_idx = -1;
        ModelDeleteMesh(a);
    }
    mu_layout_row(ctx, 1, (int[]){ -1 }, 0);
    if (UIIconButton(ctx, UI_ICON_PLUS, T(S_ADD_MESH), a->menu == MENU_ADD)) {
        a->add_at = (Vector3){ 0 };
        a->add_up = (Vector3){ 0, 1, 0 };
        AppOpenMenu(a, MENU_ADD);
    }
    UIEndWindow(ctx);
}

void PanelColor(App *a) {
    mu_Context *ctx = a->ui;
    bool closed;
    if (!UIBeginWindow(ctx, TK(S_COLOR, "P"), mu_rect(GetScreenWidth() / 2 - 112, TOPBAR_H + 40, 225, 372),
                         MU_OPT_NORESIZE, &closed)) {
        if (closed) a->show_color = 0;
        return;
    }
    Scene *sc = &a->scene;
    Color *target = a->pick_target ? &a->color2 : &a->color;

    /* 바깥에서 색이 바뀌면(스포이드, 팔레트 클릭) HSV를 다시 맞춤. 회색이면 색상(h)은 유지 */
    static float h, s, v, al;
    static Color synced;
    static bool init;
    if (!init || !ColorEq(*target, synced)) {
        float hh;
        ColorGetHSV(*target, &hh, &s, &v);
        if (s > 0 || !init) h = hh;
        al = target->a / 255.0f;
        synced = *target;
        init = true;
    }

    mu_layout_row(ctx, 2, (int[]){ 101, -1 }, 0);
    if (UIToggleButton(ctx, T(S_COLOR1), a->pick_target == 0)) a->pick_target = 0;
    if (UIToggleButton(ctx, T(S_COLOR2), a->pick_target == 1)) a->pick_target = 1;
    target = a->pick_target ? &a->color2 : &a->color;

    if (UIColorPicker(ctx, &h, &s, &v, &al)) {
        *target = ColorFromHSVA(h, s, v, (unsigned char)lroundf(al * 255));
        synced = *target;
    }

    /* 미리보기 + 16진수 (RRGGBB 또는 RRGGBBAA) */
    static char hex[12];
    static bool hex_active;
    if (!hex_active) snprintf(hex, sizeof hex, "%02X%02X%02X%02X", target->r, target->g, target->b, target->a);
    mu_layout_row(ctx, 2, (int[]){ 40, -1 }, 24);
    UISwatch(ctx, mu_layout_next(ctx), *target);
    int res = UITextbox(ctx, hex, sizeof hex);
    hex_active = ctx->focus == ctx->last_id;
    if (res & MU_RES_CHANGE) {
        unsigned int r, g, b, al8 = 255;
        size_t len = strlen(hex);
        if ((len == 6 && sscanf(hex, "%2x%2x%2x", &r, &g, &b) == 3) ||
            (len == 8 && sscanf(hex, "%2x%2x%2x%2x", &r, &g, &b, &al8) == 4))
            *target = (Color){ (unsigned char)r, (unsigned char)g, (unsigned char)b, (unsigned char)al8 };
    }

    /* 팔레트 관리 */
    bool has_sel = a->pal_sel >= 0 && a->pal_sel < sc->npalette;
    mu_layout_row(ctx, 1, (int[]){ -1 }, 0);
    mu_label(ctx, T(has_sel ? S_PALETTE_SEL : S_PALETTE));
    mu_layout_row(ctx, 3, (int[]){ 66, 66, -1 }, 0);
    if (UIIconButton(ctx, UI_ICON_PLUS, T(S_PAL_ADD), false) && sc->npalette < MAX_PALETTE) {
        AppMark(a);
        sc->palette[sc->npalette++] = *target;
        a->pal_sel = sc->npalette - 1;
    }
    if (!has_sel) UIPushDisabled(ctx);
    bool set = UISwatchButton(ctx, *target, T(S_PAL_SET), false);
    bool del = UIIconButton(ctx, UI_ICON_TRASH, T(S_PAL_DEL), false);
    if (!has_sel) UIPopDisabled(ctx);
    if (set && has_sel) {
        AppMark(a);
        sc->palette[a->pal_sel] = *target;
    }
    if (del && has_sel) {
        AppMark(a);
        memmove(&sc->palette[a->pal_sel], &sc->palette[a->pal_sel + 1], sizeof(Color) * (size_t)(sc->npalette - a->pal_sel - 1));
        sc->npalette--;
        a->pal_sel = -1;
    }
    mu_layout_row(ctx, 2, (int[]){ 101, -1 }, 0);
    if (mu_button_ex(ctx, "1 \xe2\x87\x84 2", 0, MU_OPT_ALIGNCENTER)) { Color t = a->color; a->color = a->color2; a->color2 = t; }
    UITip(ctx, TK(S_SWAP, "X"));
    if (mu_button(ctx, T(S_BG_COLOR))) {
        AppMark(a);
        sc->bg = (Color){ target->r, target->g, target->b, 255 };
    }
    UIEndWindow(ctx);
}

void PanelExport(App *a) {
    mu_Context *ctx = a->ui;
    int W = GetScreenWidth(), H = GetScreenHeight();
    bool closed;
    if (!UIBeginWindow(ctx, T(S_EXPORT), mu_rect(W / 2 - 200, H / 2 - 145, 400, 290), MU_OPT_NORESIZE, &closed)) {
        if (closed) a->show_export = 0;
        return;
    }
    mu_layout_row(ctx, 1, (int[]){ -1 }, 0);
    mu_label(ctx, T(S_3D_FILE));
    mu_layout_row(ctx, 3, (int[]){ 120, 120, -1 }, 0);
    static const char *formats[EXPORT_FORMAT_COUNT] = { "obj + mtl", "gltf", "glb" };
    for (int i = 0; i < EXPORT_FORMAT_COUNT; i++)
        if (UIToggleButton(ctx, formats[i], a->exp_format == i)) a->exp_format = i;

    mu_layout_row(ctx, 1, (int[]){ -1 }, 0);
    mu_label(ctx, T(S_SAVE_AS_LABEL));
    mu_layout_row(ctx, 2, (int[]){ 182, -1 }, 0);
    if (UIToggleButton(ctx, T(S_FOLDER), !a->exp_zip)) a->exp_zip = 0;
    if (UIToggleButton(ctx, "zip", a->exp_zip)) a->exp_zip = 1;

    /* 무엇이 만들어지는지 미리 보여줌 */
    char base[96], names[4][96];
    snprintf(base, sizeof base, "%s", GetFileNameWithoutExt(a->path));
    int n = ExportFileNames((ExportFormat)a->exp_format, base, names, 4);
    mu_layout_row(ctx, 1, (int[]){ -1 }, 0);
    mu_label(ctx, T(S_CREATES));
    char line[400];
    snprintf(line, sizeof line, a->exp_zip ? "  %s.zip" : "  %s/", base);
    mu_label(ctx, line);
    for (int i = 0; i < n; i++) {
        snprintf(line, sizeof line, "      %s", names[i]);
        mu_label(ctx, line);
    }
    snprintf(line, sizeof line, "  %s", T(a->exp_format == EXPORT_GLB ? S_GLB_NOTE : S_PNG_NOTE));
    mu_label(ctx, line);

    mu_layout_row(ctx, 2, (int[]){ 182, -1 }, 0);
    if (mu_button(ctx, T(S_EXPORT_DOTS))) ProjectExport(a);
    if (mu_button(ctx, T(S_CANCEL))) a->show_export = 0;
    UIEndWindow(ctx);
}

/* 왼쪽 아래에 잠깐 떴다 사라짐 */
void PanelToast(const App *a) {
    if (!a->msg[0] || GetTime() - a->msg_time > 3.0) return;
    Vector2 ts = FontMeasure(a->msg);
    Rectangle r = { 10, GetScreenHeight() - ts.y - 22, ts.x + 16, ts.y + 10 };
    UIFillRound((Rectangle){ r.x - 2, r.y - 2, r.width + 4, r.height + 4 }, (Color){ 255, 200, 60, 255 });
    UIFillRound(r, (Color){ 20, 18, 28, 255 });
    FontDraw(a->msg, (Vector2){ r.x + 8, r.y + 5 }, (Color){ 240, 236, 228, 255 });
}
