"""src/app/icon.c의 도트 그림과 색으로 아이콘 파일들을 만든다.

    assets/icon.ico   Windows exe 아이콘
    assets/icon.icns  macOS 앱 번들 아이콘
    assets/icon.png   Linux 바탕화면 아이콘 (256px)
    docs/icon.png     README (128px)

    python tools/make_icon.py

그림(ICON_ART)과 색(IconColor)은 icon.c 한 곳에만 있다. 바꾸면 이 스크립트를 다시 돌려서
결과 파일을 함께 커밋할 것. 표준 라이브러리만 쓴다.
"""
import re
import struct
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ICON_C = ROOT / 'src' / 'app' / 'icon.c'


def between(src, begin, end):
    return src[src.index(begin):src.index(end)]


def read_icon():
    src = ICON_C.read_text(encoding='utf-8')
    rows = re.findall(r'"([^"]*)"', between(src, 'ICON_ART_BEGIN', 'ICON_ART_END'))
    n = len(rows)
    assert n > 0 and all(len(r) == n for r in rows), 'icon art must be square'
    colors = {}
    for ch, r, g, b, a in re.findall(
            r"case '(.)': return \(Color\)\{\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+)\s*\}",
            between(src, 'ICON_COLORS_BEGIN', 'ICON_COLORS_END')):
        colors[ch] = (int(r), int(g), int(b), int(a))
    missing = set(''.join(rows)) - set(colors) - {'.'}
    assert not missing, f'no color for {missing}'
    return [[colors.get(ch, (0, 0, 0, 0)) for ch in row] for row in rows]


def scale_up(px, s):
    return [[p for p in row for _ in range(s)] for row in px for _ in range(s)]


def half(px):
    """2x2 평균으로 절반 크기 (16px처럼 그림보다 작은 크기용). 투명도를 고려해 색을 섞는다."""
    out = []
    for y in range(0, len(px), 2):
        row = []
        for x in range(0, len(px[0]), 2):
            q = [px[y][x], px[y][x + 1], px[y + 1][x], px[y + 1][x + 1]]
            a = sum(p[3] for p in q)
            if a == 0:
                row.append((0, 0, 0, 0))
                continue
            rgb = tuple(round(sum(p[i] * p[3] for p in q) / a) for i in range(3))
            row.append(rgb + (round(a / 4),))
        out.append(row)
    return out


def png(px):
    n = len(px)
    raw = bytearray()
    for row in px:
        raw.append(0)
        for p in row:
            raw += bytes(p)

    def chunk(tag, data):
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data) & 0xffffffff)

    return (b'\x89PNG\r\n\x1a\n'
            + chunk(b'IHDR', struct.pack('>IIBBBBB', n, n, 8, 6, 0, 0, 0))
            + chunk(b'IDAT', zlib.compress(bytes(raw), 9))
            + chunk(b'IEND', b''))


def ico(images):
    data = [png(px) for px in images]
    out = struct.pack('<HHH', 0, 1, len(data))
    offset = 6 + 16 * len(data)
    for px, d in zip(images, data):
        n = len(px)
        out += struct.pack('<BBBBHHII', n % 256, n % 256, 0, 0, 1, 32, len(d), offset)
        offset += len(d)
    return out + b''.join(data)


def icns(px):
    """PNG를 담는 macOS 아이콘. 종류 이름마다 픽셀 크기가 정해져 있다 (@2x는 두 배 크기)"""
    kinds = [(b'icp4', 16), (b'icp5', 32), (b'icp6', 64), (b'ic07', 128), (b'ic08', 256),
             (b'ic09', 512), (b'ic10', 1024), (b'ic11', 32), (b'ic12', 64), (b'ic13', 256), (b'ic14', 512)]
    body = b''
    for tag, size in kinds:
        d = png(sized(px, size))
        body += tag + struct.pack('>I', 8 + len(d)) + d
    return b'icns' + struct.pack('>I', 8 + len(body)) + body


def sized(px, size):
    n = len(px)
    while n > size:
        px, n = half(px), n // 2
    assert size % n == 0, f'{size}px is not a multiple of the {n}px art'
    return scale_up(px, size // n)


def main():
    px = read_icon()
    (ROOT / 'assets').mkdir(exist_ok=True)
    (ROOT / 'assets' / 'icon.ico').write_bytes(ico([sized(px, s) for s in (16, 32, 64, 128, 256)]))
    (ROOT / 'assets' / 'icon.icns').write_bytes(icns(px))
    (ROOT / 'assets' / 'icon.png').write_bytes(png(sized(px, 256)))
    (ROOT / 'docs' / 'icon.png').write_bytes(png(sized(px, 128)))   # README


if __name__ == '__main__':
    main()
