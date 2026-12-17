#ifndef I18N_H
#define I18N_H

/* UI 글자 번역. 글자는 i18n_table.c의 표에 언어별로 모여 있다.
   단축키("(E)", "ctrl+z")처럼 언어와 상관없는 부분은 표에 넣지 않고 TK()로 붙인다.
   printf 형식(%s %d)이 들어간 글자는 모든 언어에서 순서와 종류가 같아야 함 (tools/check_i18n.py) */

typedef enum { LANG_EN, LANG_KO, LANG_JA, LANG_ZH_HANS, LANG_ZH_HANT, LANG_COUNT } Lang;

typedef enum {
    /* 위 막대 */
    S_FILE, S_MODEL_MODE, S_TEXTURE_MODE, S_ADD_MESH, S_UNDO, S_REDO, S_PROJECT,
    S_RENDER_TEX, S_RENDER_COLOR, S_RENDER_WIRE, S_SHADING_ON, S_SHADING_OFF, S_SETTINGS,
    /* 기본 도형 (메뉴 이름. 메쉬 이름은 파일에 저장되므로 영어 그대로) */
    S_PRIM_PLANE, S_PRIM_CUBE, S_PRIM_PRISM, S_PRIM_PYRAMID, S_PRIM_CYLINDER, S_PRIM_CONE, S_PRIM_SPHERE,
    /* 선택과 메쉬 동작 */
    S_N_VERT_1, S_N_VERTS, S_N_FACE_1, S_N_FACES, S_MESH_TITLE,
    S_MERGE, S_MERGE_HELP, S_MERGE_VERTS, S_MERGE_NEED, S_SNAP, S_DELETE, S_DELETE_VERT,
    S_EXTRUDE, S_DELETE_FACE, S_FACE_PROPS, S_MESH_PROPS, S_CENTER_ORIGIN, S_CENTER_MIDDLE,
    S_RENAME, S_MIRROR, S_CLONE, S_CLONE_MESH, S_COPY, S_DELETE_MESH,
    S_FACE_COLOR, S_TIP_FACE_COLOR, S_TIP_FACE_OPTS, S_USE_COLOR1,
    S_DOUBLE_SIDED, S_SHADED, S_TEXTURED, S_DRAW_BEHIND, S_NAME, S_HIDDEN, S_LOCKED,
    S_TIP_HIDDEN, S_TIP_VISIBLE, S_TIP_LOCKED, S_TIP_UNLOCKED,
    /* UV, 텍스처, 그리기 도구 */
    S_ROTATE, S_FLIP_H, S_FLIP_V, S_UV_RESET, S_COPY_UV, S_PASTE_UV, S_TEX_SIZE, S_KEEPS_TOPLEFT,
    S_TOOL_UV, S_TOOL_PEN, S_TOOL_PICK, S_TOOL_FILL, S_TOOL_LINE, S_TOOL_RECT, S_TOOL_CIRCLE, S_TOOL_SELECT,
    S_PIXEL_GRID, S_ZOOM_OUT, S_ZOOM_IN, S_ZOOM_FIT,
    /* 파일 메뉴와 파일 창 */
    S_NEW, S_OPEN_DOTS, S_SAVE, S_SAVE_AS_DOTS, S_IMPORT_PNG_DOTS, S_EXPORT_DOTS, S_DROP_HINT,
    S_FB_OPEN, S_FB_SAVE, S_FB_IMPORT, S_FB_EXPORT_ZIP, S_FB_EXPORT_DIR,
    S_FILES, S_UP, S_HOME, S_EMPTY, S_FILE_EXISTS, S_FOLDER_EXISTS, S_OVERWRITE, S_NO, S_OK, S_OPEN, S_CANCEL,
    /* 저장 확인 */
    S_UNSAVED_TITLE, S_HAS_UNSAVED, S_ASK_NEW, S_ASK_QUIT, S_ASK_OPEN, S_DONT_SAVE,
    /* 색 창 */
    S_COLOR, S_COLOR1, S_COLOR2, S_PALETTE, S_PALETTE_SEL, S_PAL_ADD, S_PAL_SET, S_PAL_DEL, S_SWAP, S_BG_COLOR,
    /* 내보내기 창 */
    S_EXPORT, S_3D_FILE, S_SAVE_AS_LABEL, S_FOLDER, S_CREATES, S_GLB_NOTE, S_PNG_NOTE,
    /* 뷰 이름 */
    S_VIEW_TOP, S_VIEW_3D, S_VIEW_FRONT, S_VIEW_SIDE,
    /* 설정 창 */
    S_LANGUAGE, S_THEME_LIGHT, S_THEME_DARK,
    /* 알림 */
    S_MSG_NO_UNDO, S_MSG_NO_REDO, S_MSG_NEW, S_MSG_SAVED, S_MSG_SAVE_FAILED, S_MSG_OPENED, S_MSG_OPEN_FAILED,
    S_MSG_IMPORTED, S_MSG_IMPORT_FAILED, S_MSG_EXPORTED, S_MSG_EXPORT_FAILED, S_MSG_DROP, S_MSG_TEX_SIZE,
    S_MSG_COPIED_PX, S_MSG_COPIED_UV, S_MSG_UV_PASTE_FAIL, S_MSG_TOO_MANY, S_MSG_EXTRUDE_NEED, S_MSG_DELETED,
    S_MSG_CLONED, S_MSG_CENTER_NONE, S_MSG_ALREADY_CENTERED, S_MSG_CENTERED, S_MSG_COPIED,
    S_COUNT
} StrId;

void I18nSetLang(Lang l);
Lang I18nLang(void);
const char *T(StrId id);                         /* 지금 언어의 글자 (없으면 영어) */
const char *TIn(Lang l, StrId id);
/* "글자 (keys)": 단축키를 붙인 글자. 돌려 쓰는 버퍼라 바로 쓰거나 복사할 것 */
const char *TK(StrId id, const char *keys);

const char *LangCode(Lang l);                    /* "en", "ko", "ja", "zh-Hans", "zh-Hant" */
const char *LangName(Lang l);                    /* 그 언어로 쓴 이름: "한국어", "日本語" ... */
Lang LangFromCode(const char *code);             /* 모르는 코드면 LANG_COUNT */
Lang LangFromLocale(const char *locale);         /* "ko_KR.UTF-8", "zh_TW" 같은 시스템 값. 모르면 LANG_EN */
const char *LangFontVariant(Lang l);             /* 글꼴의 언어별 글자 모양 (font.h), 기본이면 NULL */

#endif
