import os
from PIL import Image, ImageDraw, ImageFont

OUT_DIR = "assets_new"
os.makedirs(OUT_DIR, exist_ok=True)

def clamp(v):
    return max(0, min(255, int(round(v))))

def lerp_rgb(c_light, c_dark, t):
    return tuple(clamp(c_light[i] + (c_dark[i] - c_light[i]) * t) for i in range(3))

def load_bold_font(pt_size):
    for name in ("arialbd.ttf", "segoeuib.ttf", "calibrib.ttf", "DejaVuSans-Bold.ttf"):
        try:
            return ImageFont.truetype(name, pt_size)
        except OSError:
            continue
    return ImageFont.load_default()

def make_tile(label, base_rgb, out_path, size=100):
    img = Image.new("RGBA", (size, size), (0, 0, 0, 255))
    px = img.load()
    r0, g0, b0 = base_rgb
    lum_base = 0.299 * r0 + 0.587 * g0 + 0.114 * b0

    # 1. Full-bleed diagonal gradient + beveled frame (0..8 px)
    for y in range(size):
        for x in range(size):
            t = (x + y) / (2.0 * (size - 1))
            scale = 1.24 - 0.52 * t
            r, g, b = clamp(r0 * scale), clamp(g0 * scale), clamp(b0 * scale)

            d = min(x, y, size - 1 - x, size - 1 - y)
            if d < 8:
                bevel = 1.28 if (x < 8 or y < 8) else 0.70
                if 3 <= d <= 4:
                    bevel = 0.84
                r, g, b = clamp(r * bevel), clamp(g * bevel), clamp(b * bevel)
            elif y < size * 0.42:
                gloss = 1.0 + 0.14 * (1.0 - y / (size * 0.42))
                r, g, b = clamp(r * gloss), clamp(g * gloss), clamp(b * gloss)

            px[x, y] = (r, g, b, 255)

    # 2. Auto-fit label to ~78% of inner width (supports 2-line labels like "3x\nC")
    lines = label.split("\n")
    inner_target = int(size * 0.78)
    max_h = int(size * 0.74)
    pt = int(size * (0.48 if len(lines) == 1 else 0.34))
    font = load_bold_font(pt)
    probe = ImageDraw.Draw(img)

    while pt > 12:
        widths = [probe.textbbox((0, 0), ln, font=font)[2] - probe.textbbox((0, 0), ln, font=font)[0] for ln in lines]
        total_h = sum(probe.textbbox((0, 0), ln, font=font)[3] - probe.textbbox((0, 0), ln, font=font)[1] for ln in lines) + (len(lines) - 1) * 3
        if max(widths) <= inner_target and total_h <= max_h:
            break
        pt -= 1
        font = load_bold_font(pt)

    mask = Image.new("L", (size, size), 0)
    mask_draw = ImageDraw.Draw(mask)
    line_boxes = [mask_draw.textbbox((0, 0), ln, font=font) for ln in lines]
    line_heights = [b[3] - b[1] for b in line_boxes]
    gap = 3 if len(lines) > 1 else 0
    total_h = sum(line_heights) + gap * (len(lines) - 1)
    cur_y = (size - total_h) // 2

    coords = []
    for ln, b, lh in zip(lines, line_boxes, line_heights):
        lw = b[2] - b[0]
        lx = (size - lw) // 2 - b[0]
        ly = cur_y - b[1]
        coords.append((ln, lx, ly))
        mask_draw.text((lx, ly), ln, font=font, fill=255)
        cur_y += lh + gap

    # 3. Emboss drop shadow + highlight
    draw = ImageDraw.Draw(img)
    for ln, lx, ly in coords:
        draw.text((lx + 2, ly + 2), ln, font=font, fill=(10, 10, 10, 225))
        draw.text((lx - 1, ly - 1), ln, font=font, fill=(clamp(r0 * 1.45 + 55), clamp(g0 * 1.45 + 55), clamp(b0 * 1.45 + 55), 210))

    # 4. Metallic gradient text fill (high-contrast on dark tiles, tinted to each tile's hue)
    text_grad = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    tpx = text_grad.load()
    boost = 2.15 if lum_base < 75 else (1.55 if lum_base < 135 else 1.18)
    lift = 95 if lum_base < 75 else (45 if lum_base < 135 else 18)
    for y in range(size):
        ty_norm = y / float(size - 1)
        s = boost * (1.22 - 0.38 * ty_norm)
        tr = clamp(r0 * s + lift * (1.0 - 0.5 * ty_norm))
        tg = clamp(g0 * s + lift * (1.0 - 0.5 * ty_norm))
        tb = clamp(b0 * s + lift * (1.0 - 0.5 * ty_norm))
        for x in range(size):
            tpx[x, y] = (tr, tg, tb, 255)

    img.paste(text_grad, (0, 0), mask)
    img.save(out_path, "PNG")

# Build the 80 new tiles with light-to-dark color ramps across 2..10
tiles = []

# 1. Letter multipliers 5L..10L (Cyan/Blue ramp, light -> dark)
for n in range(5, 11):
    rgb = lerp_rgb((120, 210, 245), (12, 65, 130), (n - 2) / 8.0)
    tiles.append((f"{n}L", rgb, f"tile_{n}L.png"))

# 2. Word multipliers 5W..10W (Coral/Crimson ramp, light -> dark)
for n in range(5, 11):
    rgb = lerp_rgb((245, 135, 125), (135, 15, 25), (n - 2) / 8.0)
    tiles.append((f"{n}W", rgb, f"tile_{n}W.png"))

# 3. Consonants 3x..10x (Emerald/Forest Green ramp, light -> dark)
for n in range(3, 11):
    rgb = lerp_rgb((115, 220, 145), (12, 95, 42), (n - 2) / 8.0)
    tiles.append((f"{n}×C", rgb, f"tile_{n}C.png"))

# 4. Vowels 2x, 4x..10x (Amber/Orange-Brown ramp, light -> dark)
for n in tuple(x for x in range(2, 11) if x != 3):
    rgb = lerp_rgb((245, 195, 95), (145, 65, 10), (n - 2) / 8.0)
    tiles.append((f"{n}×V", rgb, f"tile_{n}V.png"))

# 5. Vertical symmetry 3x..10x (Violet/Indigo ramp, light -> dark)
for n in range(3, 11):
    rgb = lerp_rgb((175, 145, 245), (55, 22, 135), (n - 2) / 8.0)
    tiles.append((f"{n}×VS", rgb, f"tile_{n}VS.png"))

# 6. Horizontal symmetry 2x, 4x..10x (Magenta/Plum ramp, light -> dark)
for n in tuple(x for x in range(2, 11) if x != 3):
    rgb = lerp_rgb((235, 135, 205), (125, 18, 95), (n - 2) / 8.0)
    tiles.append((f"{n}×HS", rgb, f"tile_{n}HS.png"))

# 7. Rotational symmetry 2x, 3x, 5x..10x (Teal/Deep Sea ramp, light -> dark)
for n in tuple(x for x in range(2, 11) if x != 4):
    rgb = lerp_rgb((105, 220, 205), (10, 95, 90), (n - 2) / 8.0)
    tiles.append((f"{n}×RS", rgb, f"tile_{n}RS.png"))

# 8. 12 GMP Math Sequences (Gold/Bronze spectrum, light -> dark)
math_tiles = [
    ("Fn",  (225, 205, 85),  "tile_fib.png"),
    ("Ln",  (210, 185, 70),  "tile_lucas.png"),
    ("n#",  (195, 165, 58),  "tile_primorial.png"),
    ("Cn",  (180, 145, 48),  "tile_catalan.png"),
    ("2nCn",(165, 130, 40),  "tile_central_bin.png"),
    ("p(n)",(150, 115, 34),  "tile_partition.png"),
    ("!n",  (135, 100, 28),  "tile_subfac.png"),
    ("Bn",  (120, 88, 24),   "tile_bell.png"),
    ("Pn",  (105, 76, 20),   "tile_pell.png"),
    ("Tn",  (90, 64, 16),    "tile_tribonacci.png"),
    ("Qn",  (76, 52, 13),    "tile_tetranacci.png"),
    ("n!!", (62, 42, 10),    "tile_double_fac.png"),
]
tiles.extend(math_tiles)

# 9. Letter powers L^3..L^10 (Sky/Cobalt ramp, light -> dark)
for n in range(3, 11):
    rgb = lerp_rgb((135, 175, 245), (20, 45, 135), (n - 2) / 8.0)
    tiles.append((f"L^{n}", rgb, f"tile_Lpow{n}.png"))

# 10. Add word-length powers +W^3..+W^10 (Lime/Olive-Green ramp, light -> dark)
for n in range(3, 11):
    rgb = lerp_rgb((175, 225, 115), (55, 105, 20), (n - 2) / 8.0)
    tiles.append((f"+W^{n}", rgb, f"tile_Wpow{n}.png"))

assert len(tiles) == 80, f"Expected 80 tiles, got {len(tiles)}"

for label, rgb, fname in tiles:
    make_tile(label, rgb, os.path.join(OUT_DIR, fname))

print(f"Generated {len(tiles)} icons in ./{OUT_DIR}/")
print("\n// QML cColors entries:")
for _, (r, g, b), _ in tiles:
    print(f"Qt.rgba({r}/255, {g}/255, {b}/255, 1),")

print("\n// QML cImages entries:")
for _, _, fname in tiles:
    print(f'"assets/{fname}",')