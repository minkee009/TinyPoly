#include "i18n.h"
#include "i18n_table.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static Lang g_lang = LANG_EN;

static const char *const CODES[LANG_COUNT] = { "en", "ko", "ja", "zh-Hans", "zh-Hant" };
static const char *const NAMES[LANG_COUNT] = { "English", "한국어", "日本語", "简体中文", "繁體中文" };
/* 한자는 언어마다 모양이 조금 다르다: 기본 글꼴은 간체, 일본어와 번체는 덧씌우는 글꼴 */
static const char *const FONT_VARIANTS[LANG_COUNT] = { NULL, NULL, "ja", NULL, "zh_hant" };

void I18nSetLang(Lang l) { if (l >= 0 && l < LANG_COUNT) g_lang = l; }
Lang I18nLang(void) { return g_lang; }

const char *TIn(Lang l, StrId id) {
    if (id < 0 || id >= S_COUNT) return "";
    if (l < 0 || l >= LANG_COUNT) l = LANG_EN;
    const char *s = I18N_TABLE[id][l];
    if (!s) s = I18N_TABLE[id][LANG_EN];
    return s ? s : "";
}

const char *T(StrId id) { return TIn(g_lang, id); }

const char *TK(StrId id, const char *keys) {
    static char bufs[8][160];
    static int next;
    char *b = bufs[next];
    next = (next + 1) % 8;
    snprintf(b, sizeof bufs[0], "%s (%s)", T(id), keys);
    return b;
}

const char *LangCode(Lang l) { return (l >= 0 && l < LANG_COUNT) ? CODES[l] : CODES[LANG_EN]; }
const char *LangName(Lang l) { return (l >= 0 && l < LANG_COUNT) ? NAMES[l] : NAMES[LANG_EN]; }
const char *LangFontVariant(Lang l) { return (l >= 0 && l < LANG_COUNT) ? FONT_VARIANTS[l] : NULL; }

static bool EqNoCase(const char *a, const char *b) {
    for (; *a && *b; a++, b++)
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return false;
    return *a == *b;
}

Lang LangFromCode(const char *code) {
    if (!code) return LANG_COUNT;
    for (int i = 0; i < LANG_COUNT; i++)
        if (EqNoCase(code, CODES[i])) return (Lang)i;
    return LANG_COUNT;
}

/* "ko_KR.UTF-8", "ja_JP", "zh_CN", "zh_TW.Big5", "zh-Hant" ... */
Lang LangFromLocale(const char *loc) {
    if (!loc || !*loc) return LANG_EN;
    char s[32];
    size_t n = 0;
    for (; loc[n] && loc[n] != '.' && loc[n] != '@' && n < sizeof s - 1; n++)
        s[n] = (char)tolower((unsigned char)loc[n] == '-' ? '_' : (unsigned char)loc[n]);
    s[n] = '\0';
    if (!strncmp(s, "ko", 2)) return LANG_KO;
    if (!strncmp(s, "ja", 2)) return LANG_JA;
    if (!strncmp(s, "zh", 2)) {
        if (strstr(s, "hant") || strstr(s, "_tw") || strstr(s, "_hk") || strstr(s, "_mo")) return LANG_ZH_HANT;
        return LANG_ZH_HANS;
    }
    return LANG_EN;
}
