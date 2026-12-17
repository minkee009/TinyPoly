#ifndef PROJECT_H
#define PROJECT_H

#include "app/app.h"

/* 프로젝트 파일(.tpm) 작업. 경로가 필요하면 앱 안의 파일 탐색 창을 띄우고,
   확정되면 ProjectDialogUpdate에서 마저 처리한다.
   new / open / 떨군 .tpm / 창 닫기는 저장하지 않은 변경이 있으면 저장할지 먼저 묻는다 */
void ProjectNew(App *a);
void ProjectOpen(App *a);
void ProjectSave(App *a);              /* 아직 저장한 적 없으면 save_as */
void ProjectSaveAs(App *a);
void ProjectImportPNG(App *a);
void ProjectExport(App *a);            /* 내보내기 창의 설정(a->exp_*)대로 */
void ProjectHandleDrops(App *a);      /* 창에 떨군 .tpm/.png */

void ProjectQuit(App *a);             /* 창 닫기 요청 (확인 뒤 ProjectShouldQuit이 true) */
bool ProjectShouldQuit(void);

bool ProjectDialogOpen(void);         /* 파일 탐색 창이나 저장 확인 창이 떠 있는지 */
void ProjectDialogUpdate(App *a);     /* 매 프레임 mu_begin/mu_end 사이 */

#endif
