cmake_minimum_required(VERSION 3.25)

project(TinyPoly
    VERSION 0.6.2
    LANGUAGES C
)

# C23
set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
)

# macOS는 TinyPoly.app 번들로 만듦 (아이콘 assets/icon.icns, Info.plist는 cmake/Info.plist.in)
add_executable(TinyPoly MACOSX_BUNDLE ${SOURCES})

# 아이콘 파일들은 tools/make_icon.py로 만듦
if(WIN32)
    # exe 아이콘과 버전 정보 (파일 속성 > 자세히)
    enable_language(RC)
    set(TINYPOLY_ICO "${CMAKE_CURRENT_SOURCE_DIR}/assets/icon.ico")
    configure_file(cmake/tinypoly.rc.in "${CMAKE_BINARY_DIR}/gen/tinypoly.rc" @ONLY)
    target_sources(TinyPoly PRIVATE "${CMAKE_BINARY_DIR}/gen/tinypoly.rc")
    # Release는 콘솔 창 없이 (Debug는 로그를 보도록 콘솔을 띄움)
    if(MSVC)
        target_link_options(TinyPoly PRIVATE $<$<CONFIG:Release>:/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup>)
    else()
        target_link_options(TinyPoly PRIVATE $<$<CONFIG:Release>:-mwindows>)
    endif()
elseif(APPLE)
    set(ICNS "${CMAKE_CURRENT_SOURCE_DIR}/assets/icon.icns")
    target_sources(TinyPoly PRIVATE "${ICNS}")
    set_source_files_properties("${ICNS}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    set_target_properties(TinyPoly PROPERTIES
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Info.plist.in"
        MACOSX_BUNDLE_BUNDLE_NAME "TinyPoly"
        MACOSX_BUNDLE_GUI_IDENTIFIER "io.github.minkee009.tinypoly"
        MACOSX_BUNDLE_ICON_FILE "icon.icns"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}")
    # Finder는 번들 폴더가 처음 생길 때(아이콘·Info.plist가 들어가기 전) 모습을 기억하므로
    # 다 만든 뒤 번들의 수정 시각을 바꿔 다시 읽게 함
    add_custom_command(TARGET TinyPoly POST_BUILD
        COMMAND touch "$<TARGET_BUNDLE_DIR:TinyPoly>"
        VERBATIM)
endif()

# Release는 디버그 기호를 빼서 작게 (macOS 링커는 -s를 안 씀)
if(NOT MSVC AND NOT APPLE)
    target_link_options(TinyPoly PRIVATE $<$<CONFIG:Release>:-s>)
endif()

target_include_directories(TinyPoly PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

# raylib: 설치된 패키지가 있으면 사용하고, 없으면 소스를 받아서 빌드
find_package(raylib 5.5 CONFIG QUIET)
if(NOT raylib_FOUND)
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES    OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG        5.5
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(raylib)
    if(APPLE AND CMAKE_C_COMPILER_ID MATCHES "Clang")
        target_compile_options(raylib PRIVATE "-Wno-tautological-compare")
    endif()
endif()

target_compile_definitions(TinyPoly PRIVATE TINYPOLY_VERSION="${PROJECT_VERSION}")

target_link_libraries(TinyPoly PRIVATE raylib)
if(NOT MSVC)
    target_link_libraries(TinyPoly PRIVATE m)
endif()

if(MSVC)
    target_compile_options(TinyPoly PRIVATE /W4)
else()
    target_compile_options(TinyPoly PRIVATE -Wall -Wextra -Wpedantic)
endif()

set_target_properties(TinyPoly PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# Windows: raylib을 DLL로 쓰는 경우 exe 옆으로 복사
if(WIN32)
    add_custom_command(TARGET TinyPoly POST_BUILD
        COMMAND "$<$<BOOL:$<TARGET_RUNTIME_DLLS:TinyPoly>>:${CMAKE_COMMAND};-E;copy_if_different;$<TARGET_RUNTIME_DLLS:TinyPoly>;$<TARGET_FILE_DIR:TinyPoly>>"
        COMMAND_EXPAND_LISTS)
endif()

# UI 글꼴 (assets/fonts): 글꼴과 OFL.txt를 C 배열로 바꿔 실행 파일 안에 넣음. 배포할 때 fonts 폴더가 필요 없음
file(GLOB FONT_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/*")
set(FONT_DATA_C "${CMAKE_BINARY_DIR}/gen/font_data.c")
add_custom_command(
    OUTPUT "${FONT_DATA_C}"
    COMMAND ${CMAKE_COMMAND} -DIN_DIR=${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts -DOUT=${FONT_DATA_C}
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_files.cmake"
    DEPENDS ${FONT_FILES} "${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_files.cmake"
    COMMENT "Embedding UI fonts"
    VERBATIM)
target_sources(TinyPoly PRIVATE "${FONT_DATA_C}")

add_custom_target(run
    COMMAND $<TARGET_FILE:TinyPoly>
    DEPENDS TinyPoly
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    USES_TERMINAL)

# 배포용: cmake --install build/<OS> --config Release --component app --prefix <폴더>
#   (--component app: 받아서 빌드한 raylib의 헤더·라이브러리는 빼고 TinyPoly 것만)
#   Windows  TinyPoly.exe
#   macOS    TinyPoly.app
#   Linux    bin/TinyPoly, share/applications/tinypoly.desktop, share/icons/.../tinypoly.png
#            (tar.gz에는 install.sh도 들어감)
# 모든 OS에 LICENSE 와 글꼴 라이선스(OFL.txt)를 함께 넣음
include(GNUInstallDirs)
if(WIN32 OR APPLE)
    install(TARGETS TinyPoly RUNTIME DESTINATION . COMPONENT app BUNDLE DESTINATION . COMPONENT app)
    set(DOC_DIR .)
else()
    install(TARGETS TinyPoly RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT app)
    install(FILES assets/tinypoly.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications COMPONENT app)
    install(FILES assets/icon.png DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps
            RENAME tinypoly.png COMPONENT app)
    set(DOC_DIR ${CMAKE_INSTALL_DATADIR}/doc/tinypoly)
    # tar.gz 맨 위의 설치 스크립트. 묶음에만 넣고 --component app 설치에는 안 넣음
    install(PROGRAMS assets/install.sh DESTINATION . COMPONENT pkg)
endif()
install(FILES LICENSE DESTINATION ${DOC_DIR} RENAME LICENSE.txt COMPONENT app)
install(FILES assets/fonts/OFL.txt DESTINATION ${DOC_DIR} RENAME LICENSE-font.txt COMPONENT app)

# 압축 파일: cmake --build --preset release --target package
#   Windows/Linux는 zip/tar.gz, macOS는 dmg (TinyPoly.app을 끌어다 놓는 창)
set(CPACK_PACKAGE_NAME "TinyPoly")
set(CPACK_PACKAGE_VENDOR "TinyPoly")
set(CPACK_PACKAGE_FILE_NAME "TinyPoly-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}")
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}/dist")
set(CPACK_STRIP_FILES ON)
if(WIN32 OR APPLE)
    set(CPACK_COMPONENTS_ALL app)
else()
    set(CPACK_COMPONENTS_ALL app pkg)
endif()
set(CPACK_ARCHIVE_COMPONENT_INSTALL ON)
set(CPACK_COMPONENTS_GROUPING ALL_COMPONENTS_IN_ONE)
set(CPACK_COMPONENT_INCLUDE_TOPLEVEL_DIRECTORY ON)
if(WIN32)
    set(CPACK_GENERATOR ZIP)
elseif(APPLE)
    set(CPACK_GENERATOR DragNDrop)
    set(CPACK_DMG_VOLUME_NAME "TinyPoly")
else()
    set(CPACK_GENERATOR TGZ)
endif()
include(CPack)
