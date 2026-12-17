# assets/fonts 의 파일(글꼴 + OFL.txt)을 C 배열로 바꿔 실행 파일 안에 넣는다.
# 사용: cmake -DIN_DIR=<폴더> -DOUT=<만들 .c> -P embed_files.cmake
# 만든 파일은 src/ui/font_data.h 의 EMBEDDED_FILES 표를 채운다.

file(GLOB files RELATIVE "${IN_DIR}" "${IN_DIR}/*")
list(SORT files)

set(body "/* cmake/embed_files.cmake가 만든 파일: 고치지 말 것 */\n#include \"ui/font_data.h\"\n\n")
set(table "")
set(i 0)
foreach(name IN LISTS files)
    if(IS_DIRECTORY "${IN_DIR}/${name}")
        continue()
    endif()
    file(READ "${IN_DIR}/${name}" hex HEX)
    string(LENGTH "${hex}" len)
    math(EXPR size "${len} / 2")
    # 64바이트마다 줄을 바꿈
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," hex "${hex}")
    string(REGEX REPLACE "((0x..,){64})" "\\1\n" hex "${hex}")
    string(APPEND body "static const unsigned char file_${i}[${size}] = {\n${hex}\n};\n\n")
    string(APPEND table "    { \"${name}\", file_${i}, ${size} },\n")
    math(EXPR i "${i} + 1")
endforeach()

string(APPEND body "const EmbeddedFile EMBEDDED_FILES[] = {\n${table}};\nconst int EMBEDDED_FILE_COUNT = ${i};\n")

# 내용이 같으면 다시 쓰지 않음 (다시 컴파일하지 않도록)
set(old "")
if(EXISTS "${OUT}")
    file(READ "${OUT}" old)
endif()
if(NOT old STREQUAL body)
    file(WRITE "${OUT}" "${body}")
endif()
