"""Create original 32px open-hand and closed-hand Windows cursors."""
from pathlib import Path
import struct
from PIL import Image, ImageDraw

out = Path(__file__).resolve().parents[1] / 'src' / 'Resources'
scale = 4

def create(name, gripping):
    canvas = Image.new('RGBA', (32 * scale, 32 * scale))
    draw = ImageDraw.Draw(canvas)
    def polygon(points, fill, width=0, outline=None):
        p = [(int(x*scale), int(y*scale)) for x,y in points]
        draw.polygon(p, fill=fill)
        if outline:
            draw.line(p + [p[0]], fill=outline, width=width*scale, joint='curve')
    ink, paper = (30, 30, 30, 255), (255, 255, 255, 255)
    if not gripping:
        polygon([(8,18),(7,15),(8,13),(10,14),(11,16),(11,7),(12,5),(14,5),(15,7),
                 (15,5),(16,3),(18,3),(19,5),(19,7),(20,5),(22,5),(23,7),(23,9),
                 (24,8),(26,9),(26,18),(25,23),(23,27),(21,29),(13,29),(10,26),(8,22),(5,19),(5,17),(6,16)], paper, 1, ink)
        for x,y1,y2 in [(15,7,14),(19,7,14),(23,9,15)]:
            draw.line([(x*scale,y1*scale),(x*scale,y2*scale)], fill=ink, width=scale)
    else:
        polygon([(8,18),(7,15),(8,13),(10,13),(11,14),(11,11),(12,9),(14,9),(15,10),
                 (16,8),(18,8),(19,10),(20,9),(22,9),(23,11),(24,10),(26,11),
                 (27,13),(27,19),(26,24),(23,28),(13,28),(10,26),(8,22),(6,20),(6,18)], paper, 1, ink)
        for x in (15,19,23):
            draw.line([(x*scale,11*scale),(x*scale,16*scale)], fill=ink, width=scale)
        draw.line([(8*scale,16*scale),(12*scale,20*scale),(16*scale,20*scale)], fill=ink, width=scale, joint='curve')
    im = canvas.resize((32, 32), Image.Resampling.LANCZOS)
    # CUR directory plus uncompressed bottom-up BITMAPINFOHEADER, BGRA pixels, and 1bpp AND mask.
    stride = ((32 + 31) // 32) * 4
    mask = bytearray(stride * 32)
    pixels = bytearray()
    for y in range(31, -1, -1):
        for x in range(32):
            r,g,b,a = im.getpixel((x,y))
            pixels.extend((b,g,r,a))
            if a == 0: mask[(31-y)*stride + x//8] |= 0x80 >> (x % 8)
    dib = struct.pack('<IiiHHIIiiII', 40, 32, 64, 1, 32, 0, len(pixels), 0, 0, 0, 0) + pixels + mask
    header = struct.pack('<HHH', 0, 2, 1)
    entry = struct.pack('<BBBBHHII', 32, 32, 0, 0, 15, 15, len(dib), 22)
    (out / name).write_bytes(header + entry + dib)

create('grab.cur', False)
create('grabbing.cur', True)
