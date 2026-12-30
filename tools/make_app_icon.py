"""assets/os2play.png and assets/os2play.ico (OS/2 format) from the program's own mark:
the rounded square with a "play" triangle that main.cpp draws.

usage: python tools/make_app_icon.py      (needs Pillow)"""
import os
import struct

from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TOP, BOTTOM = (0x4f, 0x9d, 0xff), (0x6a, 0x3f, 0xd1)


def mark(size, over=4):
    n = size * over
    ramp = Image.new('RGBA', (n, n))
    px = ramp.load()
    for y in range(n):
        for x in range(n):
            t = (x + y) / (2.0 * (n - 1))
            px[x, y] = tuple(round(a + (b - a) * t) for a, b in zip(TOP, BOTTOM)) + (255,)
    mask = Image.new('L', (n, n), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, n - 1, n - 1), radius=n * 0.22, fill=255)
    ImageDraw.Draw(ramp).polygon([(n * 0.36, n * 0.26), (n * 0.76, n * 0.5), (n * 0.36, n * 0.74)],
                                 fill=(255, 255, 255, 255))
    ramp.putalpha(mask)
    return ramp.resize((size, size), Image.LANCZOS)


def rows(values, width, bits):
    """Bottom-up bitmap rows of 1 or 8 bits per pixel, each padded to 4 bytes."""
    height = len(values) // width
    out = bytearray()
    for y in range(height - 1, -1, -1):
        line = values[y * width:(y + 1) * width]
        if bits == 8:
            row = bytearray(line)
        else:
            row = bytearray((width + 7) // 8)
            for x, v in enumerate(line):
                if v:
                    row[x // 8] |= 0x80 >> (x % 8)
        out += row + bytes(-len(row) % 4)
    return bytes(out)


def os2_parts(size):
    """One picture as an OS/2 colour icon: 8 bits per pixel and a transparency mask."""
    image = mark(size)
    alpha = [a >= 128 for a in image.getchannel('A').getdata()]
    paletted = image.convert('RGB').quantize(colors=255, method=Image.MEDIANCUT, dither=Image.NONE)
    colours = paletted.getpalette()[:255 * 3]
    colours += [0] * (255 * 3 - len(colours))
    # index 0 is black, which the masked-out pixels must have
    pixels = [(v + 1) if shown else 0 for v, shown in zip(paletted.getdata(), alpha)]
    palette = b'\0\0\0' + b''.join(bytes((colours[i + 2], colours[i + 1], colours[i])) for i in range(0, 765, 3))
    # the mask bitmap is twice as high: its lower half in the file marks the transparent pixels
    xor = rows([0] * (size * size), size, 1)
    hidden = rows([0 if shown else 1 for shown in alpha], size, 1)
    return (size, b'\0\0\0\xff\xff\xff', xor + hidden), (size, palette, rows(pixels, size, 8))


def write_ico(path, sizes):
    images = [os2_parts(s) for s in sizes]
    # headers of one picture: array header, mask header + 2 colours, colour header + 256 colours
    head = 14 + (14 + 12 + 6) + (14 + 12 + 768)
    data_at = head * len(images)
    headers, data = b'', b''
    for index, ((size, mask_pal, mask), (_, colour_pal, colour)) in enumerate(images):
        start = head * index
        following = start + head if index + 1 < len(images) else 0
        hot = size // 2
        mask_off = data_at + len(data)
        data += mask
        colour_off = data_at + len(data)
        data += colour
        headers += struct.pack('<2sIIHH', b'BA', 40, following, 0, 0)
        headers += struct.pack('<2sIhhI', b'CI', 26, hot, hot, mask_off) + struct.pack('<IHHHH', 12, size, size * 2, 1, 1)
        headers += mask_pal
        headers += struct.pack('<2sIhhI', b'CI', 26, hot, hot, colour_off) + struct.pack('<IHHHH', 12, size, size, 1, 8)
        headers += colour_pal
    with open(path, 'wb') as f:
        f.write(headers + data)


os.makedirs(os.path.join(ROOT, 'assets'), exist_ok=True)
mark(256).save(os.path.join(ROOT, 'assets', 'os2play.png'))
write_ico(os.path.join(ROOT, 'assets', 'os2play.ico'), [32, 40, 64])
print('assets/os2play.png, assets/os2play.ico')
