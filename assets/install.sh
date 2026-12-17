#!/bin/sh
# TinyPoly Linux 설치 스크립트 (.tar.gz 묶음에 함께 들어감)
#
# 메뉴 항목의 Exec를 설치한 프로그램의 전체 경로로 바꿔 써서,
# <prefix>/bin이 PATH에 없어도 메뉴에서 켜지게 함
# (Debian은 ~/.local/bin이 로그인할 때 이미 있어야 PATH에 넣어 줌)
set -e

usage() {
    cat <<'EOF'
Usage:
  ./install.sh                     install to ~/.local (as root: /usr/local)
  ./install.sh <prefix>            install to another prefix, e.g. /opt/tinypoly
  ./install.sh --uninstall [dir]   remove what this script installed
EOF
}

uninstall=0
case "$1" in
    -h|--help) usage; exit 0 ;;
    --uninstall) uninstall=1; shift ;;
    -*) usage >&2; exit 1 ;;
esac

if [ -n "$1" ]; then
    prefix=$1
elif [ "$(id -u)" = 0 ]; then
    prefix=/usr/local
else
    prefix=$HOME/.local
fi
case "$prefix" in
    /*) ;;
    *) prefix=$(pwd)/$prefix ;;
esac
prefix=${prefix%/}

here=$(cd "$(dirname "$0")" && pwd)
bin=$prefix/bin/TinyPoly
apps=$prefix/share/applications
desktop=$apps/tinypoly.desktop
icons=$prefix/share/icons/hicolor
icon=$icons/256x256/apps/tinypoly.png
doc=$prefix/share/doc/tinypoly

# 메뉴·아이콘 캐시를 새로 고침 (도구가 없거나 실패해도 괜찮음)
refresh() {
    command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database -q "$apps" 2>/dev/null || true
    command -v gtk-update-icon-cache >/dev/null 2>&1 && gtk-update-icon-cache -q -t "$icons" 2>/dev/null || true
    for k in kbuildsycoca6 kbuildsycoca5; do
        if command -v "$k" >/dev/null 2>&1; then "$k" >/dev/null 2>&1 || true; break; fi
    done
}

if [ "$uninstall" = 1 ]; then
    rm -f "$bin" "$desktop" "$icon"
    rm -rf "$doc"
    refresh
    echo "TinyPoly removed from $prefix"
    exit 0
fi

install -Dm755 "$here/bin/TinyPoly" "$bin"
install -Dm644 "$here/share/icons/hicolor/256x256/apps/tinypoly.png" "$icon"
install -Dm644 "$here/share/doc/tinypoly/LICENSE.txt" "$doc/LICENSE.txt"
install -Dm644 "$here/share/doc/tinypoly/LICENSE-font.txt" "$doc/LICENSE-font.txt"

# Exec에는 전체 경로를 따옴표로 (공백이 있어도 됨). sed에서 특별한 글자는 이스케이프
mkdir -p "$apps"
esc=$(printf '%s' "$bin" | sed 's/[\\&|]/\\&/g')
sed "s|^Exec=.*|Exec=\"$esc\"|" "$here/share/applications/tinypoly.desktop" > "$desktop"
chmod 644 "$desktop"

refresh
echo "TinyPoly installed: $bin"
echo "It is in the application menu. To remove it: $0 --uninstall${1:+ \"$prefix\"}"
