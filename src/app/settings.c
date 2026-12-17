#include "app/settings.h"
#include <raylib.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 글로 저장하는 칸: key와 Settings 안의 위치, 크기 */
static const struct { const char *key; size_t offset, size; } KEYS[] = {
    { "language", offsetof(Settings, lang), sizeof(((Settings *)0)->lang) },
    { "theme", offsetof(Settings, theme), sizeof(((Settings *)0)->theme) },
};
#define NKEYS (sizeof KEYS / sizeof KEYS[0])

void SettingsDefaults(Settings *s) {
    memset(s, 0, sizeof *s);
}

static bool ConfigDir(char *out, size_t size) {
#if defined(_WIN32)
    const char *base = getenv("APPDATA");
    if (!base || !*base) return false;
    snprintf(out, size, "%s/TinyPoly", base);
#elif defined(__APPLE__)
    const char *home = getenv("HOME");
    if (!home || !*home) return false;
    snprintf(out, size, "%s/Library/Application Support/TinyPoly", home);
#else
    const char *xdg = getenv("XDG_CONFIG_HOME"), *home = getenv("HOME");
    if (xdg && *xdg) snprintf(out, size, "%s/tinypoly", xdg);
    else if (home && *home) snprintf(out, size, "%s/.config/tinypoly", home);
    else return false;
#endif
    return true;
}

const char *SettingsPath(void) {
    static char path[600];
    char dir[512];
    if (!ConfigDir(dir, sizeof dir)) return "";
    snprintf(path, sizeof path, "%s/settings.ini", dir);
    return path;
}

static char *Trim(char *s) {
    while (*s == ' ' || *s == '\t') s++;
    char *e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' || e[-1] == '\n')) *--e = '\0';
    return s;
}

bool SettingsLoad(Settings *s) {
    SettingsDefaults(s);
    const char *path = SettingsPath();
    FILE *f = *path ? fopen(path, "r") : NULL;
    if (!f) return false;
    char line[512];
    while (fgets(line, sizeof line, f)) {
        char *eq = strchr(line, '=');
        if (line[0] == '#' || line[0] == ';' || !eq) continue;
        *eq = '\0';
        char *key = Trim(line), *val = Trim(eq + 1);
        for (size_t i = 0; i < NKEYS; i++)
            if (!strcmp(key, KEYS[i].key))
                snprintf((char *)s + KEYS[i].offset, KEYS[i].size, "%s", val);
    }
    fclose(f);
    return true;
}

bool SettingsSave(const Settings *s) {
    char dir[512];
    if (!ConfigDir(dir, sizeof dir)) return false;
    if (!DirectoryExists(dir) && MakeDirectory(dir) != 0) return false;
    FILE *f = fopen(SettingsPath(), "w");
    if (!f) return false;
    fputs("# TinyPoly settings\n", f);
    for (size_t i = 0; i < NKEYS; i++)
        fprintf(f, "%s=%s\n", KEYS[i].key, (const char *)s + KEYS[i].offset);
    return fclose(f) == 0;
}
