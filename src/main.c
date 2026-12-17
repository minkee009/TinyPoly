#include "app/app.h"
#include "app/window.h"
#include "app/project.h"

int main(void) {
    if (!WindowOpen()) return 1;

    static App app;
    AppInit(&app);
    for (;;) {
        /* 닫기 버튼(macOS는 cmd+Q도): 저장하지 않은 변경이 있으면 묻고, 확인되면 끝낸다 */
        if (WindowShouldClose()) ProjectQuit(&app);
        if (ProjectShouldQuit()) break;
        AppUpdate(&app);
        AppDraw(&app);
    }

    CloseWindow();
    AppShutdown(&app);
    return 0;
}
