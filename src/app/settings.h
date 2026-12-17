#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdbool.h>

/* 앱 설정: 프로젝트와 상관없이 이 컴퓨터에 남는 값. 한 줄에 key=value 하나인 글 파일.
   Windows  %APPDATA%/TinyPoly/settings.ini
   macOS    ~/Library/Application Support/TinyPoly/settings.ini
   Linux    $XDG_CONFIG_HOME/tinypoly/settings.ini (없으면 ~/.config/tinypoly)
   모르는 key는 무시하고, 저장할 때는 아는 key만 쓴다. 새 설정은 Settings에 칸을 더하고
   settings.c의 KEYS 표에 한 줄을 더하면 된다. */

typedef struct {
    char lang[16];     /* UI 언어 코드 ("ko", "zh-Hant" ...). 비어 있으면 시스템 언어를 따름 */
    char theme[16];    /* UI 테마: "light" 또는 "dark". 비어 있거나 모르면 light */
} Settings;

void SettingsDefaults(Settings *s);
/* 파일이 없거나 읽지 못하면 기본값으로 두고 false */
bool SettingsLoad(Settings *s);
bool SettingsSave(const Settings *s);
const char *SettingsPath(void);   /* 설정 파일 경로 (정하지 못하면 "") */

#endif
