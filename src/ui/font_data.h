#ifndef TINYPOLY_FONT_DATA_H
#define TINYPOLY_FONT_DATA_H

/* 실행 파일 안에 넣은 assets/fonts 의 파일들 (글꼴과 그 라이선스 OFL.txt).
   빌드할 때 cmake/embed_files.cmake가 채운다. 그래서 배포할 때 fonts 폴더가 필요 없다 */
typedef struct {
    const char *name;
    const unsigned char *data;
    int size;
} EmbeddedFile;

extern const EmbeddedFile EMBEDDED_FILES[];
extern const int EMBEDDED_FILE_COUNT;

#endif
