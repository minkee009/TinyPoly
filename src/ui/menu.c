#include "ui/menu.h"
#include "model/model.h"
#include "paint/paint.h"
#include "app/project.h"
#include "core/texture.h"
#include "ui/ui.h"
#include "ui/i18n.h"
#include "paint/uv.h"
#include <stdio.h>

#define SWATCH_SIZE 22   /* 면 색 메뉴의 색 칸 크기 (픽셀) */

static void ClosePopup(mu_Context *ctx) {
    mu_get_current_container(ctx)->open = 0;
}

/* 팔레트 칸: 좌클릭 1, 우클릭 2 반환 */
static int Swatch(mu_Context *ctx, int key, Color c, bool mark1, bool mark2) {
    mu_Id id = mu_get_id(ctx, &key, sizeof key);
    mu_Rect r = mu_layout_next(ctx);
    mu_update_control(ctx, id, r, 0);
    UISwatch(ctx, r, c);
    if (mark1) {
        mu_draw_box(ctx, r, mu_color(255, 255, 255, 255));
        mu_draw_box(ctx, mu_rect(r.x + 1, r.y + 1, r.w - 2, r.h - 2), mu_color(255, 255, 255, 255));
    }
    if (mark2) mu_draw_box(ctx, mu_rect(r.x + 3, r.y + 3, r.w - 6, r.h - 6), mu_color(0, 0, 0, 255));
    if (!mu_mouse_over(ctx, r)) return 0;
    if (ctx->mouse_pressed == MU_MOUSE_LEFT) return 1;
    if (ctx->mouse_pressed == MU_MOUSE_RIGHT) return 2;
    return 0;
}

static Face *FirstSelectedFace(App *a) {
    Object *o = AppActive(a);
    return o ? ObjFirstSelectedFace(o) : NULL;
}

static void FaceFlagCheckbox(App *a, const char *label, int flag, bool inverted) {
    Face *f = FirstSelectedFace(a);
    if (!f) return;
    int on = ((f->flags & flag) != 0) != inverted;
    /* mu_checkbox는 &on 주소로 id를 만드는데 네 칸 모두 같은 주소라 flag로 구분 */
    mu_push_id(a->ui, &flag, sizeof flag);
    int res = mu_checkbox(a->ui, label, &on);
    mu_pop_id(a->ui);
    if (res & MU_RES_CHANGE) ModelSetFaceFlag(a, flag, inverted ? !on : on);
}

static int g_menu_need;   /* 이번 프레임 메뉴 글자 중 가장 넓은 것 */

/* 메뉴용 버튼: 글자 폭을 재 두고 그냥 버튼 */
static int MenuButton(mu_Context *ctx, const char *label) {
    int w = ctx->text_width(NULL, label, -1) + ctx->style->padding * 2 + 8;
    if (w > g_menu_need) g_menu_need = w;
    return mu_button(ctx, label);
}

/* 메뉴용 글자: 폭을 재 둠 (메뉴가 글자에 맞게 넓어지도록) */
static void MenuLabel(mu_Context *ctx, const char *text) {
    int w = ctx->text_width(NULL, text, -1) + ctx->style->padding * 2;
    if (w > g_menu_need) g_menu_need = w;
    mu_label(ctx, text);
}

static void MenuBody(App *a, int width) {
    mu_Context *ctx = a->ui;
    const int w1[] = { width };
    const int third = (width - ctx->style->spacing * 2) / 3;
    const int w3[] = { third, third, third };
    Object *o = AppActive(a);

    switch (a->menu) {
    case MENU_ADD:
        mu_layout_row(ctx, 1, w1, 0);
        MenuLabel(ctx, T(S_ADD_MESH));
        /* 메뉴는 번역한 이름, 새 메쉬 이름(PRIM_NAMES)은 파일에 남으므로 영어 그대로 */
        for (int i = 0; i < PRIM_COUNT; i++)
            if (MenuButton(ctx, T(S_PRIM_PLANE + i))) { ModelAddPrim(a, i); ClosePopup(ctx); }
        break;
    case MENU_VERTEX: {
        int nv = o ? ObjCountSelected(o, false) : 0;
        char title[48];
        snprintf(title, sizeof title, T(nv == 1 ? S_N_VERT_1 : S_N_VERTS), nv);
        mu_layout_row(ctx, 1, w1, 0);
        MenuLabel(ctx, title);
        /* 합치기는 정점 2개 이상일 때만 */
        if (nv < 2) UIPushDisabled(ctx);
        bool merge = MenuButton(ctx, T(S_MERGE));
        if (nv < 2) {
            UIPopDisabled(ctx);
            UITip(ctx, T(S_MERGE_HELP));
        } else if (merge) {
            ModelMerge(a);
            ClosePopup(ctx);
        }
        if (MenuButton(ctx, T(S_SNAP))) { ModelSnap(a); ClosePopup(ctx); }
        if (MenuButton(ctx, TK(S_DELETE, "del"))) { ModelDeleteVerts(a); ClosePopup(ctx); }
        break;
    }
    case MENU_FACE:
    case MENU_MESH: {
        char title[96];
        if (a->menu == MENU_FACE) {
            int nf = o ? ObjCountSelected(o, true) : 0;
            snprintf(title, sizeof title, T(nf == 1 ? S_N_FACE_1 : S_N_FACES), nf);
        } else {
            snprintf(title, sizeof title, T(S_MESH_TITLE), o ? o->name : "");
        }
        mu_layout_row(ctx, 1, w1, 0);
        MenuLabel(ctx, title);
        if (a->menu == MENU_FACE) {
            if (MenuButton(ctx, TK(S_EXTRUDE, "E")))     { ModelExtrude(a); ClosePopup(ctx); }
            if (MenuButton(ctx, TK(S_DELETE_FACE, "X"))) { ModelDeleteFaces(a); ClosePopup(ctx); }
            if (MenuButton(ctx, TK(S_FACE_PROPS, "F")))  a->menu = MENU_FACEPROPS;
        } else {
            if (MenuButton(ctx, TK(S_MESH_PROPS, "G")))  a->menu = MENU_MESHPROPS;
            if (MenuButton(ctx, T(S_CENTER_ORIGIN)))   { ModelCenterOrigin(a); ClosePopup(ctx); }
        }
        /* 메쉬 이름 바꾸기: 이름 칸은 project 창에 있으므로 창도 연다 */
        if (MenuButton(ctx, T(S_RENAME)))         { a->rename_idx = a->scene.active; a->show_overview = 1; ClosePopup(ctx); }
        MenuLabel(ctx, T(S_MIRROR));
        mu_layout_row(ctx, 3, w3, 0);
        if (MenuButton(ctx, "x")) { ModelMirror(a, 0); ClosePopup(ctx); }
        if (MenuButton(ctx, "y")) { ModelMirror(a, 1); ClosePopup(ctx); }
        if (MenuButton(ctx, "z")) { ModelMirror(a, 2); ClosePopup(ctx); }
        mu_layout_row(ctx, 1, w1, 0);
        if (MenuButton(ctx, T(S_CLONE)))                 { ModelClone(a); ClosePopup(ctx); }
        if (MenuButton(ctx, TK(S_COPY, "ctrl+c")))         { ModelCopy(a); ClosePopup(ctx); }
        if (MenuButton(ctx, TK(S_DELETE_MESH, "ctrl+x")))  { ModelDeleteMesh(a); ClosePopup(ctx); }
        break;
    }
    case MENU_FACEPROPS:
    case MENU_FACECOLOR:
    case MENU_FACEOPTS: {
        /* F/우클릭은 둘 다, 선택 막대의 색 칸은 색만, [...]는 옵션만 */
        Face *f = FirstSelectedFace(a);
        if (!f) { ClosePopup(ctx); break; }
        if (a->menu != MENU_FACEOPTS) {
            mu_layout_row(ctx, 1, w1, 0);
            MenuLabel(ctx, T(S_FACE_COLOR));
            mu_layout_row(ctx, 8, (int[]){ SWATCH_SIZE, SWATCH_SIZE, SWATCH_SIZE, SWATCH_SIZE,
                                           SWATCH_SIZE, SWATCH_SIZE, SWATCH_SIZE, SWATCH_SIZE },
                          SWATCH_SIZE);
            int shown = a->scene.npalette < 64 ? a->scene.npalette : 64;
            for (int i = 0; i < shown; i++)
                if (Swatch(ctx, 2000 + i, a->scene.palette[i], ColorEq(f->color, a->scene.palette[i]), false) == 1)
                    ModelSetFaceColor(a, a->scene.palette[i]);
            const int sw_row = SWATCH_SIZE * 8 + ctx->style->spacing * 7;
            if (sw_row > g_menu_need) g_menu_need = sw_row;
            mu_layout_row(ctx, 2, (int[]){ SWATCH_SIZE, -1 }, 0);
            UISwatch(ctx, mu_layout_next(ctx), a->color);
            if (MenuButton(ctx, T(S_USE_COLOR1))) ModelSetFaceColor(a, (Color){ a->color.r, a->color.g, a->color.b, 255 });
        }
        if (a->menu != MENU_FACECOLOR) {
            mu_layout_row(ctx, 1, w1, 0);
            FaceFlagCheckbox(a, T(S_DOUBLE_SIDED), FACE_DOUBLE, false);
            FaceFlagCheckbox(a, T(S_SHADED), FACE_NOSHADE, true);
            FaceFlagCheckbox(a, T(S_TEXTURED), FACE_NOTEX, true);
            FaceFlagCheckbox(a, T(S_DRAW_BEHIND), FACE_BEHIND, false);
        }
        break;
    }
    case MENU_MESHPROPS: {
        if (!o) { ClosePopup(ctx); break; }
        mu_layout_row(ctx, 1, w1, 0);
        MenuLabel(ctx, T(S_NAME));
        if (UITextbox(ctx, o->name, sizeof o->name) & MU_RES_CHANGE) a->dirty = true;
        int hidden = o->hidden, locked = o->locked;
        if (mu_checkbox(ctx, T(S_HIDDEN), &hidden) & MU_RES_CHANGE) { AppMark(a); o = AppActive(a); o->hidden = hidden; }
        if (mu_checkbox(ctx, T(S_LOCKED), &locked) & MU_RES_CHANGE) { AppMark(a); o = AppActive(a); o->locked = locked; }
        if (MenuButton(ctx, T(S_CENTER_MIDDLE))) ModelCenterOrigin(a);
        break;
    }
    case MENU_UV:
        mu_layout_row(ctx, 1, w1, 0);
        if (MenuButton(ctx, TK(S_ROTATE, "R")))          { UVRotate(a); }
        if (MenuButton(ctx, TK(S_FLIP_H, "H")))          { UVFlip(a, false); }
        if (MenuButton(ctx, TK(S_FLIP_V, "shift+H")))    { UVFlip(a, true); }
        if (MenuButton(ctx, T(S_UV_RESET)))     { UVReset(a); }
        if (MenuButton(ctx, TK(S_COPY_UV, "ctrl+c")))    { UVCopy(a); ClosePopup(ctx); }
        if (MenuButton(ctx, TK(S_PASTE_UV, "ctrl+v")))   { UVPaste(a); ClosePopup(ctx); }
        break;
    case MENU_TEXSIZE: {
        mu_layout_row(ctx, 1, w1, 0);
        MenuLabel(ctx, T(S_TEX_SIZE));
        static const int sizes[] = { 128, 256, 512, 1024 };
        for (int i = 0; i < 4; i++) {
            char l[24];
            int n = sizes[i];
            bool cur = a->scene.tex->w == n && a->scene.tex->h == n;
            snprintf(l, sizeof l, cur ? "[%dx%d]" : "%dx%d", n, n);
            if (MenuButton(ctx, l) && !cur) {
                AppMark(a);
                SceneResizeTex(&a->scene, n, n);
                PaintResetSelection(a);
                a->tex_zoom = 0;
                a->tex_pan = (Vector2){ 0 };
                a->tex_dirty = true;
                AppMsg(a, T(S_MSG_TEX_SIZE), n, n);
                ClosePopup(ctx);
            }
        }
        MenuLabel(ctx, T(S_KEEPS_TOPLEFT));
        break;
    }
    case MENU_FILE: {
        /* 두 칸씩: 칸 폭은 가장 긴 글자에 맞춤 */
        const int sp = ctx->style->spacing, half = (width - sp) / 2;
        mu_layout_row(ctx, 2, (int[]){ half, half }, 0);
        if (MenuButton(ctx, T(S_NEW)))             { ProjectNew(a); ClosePopup(ctx); }
        if (MenuButton(ctx, T(S_OPEN_DOTS)))       { ClosePopup(ctx); ProjectOpen(a); }
        if (MenuButton(ctx, T(S_SAVE)))            { ClosePopup(ctx); ProjectSave(a); }
        if (MenuButton(ctx, T(S_SAVE_AS_DOTS)))    { ClosePopup(ctx); ProjectSaveAs(a); }
        if (MenuButton(ctx, T(S_IMPORT_PNG_DOTS))) { ClosePopup(ctx); ProjectImportPNG(a); }
        if (MenuButton(ctx, T(S_EXPORT_DOTS)))     { ClosePopup(ctx); a->show_export = 1; }
        g_menu_need = g_menu_need * 2 + sp;
        mu_layout_row(ctx, 1, w1, 0);
        MenuLabel(ctx, T(S_DROP_HINT));
        break;
    }
    default:
        break;
    }
}

/* 메뉴 폭: 지난 프레임에 그 메뉴에서 가장 긴 글자에 맞춤 (처음 열 때 한 프레임만 기본 폭) */
static void MenuContents(App *a) {
    static int widths[MENU_TEXSIZE + 1];
    MenuKind k = a->menu;
    g_menu_need = 0;
    MenuBody(a, widths[k] > 200 ? widths[k] : 200);
    widths[k] = g_menu_need;
}

void MenuUpdate(App *a, int bar_top) {
    mu_Context *ctx = a->ui;
    if (a->open_menu) {
        mu_open_popup(ctx, "menu");
        a->open_menu = false;
    }
    mu_Container *pop = mu_get_container(ctx, "menu");
    if (pop->rect.x + pop->rect.w > GetScreenWidth() - 4) pop->rect.x = GetScreenWidth() - 4 - pop->rect.w;
    if (pop->rect.y + pop->rect.h > GetScreenHeight() - 4) pop->rect.y = GetScreenHeight() - 4 - pop->rect.h;
    if (a->menu == MENU_FACECOLOR || a->menu == MENU_FACEOPTS) pop->rect.y = bar_top - pop->rect.h - 6;
    if (mu_begin_popup(ctx, "menu")) {
        MenuContents(a);
        mu_end_popup(ctx);
    } else {
        a->menu = MENU_NONE;
    }
}
