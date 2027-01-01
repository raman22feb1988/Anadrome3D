import os
from PIL import Image, ImageDraw, ImageFont

OUT_DIR = "assets_all"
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

def make_tile(label, base_rgb, out_path, size=100, is_wall=False):
    img = Image.new("RGBA", (size, size), (0, 0, 0, 255))
    px = img.load()
    r0, g0, b0 = base_rgb
    lum_base = 0.299 * r0 + 0.587 * g0 + 0.114 * b0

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
            elif is_wall:
                # Subtle brick/masonry pattern for Wall
                row_h = 16
                col_w = 32
                by = (y - 8) % row_h
                bx = ((x - 8) + ((y - 8) // row_h) * (col_w // 2)) % col_w
                if by < 2 or bx < 2:
                    r, g, b = clamp(r * 0.62), clamp(g * 0.62), clamp(b * 0.62)
            elif y < size * 0.42:
                gloss = 1.0 + 0.14 * (1.0 - y / (size * 0.42))
                r, g, b = clamp(r * gloss), clamp(g * gloss), clamp(b * gloss)

            px[x, y] = (r, g, b, 255)

    if not label:
        img.save(out_path, "PNG")
        return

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

    draw = ImageDraw.Draw(img)
    for ln, lx, ly in coords:
        draw.text((lx + 2, ly + 2), ln, font=font, fill=(10, 10, 10, 225))
        draw.text((lx - 1, ly - 1), ln, font=font, fill=(clamp(r0 * 1.45 + 55), clamp(g0 * 1.45 + 55), clamp(b0 * 1.45 + 55), 210))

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

# Color ramp helpers across 2..10 (light -> dark)
def ramp_L(n):   return lerp_rgb((135, 220, 250), (10, 60, 130),  (n - 2) / 8.0) # Sky -> Navy
def ramp_W(n):   return lerp_rgb((250, 145, 135), (135, 15, 25),  (n - 2) / 8.0) # Coral -> Crimson
def ramp_C(n):   return lerp_rgb((125, 225, 155), (12, 95, 42),   (n - 2) / 8.0) # Mint -> Forest
def ramp_V(n):   return lerp_rgb((250, 200, 100), (145, 65, 10),  (n - 2) / 8.0) # Gold -> Umber
def ramp_VS(n):  return lerp_rgb((185, 155, 250), (55, 22, 135),  (n - 2) / 8.0) # Lavender -> Indigo
def ramp_HS(n):  return lerp_rgb((245, 145, 215), (125, 18, 95),  (n - 2) / 8.0) # Pink -> Plum
def ramp_RS(n):  return lerp_rgb((115, 225, 210), (10, 95, 90),   (n - 2) / 8.0) # Aqua -> Deep Teal
def ramp_LP(n):  return lerp_rgb((145, 185, 250), (20, 45, 135),  (n - 2) / 8.0) # Periwinkle -> Cobalt
def ramp_WP(n):  return lerp_rgb((185, 235, 120), (55, 105, 20),  (n - 2) / 8.0) # Lime -> Olive
def ramp_NUM(i): return lerp_rgb((215, 215, 225), (65, 65, 80),   i / 12.0)      # Silver -> Slate (0..100)

# Entries: (icon_label, qml_name, rgb, filename, description)
entries = [
    # 0..39: Existing 40 tiles (updated to 2..10 color ramps)
    ("★",    "Start",                        (230, 180, 65),  "tile_000_start.png",      "Start square (Double word)"),
    ("",     "Regular",                      (228, 222, 205), "tile_001_regular.png",    "Regular square"),
    ("2L",   "Double letter",                ramp_L(2),       "tile_002_2L.png",         "Doubles the letter value"),
    ("3L",   "Triple letter",                ramp_L(3),       "tile_003_3L.png",         "Triples the letter value"),
    ("4L",   "Quadruple letter",             ramp_L(4),       "tile_004_4L.png",         "Quadruples the letter value"),
    ("2W",   "Double word",                  ramp_W(2),       "tile_005_2W.png",         "Doubles the word value"),
    ("3W",   "Triple word",                  ramp_W(3),       "tile_006_3W.png",         "Triples the word value"),
    ("4W",   "Quadruple word",               ramp_W(4),       "tile_007_4W.png",         "Quadruples the word value"),
    ("2×C",  "Double consonants",            ramp_C(2),       "tile_008_2C.png",         "Doubles consonant values"),
    ("3×V",  "Triple vowels",                ramp_V(3),       "tile_009_3V.png",         "Triples vowel values"),
    ("∏",    "Product",                      (165, 95, 195),  "tile_010_product.png",    "Multiplies letter values instead of adding"),
    ("+W^2", "Word length square",           ramp_WP(2),      "tile_011_Wpow2.png",      "Adds the square of word length"),
    ("L^2",  "Letter square",                ramp_LP(2),      "tile_012_Lpow2.png",      "Squares the letter value"),
    ("n!",   "Factorial",                    (195, 75, 115),  "tile_013_factorial.png",  "Factorial of the letter value"),
    ("⌊x⌋",  "Floor",                        (95, 130, 155),  "tile_014_floor.png",      "Sets all letters in word to 1"),
    ("+",    "Plus",                         (90, 175, 135),  "tile_015_plus.png",       "Adds next letter value"),
    ("×",    "Times",                        (75, 155, 185),  "tile_016_times.png",      "Multiplies by next letter value"),
    ("x^y",  "Power",                        (135, 90, 180),  "tile_017_power.png",      "Raises letter value to next letter value"),
    ("≈",    "Mimic",                        (155, 155, 110), "tile_018_mimic.png",      "Copies next letter value"),
    ("⌈x⌉",  "Ceiling",                      (195, 145, 75),  "tile_019_ceiling.png",    "Sets all letters in word to maximum letter value"),
    ("∑",    "Sum",                          (110, 165, 110), "tile_020_sum.png",        "Replaces letter value with sum of all letters in word"),
    ("0",    "Zero",                         ramp_NUM(0),     "tile_021_num0.png",       "Sets letter value to 0"),
    ("1",    "One",                          ramp_NUM(1),     "tile_022_num1.png",       "Sets letter value to 1"),
    ("2",    "Two",                          ramp_NUM(2),     "tile_023_num2.png",       "Sets letter value to 2"),
    ("3",    "Three",                        ramp_NUM(3),     "tile_024_num3.png",       "Sets letter value to 3"),
    ("4",    "Four",                         ramp_NUM(4),     "tile_025_num4.png",       "Sets letter value to 4"),
    ("5",    "Five",                         ramp_NUM(5),     "tile_026_num5.png",       "Sets letter value to 5"),
    ("6",    "Six",                          ramp_NUM(6),     "tile_027_num6.png",       "Sets letter value to 6"),
    ("7",    "Seven",                        ramp_NUM(7),     "tile_028_num7.png",       "Sets letter value to 7"),
    ("8",    "Eight",                        ramp_NUM(8),     "tile_029_num8.png",       "Sets letter value to 8"),
    ("9",    "Nine",                         ramp_NUM(9),     "tile_030_num9.png",       "Sets letter value to 9"),
    ("10",   "Ten",                          ramp_NUM(10),    "tile_031_num10.png",      "Sets letter value to 10"),
    ("50",   "Fifty",                        ramp_NUM(11),    "tile_032_num50.png",      "Sets letter value to 50"),
    ("100",  "Hundred",                      ramp_NUM(12),    "tile_033_num100.png",     "Sets letter value to 100"),
    ("2×VS", "Double vertical symmetry",     ramp_VS(2),      "tile_034_2VS.png",        "Doubles vertically symmetric letters"),
    ("3×HS", "Triple horizontal symmetry",   ramp_HS(3),      "tile_035_3HS.png",        "Triples horizontally symmetric letters"),
    ("4×RS", "Quadruple rotational symmetry",ramp_RS(4),      "tile_036_4RS.png",        "Quadruples rotationally symmetric letters"),
    ("10-x", "Inverter",                     (175, 110, 95),  "tile_037_inverter.png",   "Revalues letter to max(10 - value, 0)"),
    ("A=1",  "Position in alphabet",         (105, 145, 195), "tile_038_pos_alpha.png",  "Revalues letter to its alphabet position"),
    ("♻",    "Reviver",                      (85, 185, 125),  "tile_039_reviver.png",    "Reactivates all bonus squares in the word"),
]

# 40..51: 5L..10L and 5W..10W
for n in range(5, 11):
    entries.append((f"{n}L", f"{n}x letter", ramp_L(n), f"tile_{len(entries):03d}_{n}L.png", f"Multiplies the letter value by {n}"))
for n in range(5, 11):
    entries.append((f"{n}W", f"{n}x word",   ramp_W(n), f"tile_{len(entries):03d}_{n}W.png", f"Multiplies the word value by {n}"))

# 52..91: Category multipliers (3..10 C, 2/4..10 V, 3..10 VS, 2/4..10 HS, 2/3/5..10 RS)
for n in range(3, 11):
    entries.append((f"{n}×C",  f"{n}x consonants",          ramp_C(n),  f"tile_{len(entries):03d}_{n}C.png",  f"Multiplies consonant values by {n}"))
for n in tuple(x for x in range(2, 11) if x != 3):
    entries.append((f"{n}×V",  f"{n}x vowels",              ramp_V(n),  f"tile_{len(entries):03d}_{n}V.png",  f"Multiplies vowel values by {n}"))
for n in range(3, 11):
    entries.append((f"{n}×VS", f"{n}x vertical symmetry",   ramp_VS(n), f"tile_{len(entries):03d}_{n}VS.png", f"Multiplies vertically symmetric letters by {n}"))
for n in tuple(x for x in range(2, 11) if x != 3):
    entries.append((f"{n}×HS", f"{n}x horizontal symmetry", ramp_HS(n), f"tile_{len(entries):03d}_{n}HS.png", f"Multiplies horizontally symmetric letters by {n}"))
for n in tuple(x for x in range(2, 11) if x != 4):
    entries.append((f"{n}×RS", f"{n}x rotational symmetry", ramp_RS(n), f"tile_{len(entries):03d}_{n}RS.png", f"Multiplies rotationally symmetric letters by {n}"))

# 92..103: 12 GMP Math sequences (Gold/Bronze light -> dark)
math_defs = [
    ("Fn",   "Fibonacci",        "Fibonacci number of the letter value"),
    ("Ln",   "Lucas",            "Lucas number of the letter value"),
    ("n#",   "Primorial",        "Primorial of the letter value"),
    ("Cn",   "Catalan",          "Catalan number of the letter value"),
    ("2nCn", "Central binomial", "Central binomial coefficient of the letter value"),
    ("p(n)", "Partition",        "Partition number of the letter value"),
    ("!n",   "Subfactorial",     "Subfactorial (derangements) of the letter value"),
    ("Bn",   "Bell",             "Bell number of the letter value"),
    ("Pn",   "Pell",             "Pell number of the letter value"),
    ("Tn",   "Tribonacci",       "Tribonacci number of the letter value"),
    ("Qn",   "Tetranacci",       "Tetranacci number of the letter value"),
    ("n!!",  "Double factorial", "Double factorial of the letter value"),
]
for idx, (lbl, name, desc) in enumerate(math_defs):
    rgb = lerp_rgb((230, 205, 85), (75, 50, 12), idx / 11.0)
    entries.append((lbl, name, rgb, f"tile_{len(entries):03d}_math.png", desc))

# 104..119: Letter^3..10 and +WordLength^3..10
for n in range(3, 11):
    entries.append((f"L^{n}",  f"Letter power {n}",      ramp_LP(n), f"tile_{len(entries):03d}_Lpow{n}.png", f"Raises letter value to power {n}"))
for n in range(3, 11):
    entries.append((f"+W^{n}", f"Word length power {n}", ramp_WP(n), f"tile_{len(entries):03d}_Wpow{n}.png", f"Adds word length raised to power {n}"))

# 120: Wall
entries.append(("", "Wall", (95, 95, 100), "tile_120_wall.png", "Impassable wall square"))

assert len(entries) == 121, f"Expected 121 entries (0..120), got {len(entries)}"

for idx, (lbl, name, rgb, fname, desc) in enumerate(entries):
    make_tile(lbl, rgb, os.path.join(OUT_DIR, fname), is_wall=(idx == 120))

print(f"Generated {len(entries)} uniform 100x100 PNG icons in ./{OUT_DIR}/!")