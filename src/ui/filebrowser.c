#include "ui/filebrowser.h"
#include "ui/ui.h"
#include "ui/i18n.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 목록 표시 순서 (폴더 먼저, 이름순). 탐색 창은 하나뿐이라 모듈 변수로 */
static int *g_order;
static int g_count;
static const FilePathList *g_sort_list;
static char g_drives[26];
static int g_ndrives;

static void NormalizePath(char *p) {
    for (char *c = p; *c; c++)
        if (*c == '\\') *c = '/';
    size_t n = strlen(p);
    if (n == 2 && p[1] == ':') { p[2] = '/'; p[3] = '\0'; return; }   /* "C:" → "C:/" */
    while (n > 1 && p[n - 1] == '/' && !(n == 3 && p[1] == ':')) p[--n] = '\0';
}

static bool IsRoot(const char *p) {
    return strcmp(p, "/") == 0 || (strlen(p) == 3 && p[1] == ':' && p[2] == '/');
}

static void Join(char *out, size_t size, const char *dir, const char *name) {
    size_t n = strlen(dir);
    snprintf(out, size, "%s%s%s", dir, (n && dir[n - 1] == '/') ? "" : "/", name);
}

static void Parent(char *dir) {
    if (IsRoot(dir)) return;
    char *s = strrchr(dir, '/');
    if (!s) return;
    if (s == dir) dir[1] = '\0';                        /* "/home" → "/" */
    else if (s == dir + 2 && dir[1] == ':') s[1] = '\0'; /* "C:/x" → "C:/" */
    else *s = '\0';
}

static const char *Base(const char *path) {
    const char *s = strrchr(path, '/');
    return s ? s + 1 : path;
}

static bool IsDirEntry(const char *path) {
    return !IsPathFile(path);
}

static int CmpEntries(const void *pa, const void *pb) {
    const char *a = g_sort_list->paths[*(const int *)pa], *b = g_sort_list->paths[*(const int *)pb];
    bool da = IsDirEntry(a), db = IsDirEntry(b);
    if (da != db) return da ? -1 : 1;
    const char *x = Base(a), *y = Base(b);
    for (; *x && *y; x++, y++) {
        int d = tolower((unsigned char)*x) - tolower((unsigned char)*y);
        if (d) return d;
    }
    return (unsigned char)*x - (unsigned char)*y;
}

static void Unload(FileBrowser *fb) {
    if (fb->listed) UnloadDirectoryFiles(fb->list);
    fb->listed = false;
    free(g_order);
    g_order = NULL;
    g_count = 0;
}

static void Refresh(FileBrowser *fb) {
    Unload(fb);
    fb->list = LoadDirectoryFiles(fb->dir);
    fb->listed = true;
    for (unsigned i = 0; i < fb->list.count; i++) NormalizePath(fb->list.paths[i]);

    g_order = malloc(sizeof(int) * (fb->list.count + 1));
    for (unsigned i = 0; i < fb->list.count; i++) {
        const char *p = fb->list.paths[i];
        if (Base(p)[0] == '.') continue;                       /* 숨김 파일 */
        /* 폴더 고르기 모드(ext가 빈 문자열)면 폴더만 */
        if (!IsDirEntry(p) && (!fb->ext[0] || !IsFileExtension(p, fb->ext))) continue;
        g_order[g_count++] = (int)i;
    }
    g_sort_list = &fb->list;
    qsort(g_order, (size_t)g_count, sizeof(int), CmpEntries);
    fb->selected = -1;
    fb->confirm = false;
}

static void SetDir(FileBrowser *fb, const char *dir) {
    snprintf(fb->dir, sizeof fb->dir, "%s", dir);
    NormalizePath(fb->dir);
    Refresh(fb);
}

void FbOpen(FileBrowser *fb, int action, const char *title, const char *ext, bool save, const char *start) {
    Unload(fb);
    fb->open = true;
    fb->save = save;
    fb->action = action;
    snprintf(fb->title, sizeof fb->title, "%s", title);
    snprintf(fb->ext, sizeof fb->ext, "%s", ext);
    fb->name[0] = '\0';
    fb->last_index = -1;

    char p[512];
    snprintf(p, sizeof p, "%s", start ? start : GetWorkingDirectory());
    NormalizePath(p);
    if (!DirectoryExists(p) || (save && !ext[0])) {   /* 폴더 고르기는 그 폴더 이름을 기본값으로 */
        /* 파일 경로: 폴더는 그 위치, 이름은 저장할 때 기본값으로 */
        if (save) snprintf(fb->name, sizeof fb->name, "%s", Base(p));
        Parent(p);
    }
    if (!DirectoryExists(p)) {
        snprintf(p, sizeof p, "%s", GetWorkingDirectory());
        NormalizePath(p);
    }

    g_ndrives = 0;
#ifdef _WIN32
    for (char c = 'C'; c <= 'Z'; c++) {
        char d[4] = { c, ':', '/', '\0' };
        if (DirectoryExists(d)) g_drives[g_ndrives++] = c;
    }
#endif
    SetDir(fb, p);
}

void FbClose(FileBrowser *fb) {
    Unload(fb);
    fb->open = false;
}

/* 확정 시도. 결과 경로가 정해지면 true */
static bool Submit(FileBrowser *fb, char *out, size_t size) {
    if (!fb->name[0]) return false;
    char full[1024];
    char typed[256];
    snprintf(typed, sizeof typed, "%s", fb->name);
    NormalizePath(typed);
    /* 경로를 통째로 입력해도 됨 */
    if (typed[0] == '/' || (typed[0] && typed[1] == ':')) snprintf(full, sizeof full, "%s", typed);
    else Join(full, sizeof full, fb->dir, typed);

    if (!fb->ext[0]) {
        /* 폴더 고르기: 이름이 곧 결과 폴더. 이미 있으면 안의 파일을 덮어쓸지 확인 */
        if (DirectoryExists(full) && !fb->confirm) {
            fb->confirm = true;
            return false;
        }
        snprintf(out, size, "%s", full);
        FbClose(fb);
        return true;
    }
    if (DirectoryExists(full)) {
        SetDir(fb, full);
        fb->name[0] = '\0';
        return false;
    }
    if (!IsFileExtension(full, fb->ext) && strlen(full) + strlen(fb->ext) < sizeof full) strcat(full, fb->ext);

    if (fb->save) {
        if (FileExists(full) && !fb->confirm) {
            fb->confirm = true;
            return false;
        }
    } else if (!FileExists(full)) {
        return false;
    }
    snprintf(out, size, "%s", full);
    FbClose(fb);
    return true;
}

bool FbUpdate(FileBrowser *fb, mu_Context *ctx, char *out, size_t size) {
    if (!fb->open) return false;
    if (IsKeyPressed(KEY_ESCAPE)) { FbClose(fb); return false; }

    int W = GetScreenWidth(), H = GetScreenHeight();
    mu_Rect r = mu_rect(W / 2 - 320, H / 2 - 250, 640, 500);
    bool closed;
    if (!UIBeginWindow(ctx, T(S_FILES), r, MU_OPT_NORESIZE, &closed)) {
        if (closed) FbClose(fb);
        return false;
    }
    mu_bring_to_front(ctx, mu_get_current_container(ctx));
    bool done = false;

    mu_layout_row(ctx, 1, (int[]){ -1 }, 0);
    mu_label(ctx, fb->title);

    /* 위로 / 홈 / 드라이브 / 현재 폴더 */
    int widths[32], n = 0;
    widths[n++] = 34;
    widths[n++] = 34;
    for (int i = 0; i < g_ndrives && n < 30; i++) widths[n++] = 36;
    widths[n++] = -1;
    mu_layout_row(ctx, n, widths, 0);
    if (UIIconButton(ctx, UI_ICON_UP, T(S_UP), false)) { char d[512]; snprintf(d, sizeof d, "%s", fb->dir); Parent(d); SetDir(fb, d); }
    if (UIIconButton(ctx, UI_ICON_HOME, T(S_HOME), false)) {
        const char *h = getenv("USERPROFILE");
        if (!h) h = getenv("HOME");
        if (h && DirectoryExists(h)) SetDir(fb, h);
    }
    for (int i = 0; i < g_ndrives && i < 28; i++) {
        char label[4] = { g_drives[i], ':', '\0' };
        if (mu_button(ctx, label)) { char d[4] = { g_drives[i], ':', '/', '\0' }; SetDir(fb, d); }
    }
    /* 긴 경로는 끝부분만 (utf-8 글자 중간에서 자르지 않게) */
    size_t len = strlen(fb->dir);
    const char *tail = len > 34 ? fb->dir + len - 34 : fb->dir;
    while ((*tail & 0xC0) == 0x80) tail++;
    mu_label(ctx, tail);

    /* 목록: 폴더는 한 번 클릭으로 들어가고, 파일은 클릭 선택 / 더블클릭 확정 */
    mu_layout_row(ctx, 1, (int[]){ -1 }, -84);
    mu_begin_panel(ctx, "fblist");
    mu_layout_row(ctx, 1, (int[]){ -1 }, 0);
    if (g_count == 0) mu_label(ctx, T(S_EMPTY));
    for (int k = 0; k < g_count && fb->listed; k++) {
        int i = g_order[k];
        const char *p = fb->list.paths[i];
        bool dir = IsDirEntry(p);
        char label[300];
        snprintf(label, sizeof label, "%s%s%s", k == fb->selected ? "> " : "  ", Base(p), dir ? "/" : "");
        mu_push_id(ctx, &k, sizeof k);
        if (mu_button_ex(ctx, label, 0, 0)) {
            if (dir) {
                char d[512];
                snprintf(d, sizeof d, "%s", p);
                SetDir(fb, d);
                mu_pop_id(ctx);
                break;                     /* 목록이 바뀌었으니 이번 프레임은 여기까지 */
            }
            bool dbl = fb->last_index == k && GetTime() - fb->last_click < 0.5;
            fb->selected = k;
            fb->last_index = k;
            fb->last_click = GetTime();
            fb->confirm = false;
            snprintf(fb->name, sizeof fb->name, "%s", Base(p));
            if (dbl) done = Submit(fb, out, size);
        }
        mu_pop_id(ctx);
        if (done) break;
    }
    mu_end_panel(ctx);

    if (!done && fb->open) {
        mu_layout_row(ctx, 2, (int[]){ ctx->text_width(NULL, T(S_NAME), -1) + ctx->style->padding * 2 + 4, -1 }, 0);
        mu_label(ctx, T(S_NAME));
        int res = UITextbox(ctx, fb->name, sizeof fb->name);
        if (res & MU_RES_CHANGE) fb->confirm = false;     /* 이름을 고치면 덮어쓰기 확인 해제 */
        if (res & MU_RES_SUBMIT) done = Submit(fb, out, size);
    }
    if (!done && fb->open) {
        /* 알림 글 | 버튼 | 버튼 (버튼은 오른쪽 끝에 붙임) */
        const int BW = 130;
        mu_layout_row(ctx, 3, (int[]){ -(BW * 2 + ctx->style->spacing * 2 + 1), BW, -1 }, 0);
        if (fb->confirm) {
            mu_label(ctx, T(fb->ext[0] ? S_FILE_EXISTS : S_FOLDER_EXISTS));
            if (mu_button(ctx, T(S_OVERWRITE))) done = Submit(fb, out, size);
            if (mu_button(ctx, T(S_NO))) fb->confirm = false;
        } else {
            mu_label(ctx, "");
            if (mu_button(ctx, T(!fb->ext[0] ? S_OK : fb->save ? S_SAVE : S_OPEN))) done = Submit(fb, out, size);
            if (mu_button(ctx, T(S_CANCEL))) FbClose(fb);
        }
    }
    UIEndWindow(ctx);
    return done;
}
