"""Generate theme-tinted toolbar masks from the reference-style sprite."""
from pathlib import Path
from PIL import Image

root = Path(__file__).resolve().parents[1]
sprite_path = root / "tools" / "NavigationCommandGlyphs.png"
with Image.open(sprite_path) as image:
    sprite = image.convert("L")
if sprite.size != (7 * 192, 192):
    raise ValueError("The command icon sprite must contain seven 192px cells.")
images = [sprite.crop((i * 192, 0, (i + 1) * 192, 192)) for i in range(7)]

lines = ["#pragma once", "#include <cstdint>", "namespace TharaNav {", "// Monochrome command icons generated from the editable reference-style sprite."]
for size in (16, 20, 24, 32, 40, 48):
    lines.append("static const uint8_t ModernIcon%d[7][%d] = {" % (size, size*size))
    for image in images:
        mask = image.resize((size, size), Image.Resampling.LANCZOS)
        data = list(mask.tobytes())
        lines.append("  {")
        for row in range(size):
            lines.append("    " + ",".join(str(x) for x in data[row*size:(row+1)*size]) + ",")
        lines.append("  },")
    lines.append("};")
lines.extend([
    "inline unsigned ModernIconAlpha(unsigned icon, int x, int y, int size) {",
    "    if (icon >= 9 || size <= 0 || x < 0 || y < 0 || x >= size || y >= size) return 0;",
    "    if (icon >= 7) {",
    "        unsigned coverage = 0;",
    "        for (int sy = 0; sy < 4; ++sy) for (int sx = 0; sx < 4; ++sx) {",
    "            int u = (x * 4 + sx) * 16 / (size * 4), v = (y * 4 + sy) * 16 / (size * 4);",
    "            bool on = icon == 7 ?",
    "                (((u == 2 || u == 13) && v >= 3 && v <= 12) || ((v == 2 || v == 13) && u >= 3 && u <= 12) ||",
    "                 (u >= 5 && u <= 7 && v == u + 3) || (u >= 7 && u <= 11 && v == 17 - u)) :",
    "                ((v == 4 || v == 7 || v == 10) && ((u >= 3 && u <= 4) || (u >= 6 && u <= 12)));",
    "            if (on) ++coverage;",
    "        }",
    "        return (coverage * 255u + 8u) / 16u;",
    "    }",
    "    // Choose the nearest purpose-rendered mask; favor downscaling on a tie.",
    "    const int sizes[] = {16, 20, 24, 32, 40, 48};",
    "    const uint8_t *masks[] = {ModernIcon16[icon], ModernIcon20[icon], ModernIcon24[icon],",
    "                              ModernIcon32[icon], ModernIcon40[icon], ModernIcon48[icon]};",
    "    int chosen = 0;",
    "    for (int i = 1; i < 6; ++i) {",
    "        int before = sizes[chosen] > size ? sizes[chosen] - size : size - sizes[chosen];",
    "        int after = sizes[i] > size ? sizes[i] - size : size - sizes[i];",
    "        if (after <= before) chosen = i;",
    "    }",
    "    const int source = sizes[chosen];",
    "    const uint8_t *mask = masks[chosen];",
    "    const int max = (source - 1) * 256;",
    "    int fx = ((2*x+1)*source*128/size)-128, fy = ((2*y+1)*source*128/size)-128;",
    "    if (fx < 0) fx = 0;",
    "    if (fy < 0) fy = 0;",
    "    if (fx > max) fx = max;",
    "    if (fy > max) fy = max;",
    "    const int ix = fx/256, iy = fy/256, nx = ix+1 < source ? ix+1 : ix, ny = iy+1 < source ? iy+1 : iy;",
    "    const unsigned dx = fx%256, dy = fy%256;",
    "    const unsigned top = mask[iy*source+ix]*(256-dx) + mask[iy*source+nx]*dx;",
    "    const unsigned bottom = mask[ny*source+ix]*(256-dx) + mask[ny*source+nx]*dx;",
    "    return (top*(256-dy) + bottom*dy + 32768u) / 65536u;",
    "}", "}", ""
])
root = Path(__file__).resolve().parents[1]
(root / "src/Native/ModernFallbackIcons.h").write_text("\n".join(lines))

