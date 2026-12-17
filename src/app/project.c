#include "app/project.h"
#include "ui/filebrowser.h"
#include "core/io.h"
#include "paint/paint.h"
#include "core/texture.h"
#include "ui/ui.h"
#include <stdio.h>

/* 파일 탐색 창이 무엇을 위해 열렸는지 */
enum { FB_OPEN, FB_SAVE, FB_IMPORT_PNG, FB_EXPORT };
static FileBrowser g_fb;

/* 저장하지 않은 변경을 버리는 동작. 바뀐 것이 있으면 확인 창에서 저장할지 먼저 묻는다 */
typedef enum { PENDING_NONE, PENDING_NEW, PENDING_OPEN, PENDING_OPEN_PATH, PENDING_QUIT } Pending;
static Pending g_pending;
static char g_pending_path[256];   /* PENDING_OPEN_PATH: 창에 떨군 .tpm */
static bool g_ask;                 /* 확인 창이 떠 있음 */
static bool g_save_then;           /* 저장 탐색 창에서 저장되면 g_pending을 이어서 실행 */
static bool g_quit;

static void OpenPath(App *a, const char *path);

static void NewProject(App *a) {
    SceneRelease(&a->scene);
    SceneInit(&a->scene);
    UndoReset();
    PaintResetSelection(a);
    snprintf(a->path, sizeof a->path, "model.tpm");
    a->has_path = false;
    a->dirty = false;
    a->tex_dirty = true;
    a->pal_sel = -1;
    AppMsg(a, "new project");
}

static void RunPending(App *a) {
    Pending p = g_pending;
    g_pending = PENDING_NONE;
    g_save_then = false;
    switch (p) {
    case PENDING_NEW:       NewProject(a); break;
    case PENDING_OPEN:      FbOpen(&g_fb, FB_OPEN, "open project", ".tpm", false, a->has_path ? a->path : NULL); break;
    case PENDING_OPEN_PATH: OpenPath(a, g_pending_path); break;
    case PENDING_QUIT:      g_quit = true; break;
    default:                break;
    }
}

static void Guard(App *a, Pending p, const char *path) {
    g_pending = p;
    snprintf(g_pending_path, sizeof g_pending_path, "%s", path ? path : "");
    g_save_then = false;
    if (!a->dirty) {
        RunPending(a);
        return;
    }
    if (g_fb.open) FbClose(&g_fb);
    g_ask = true;
}

void ProjectNew(App *a) {
    Guard(a, PENDING_NEW, NULL);
}

void ProjectQuit(App *a) {
    if (g_ask && g_pending == PENDING_QUIT) return;   /* 이미 묻는 중 */
    Guard(a, PENDING_QUIT, NULL);
}

bool ProjectShouldQuit(void) {
    return g_quit;
}

static void SaveTo(App *a, const char *path) {
    if (SceneSave(&a->scene, path)) {
        if (path != a->path) snprintf(a->path, sizeof a->path, "%s", path);
        a->has_path = true;
        a->dirty = false;
        AppMsg(a, "saved %s", a->path);
    } else {
        AppMsg(a, "save failed: %s", path);
    }
}

void ProjectSaveAs(App *a) {
    FbOpen(&g_fb, FB_SAVE, "save project", ".tpm", true, a->path);
}

void ProjectSave(App *a) {
    if (a->has_path) SaveTo(a, a->path);
    else ProjectSaveAs(a);
}

static void OpenPath(App *a, const char *path) {
    if (SceneLoad(&a->scene, path)) {
        if (path != a->path) snprintf(a->path, sizeof a->path, "%s", path);
        a->has_path = true;
        UndoReset();
        PaintResetSelection(a);
        a->dirty = false;
        a->tex_dirty = true;
        a->pal_sel = -1;
        AppMsg(a, "opened %s", a->path);
    } else {
        AppMsg(a, "open failed: %s", path);
    }
}

void ProjectOpen(App *a) {
    Guard(a, PENDING_OPEN, NULL);
}

static void ImportPNG(App *a, const char *path) {
    AppMark(a);
    if (TexImportPNG(&a->scene, path)) {
        PaintResetSelection(a);
        a->tex_dirty = true;
        AppMsg(a, "imported %s (%dx%d)", path, a->scene.tex->w, a->scene.tex->h);
    } else {
        AppMsg(a, "import failed: %s", path);
    }
}

void ProjectImportPNG(App *a) {
    FbOpen(&g_fb, FB_IMPORT_PNG, "import texture (png)", ".png", false, a->has_path ? a->path : NULL);
}

/* 프로젝트 이름을 기본값으로 폴더 이름 또는 zip 파일 위치를 묻는다 */
void ProjectExport(App *a) {
    char start[sizeof a->path];
    PathWithExt(start, sizeof start, a->path, a->exp_zip ? ".zip" : "");
    if (a->exp_zip) FbOpen(&g_fb, FB_EXPORT, "export to zip", ".zip", true, start);
    else FbOpen(&g_fb, FB_EXPORT, "export to folder (type a folder name)", "", true, start);
}

static void ExportTo(App *a, const char *out) {
    bool ok = ExportScene(&a->scene, (ExportFormat)a->exp_format, a->exp_zip, out);
    AppMsg(a, ok ? "exported %s" : "export failed: %s", out);
    if (ok) a->show_export = 0;
}

void ProjectHandleDrops(App *a) {
    if (!IsFileDropped()) return;
    FilePathList files = LoadDroppedFiles();
    if (files.count > 0) {
        const char *p = files.paths[0];
        if (IsFileExtension(p, ".tpm")) {
            Guard(a, PENDING_OPEN_PATH, p);
        } else if (IsFileExtension(p, ".png")) {
            ImportPNG(a, p);
        } else {
            AppMsg(a, "drop a .tpm project or a .png texture");
        }
    }
    UnloadDroppedFiles(files);
}

bool ProjectDialogOpen(void) {
    return g_fb.open || g_ask;
}

static const char *PendingVerb(void) {
    switch (g_pending) {
    case PENDING_NEW:  return "save before starting a new project?";
    case PENDING_QUIT: return "save before closing?";
    default:           return "save before opening another project?";
    }
}

/* 저장하지 않은 변경 확인: save / don't save / cancel */
static void AskUpdate(App *a) {
    mu_Context *ctx = a->ui;
    if (IsKeyPressed(KEY_ESCAPE)) { g_ask = false; g_pending = PENDING_NONE; return; }

    int W = GetScreenWidth(), H = GetScreenHeight();
    mu_Rect r = mu_rect(W / 2 - 230, H / 2 - 60, 460, 120);
    bool closed;
    if (!UIBeginWindow(ctx, "unsaved changes", r, MU_OPT_NORESIZE | MU_OPT_NOSCROLL, &closed)) {
        if (closed) { g_ask = false; g_pending = PENDING_NONE; }
        return;
    }
    mu_bring_to_front(ctx, mu_get_current_container(ctx));

    /* 글자를 못 읽어도 알 수 있게 경고·버튼에 아이콘을 붙임 (다른 언어 대비) */
    char line[300];
    snprintf(line, sizeof line, "%s has unsaved changes.", GetFileName(a->path));
    mu_layout_row(ctx, 2, (int[]){ 26, -1 }, 0);
    mu_draw_icon(ctx, UI_ICON_WARN, mu_layout_next(ctx), ctx->style->colors[MU_COLOR_TEXT]);
    mu_label(ctx, line);
    mu_layout_next(ctx);
    mu_label(ctx, PendingVerb());
    mu_layout_row(ctx, 3, (int[]){ 130, 150, -1 }, 0);
    if (UIIconLabelButton(ctx, UI_ICON_SAVE, "save")) {
        g_ask = false;
        if (a->has_path) {
            SaveTo(a, a->path);
            if (!a->dirty) RunPending(a);
            else g_pending = PENDING_NONE;       /* 저장 실패: 메시지만 남기고 멈춤 */
        } else {
            g_save_then = true;                  /* 위치를 정하고 저장되면 이어서 */
            ProjectSaveAs(a);
        }
    }
    if (UIIconLabelButton(ctx, UI_ICON_TRASH, "don't save")) { g_ask = false; RunPending(a); }
    if (UIIconLabelButton(ctx, UI_ICON_CLOSE, "cancel")) { g_ask = false; g_pending = PENDING_NONE; }
    UIEndWindow(ctx);
}

void ProjectDialogUpdate(App *a) {
    if (g_ask) { AskUpdate(a); return; }
    char path[sizeof a->path];
    int action = g_fb.action;
    if (!FbUpdate(&g_fb, a->ui, path, sizeof path)) {
        /* 확인 창에서 고른 저장을 탐색 창에서 취소함: 하려던 동작도 취소 */
        if (g_save_then && !g_fb.open) { g_save_then = false; g_pending = PENDING_NONE; }
        return;
    }
    switch (action) {
    case FB_OPEN:       OpenPath(a, path); break;
    case FB_SAVE:
        SaveTo(a, path);
        if (g_save_then) {
            if (!a->dirty) RunPending(a);
            else { g_save_then = false; g_pending = PENDING_NONE; }
        }
        break;
    case FB_IMPORT_PNG: ImportPNG(a, path); break;
    case FB_EXPORT:     ExportTo(a, path); break;
    }
}
