import math, os, struct, zlib

S = 256
px = bytearray(S * S * 4)

def put(x, y, r, g, b, a):
    if 0 <= x < S and 0 <= y < S:
        i = (y * S + x) * 4
        if a >= px[i + 3]:
            px[i:i + 4] = bytes((r, g, b, a))

ACC = (0x35, 0x74, 0xF0)
LIGHT = (0xDF, 0xE1, 0xE5)
cx = cy = S / 2

# eye outline: two circular arcs (vesica piscis), stroke ~14px
R = 150
off = 90
for deg in range(0, 36000):
    a = math.radians(deg / 100.0)
    for (ox, oy) in ((cx, cy - off), (cx, cy + off)):
        x = ox + R * math.cos(a)
        y = oy + R * math.sin(a)
        # keep only the part inside the other circle -> almond shape
        other = (cx, cy + off) if oy < cy else (cx, cy - off)
        if (x - other[0]) ** 2 + (y - other[1]) ** 2 <= R * R:
            for dx in range(-7, 8):
                for dy in range(-7, 8):
                    if dx * dx + dy * dy <= 49:
                        put(int(x + dx), int(y + dy), *ACC, 255)

# iris + highlight
for y in range(S):
    for x in range(S):
        if (x - cx) ** 2 + (y - cy) ** 2 <= 44 ** 2:
            put(x, y, *ACC, 255)
        if (x - cx - 16) ** 2 + (y - cy + 16) ** 2 <= 12 ** 2:
            put(x, y, *LIGHT, 255)

def png_chunk(tag, data):
    c = struct.pack(">I", len(data)) + tag + data
    return c + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

raw = b"".join(b"\x00" + bytes(px[y * S * 4:(y + 1) * S * 4]) for y in range(S))
png = (b"\x89PNG\r\n\x1a\n"
       + png_chunk(b"IHDR", struct.pack(">IIBBBBB", S, S, 8, 6, 0, 0, 0))
       + png_chunk(b"IDAT", zlib.compress(raw, 9))
       + png_chunk(b"IEND", b""))
root = os.path.join(os.path.dirname(__file__), "..", "resources")
ico = (struct.pack("<HHH", 0, 1, 1)
       + struct.pack("<BBBBHHII", 0, 0, 0, 0, 1, 32, len(png), 22) + png)
open(os.path.join(root, "app.ico"), "wb").write(ico)
os.makedirs(os.path.join(root, "icons"), exist_ok=True)
open(os.path.join(root, "icons", "eye.png"), "wb").write(png)
print("wrote app.ico and icons/eye.png")
