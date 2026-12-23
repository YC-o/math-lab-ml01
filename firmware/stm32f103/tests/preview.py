"""Render twelve actual test framebuffers as one lossless PNG."""
from pathlib import Path
from struct import pack
from zlib import compress, crc32

folder = max((Path(__file__).resolve().parents[1] / "host-build").glob("v10-*/preview.bin"),
             key=lambda p: p.stat().st_mtime_ns).parent
print(folder / "preview.png")
data = (folder / "preview.bin").read_bytes()
assert len(data) == 12 * 1024


def chunk(tag, body):
    return pack(">I", len(body)) + tag + body + pack(">I", crc32(tag + body))


def color(x, y):
    index, column = divmod(x, 132)
    row, y = divmod(y, 68)
    index += 3 * row
    if column >= 128 or y >= 64:
        return b"\x52\x5b\x62"
    byte = data[1024 * index + 128 * (y // 8) + column]
    return b"\xe9\xfc\xff" if byte & (1 << (y % 8)) else b"\x05\x10\x19"


scale = 3
width = 128 * 3 + 8
rows = bytearray()
height = 268
for y in range(height):
    line = b"".join(color(x, y) * scale for x in range(width))
    rows.extend((b"\0" + line) * scale)
header = pack(">2I5B", width * scale, height * scale, 8, 2, 0, 0, 0)
png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) + chunk(b"IDAT", compress(rows)) + chunk(b"IEND", b"")
(folder / "preview.png").write_bytes(png)
