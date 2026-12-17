"""src/ui/cursor.c의 도트 커서 그림으로 README용 docs/cursors.png를 만든다.

    python tools/make_cursors.py

커서 그림이나 색을 바꾸면 이 스크립트를 다시 돌려서 결과 파일을 함께 커밋할 것. 표준 라이브러리만 쓴다.
커서마다 같은 크기의 회색 타일 가운데에 놓고 앱처럼 오른쪽 아래 그림자를 넣는다.
타일 바깥은 투명. 타일은 GitHub 다크 모드에서도 검은 테두리(스포이드 몸통 등)가 보이게 하려는 것.
"""
import re
import struct
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SCALE = 8                      # 도트 1칸 = 8px (한 줄 800px: GitHub README 폭에서 줄어들지 않고 선명하게)
CELL = 20                      # 커서 한 칸 크기 (도트 단위, 그림 최대 16 + 그림자 1 + 여백)
GAP = 1                        # 타일 바깥 투명 여백 (도트)
TILE = (170, 177, 187, 255)    # 타일 색: 테두리(어두움)와 채움(밝음) 둘 다 잘 보이는 중간 실버 회색
ORDER = [                      # 한 줄씩: 선택/변형, 칠하기/화면 이동
    ['ARROW', 'MOVE', 'ROTATE', 'SCALE', 'CROSS'],
    ['PEN', 'PICKER', 'BUCKET', 'HAND', 'GRAB'],
]
DYN = (70, 150, 230, 255)      # 'C' 자리(현재 색 / 커서 아래 색)에 넣을 예시 색


def read_source():
    return (ROOT / 'src' / 'ui' / 'cursor.c').read_text(encoding='utf-8')


def read_arts(src):
    """[CURSOR_NAME] = { { "rows", ... }, hx, hy } 블록에서 줄 그림만 뽑는다."""
    arts = {}
    for m in re.finditer(r'\[CURSOR_(\w+)\]\s*=\s*\{\s*\{(.*?)\}', src, re.S):
        arts[m.group(1)] = re.findall(r'"([^"]*)"', m.group(2))
    return arts


def read_colors(src):
    """DrawArt 안의 색 상수를 그대로 읽어서 앱과 색이 어긋나지 않게 한다."""
    def color(name):
        m = re.search(r'\b' + name + r'\s*=\s*\{\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+)\s*\}', src)
        return tuple(int(v) for v in m.groups())
    return {'X': color('outline'), 'W': color('fill'), 'A': color('accent'), 'C': DYN}, color('shadow')


def over(dst, src):
    """src를 dst 위에 알파 합성 (둘 다 RGBA 0~255)."""
    sa = src[3] / 255
    da = dst[3] / 255
    a = sa + da * (1 - sa)
    if a == 0:
        return (0, 0, 0, 0)
    rgb = [round((src[i] * sa + dst[i] * da * (1 - sa)) / a) for i in range(3)]
    return (*rgb, round(a * 255))


def sheet(arts, colors, shadow):
    cols = max(len(r) for r in ORDER)
    w, h = CELL * cols, CELL * len(ORDER)
    dots = [[(0, 0, 0, 0)] * w for _ in range(h)]
    for j, line in enumerate(ORDER):
        for i, name in enumerate(line):
            draw_cell(dots, i * CELL, j * CELL, arts[name], colors, shadow)
    return dots


def draw_cell(dots, cx, cy, rows, colors, shadow):
    # 타일 (모서리 한 칸씩 깎아 도트 느낌으로 둥글게)
    a, b = GAP, CELL - GAP - 1
    for y in range(a, b + 1):
        for x in range(a, b + 1):
            if x in (a, b) and y in (a, b):
                continue
            dots[cy + y][cx + x] = TILE
    # 실제 그림 영역(+그림자 1칸)으로 가운데 정렬
    ys = [y for y, r in enumerate(rows) if r.strip()]
    xs = [x for r in rows for x, c in enumerate(r) if c != ' ']
    x0, x1, y0, y1 = min(xs), max(xs), min(ys), max(ys)
    ox = cx + (CELL - (x1 - x0 + 2)) // 2 - x0
    oy = cy + (CELL - (y1 - y0 + 2)) // 2 - y0
    for pass_ in range(2):                    # 그림자 먼저 (오른쪽 아래로 한 칸), 앱과 같은 순서
        for y, r in enumerate(rows):
            for x, c in enumerate(r):
                if c == ' ':
                    continue
                if pass_ == 0:
                    dots[oy + y + 1][ox + x + 1] = over(dots[oy + y + 1][ox + x + 1], shadow)
                else:
                    dots[oy + y][ox + x] = colors.get(c, colors['W'])


def png(dots, scale):
    h, w = len(dots) * scale, len(dots[0]) * scale
    raw = bytearray()
    for y in range(h):
        raw.append(0)
        for x in range(w):
            raw += bytes(dots[y // scale][x // scale])

    def chunk(tag, data):
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data) & 0xffffffff)

    return (b'\x89PNG\r\n\x1a\n'
            + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0))
            + chunk(b'IDAT', zlib.compress(bytes(raw), 9))
            + chunk(b'IEND', b''))


def main():
    src = read_source()
    arts = read_arts(src)
    missing = [n for line in ORDER for n in line if n not in arts]
    assert not missing, f'cursor.c에 없는 커서: {missing}'
    colors, shadow = read_colors(src)
    (ROOT / 'docs' / 'cursors.png').write_bytes(png(sheet(arts, colors, shadow), SCALE))


if __name__ == '__main__':
    main()
