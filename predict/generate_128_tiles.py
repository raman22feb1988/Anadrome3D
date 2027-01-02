import os
from PIL import Image, ImageDraw, ImageFont

OUT_DIR = "assets_all"
os.makedirs(OUT_DIR, exist_ok=True)

def to_superscript(n: int) -> str:
    sup_map = str.maketrans("0123456789+-", "⁰¹²³⁴⁵⁶⁷⁸⁹⁺⁻")
    return str(n).translate(sup_map)

def to_subscript(n: int) -> str:
    sub_map = str.maketrans("0123456789+-", "₀₁₂₃₄₅₆₇₈₉₊₋")
    return str(n).translate(sub_map)

def clamp(v):
    return max(0, min(255, int(round(v))))

def lerp_rgb(c_light, c_dark, t):
    return tuple(clamp(c_light[i] + (c_dark[i] - c_light[i]) * t) for i in range(3))

def load_font_for_label(label, pt_size):
    has_unicode_symbol = any(ord(ch) > 127 and ch != "×" for ch in label)
    candidates = (
        ("seguisym.ttf", "cambriab.ttf", "DejaVuSans-Bold.ttf", "arialbd.ttf")
        if has_unicode_symbol
        else ("arialbd.ttf", "segoeuib.ttf", "calibrib.ttf", "DejaVuSans-Bold.ttf")
    )
    for name in candidates:
        try:
            return ImageFont.truetype(name, pt_size)
        except OSError:
            continue
    return ImageFont.load_default()

def make_tile(label, base_rgb, out_path, size=100, transparent=False, is_wall=False):
    if transparent:
        Image.new("RGBA", (size, size), (0, 0, 0, 0)).save(out_path, "PNG")
        return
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
    font = load_font_for_label(label, pt)
    probe = ImageDraw.Draw(img)

    while pt > 12:
        widths = [probe.textbbox((0, 0), ln, font=font)[2] - probe.textbbox((0, 0), ln, font=font)[0] for ln in lines]
        total_h = sum(probe.textbbox((0, 0), ln, font=font)[3] - probe.textbbox((0, 0), ln, font=font)[1] for ln in lines) + (len(lines) - 1) * 3
        if max(widths) <= inner_target and total_h <= max_h:
            break
        pt -= 1
        font = load_font_for_label(label, pt)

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
        if label == "...":
            ly += int(size * 0.14)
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
def ramp_L(n):  return lerp_rgb((115, 225, 210), (10, 95, 90),   (n - 2) / 8.0) # Aqua -> Deep Teal
def ramp_W(n):   return lerp_rgb((245, 145, 215), (125, 18, 95),  (n - 2) / 8.0) # Pink -> Plum
def ramp_C(n):   return lerp_rgb((125, 225, 155), (12, 95, 42),   (n - 2) / 8.0) # Mint -> Forest
def ramp_V(n):   return lerp_rgb((185, 235, 120), (55, 105, 20),  (n - 2) / 8.0) # Lime -> Olive
def ramp_VS(n):   return lerp_rgb((135, 220, 250), (10, 60, 130),  (n - 2) / 8.0) # Sky -> Navy
def ramp_HS(n):  return lerp_rgb((185, 155, 250), (55, 22, 135),  (n - 2) / 8.0) # Lavender -> Indigo
def ramp_RS(n):  return lerp_rgb((250, 145, 135), (135, 15, 25),  (n - 2) / 8.0) # Coral -> Crimson
def ramp_LP(n):  return lerp_rgb((145, 185, 250), (20, 45, 135),  (n - 2) / 8.0) # Periwinkle -> Cobalt
def ramp_WP(n):  return lerp_rgb((250, 200, 100), (145, 65, 10),  (n - 2) / 8.0) # Gold -> Umber
def ramp_NUM(i): return lerp_rgb((215, 215, 225), (65, 65, 80),   i / 12.0)      # Silver -> Slate (0..100)

# Entries: (icon_label, qml_name, rgb, filename, description)
entries = [
    # 0..39: Existing 40 tiles (updated to 2..10 color ramps)
    ("★",    "Start",                        (155, 155, 110),  "tile_000.png",      "Start square (Double word)"),
    ("",     "Regular",                      (228, 222, 205), "tile_001.png",    "Regular square"),
    ("2L",   "Double letter",                ramp_L(2),       "tile_002.png",         "Doubles the letter value"),
    ("3L",   "Triple letter",                ramp_L(3),       "tile_003.png",         "Triples the letter value"),
    ("4L",   "Quadruple letter",             ramp_L(4),       "tile_004.png",         "Quadruples the letter value"),
    ("2W",   "Double word",                  ramp_W(2),       "tile_005.png",         "Doubles the word value"),
    ("3W",   "Triple word",                  ramp_W(3),       "tile_006.png",         "Triples the word value"),
    ("4W",   "Quadruple word",               ramp_W(4),       "tile_007.png",         "Quadruples the word value"),
    ("2C",  "Double consonants",            ramp_C(2),       "tile_008.png",         "Doubles consonant values"),
    ("3V",  "Triple vowels",                ramp_V(3),       "tile_009.png",         "Triples vowel values"),
    ("∏",    "Product",                      (165, 95, 195),  "tile_010.png",    "Multiplies letter values instead of adding"),
    ("...²", "Word length square",           ramp_WP(2),      "tile_011.png",      "Adds the square of word length"),
    ("n²",  "Letter square",                ramp_LP(2),      "tile_012.png",      "Squares the letter value"),
    ("n!",   "Factorial",                    (105, 145, 195),  "tile_013.png",  "Factorial of the letter value"),
    (":1",  "Floor",                        (75, 155, 185),  "tile_014.png",      "Sets all letters in word to 1"),
    ("+",    "Plus",                         (195, 145, 75),  "tile_015.png",       "Adds next letter value"),
    ("×",    "Times",                        (175, 110, 95),  "tile_016.png",      "Multiplies by next letter value"),
    ("^",  "Power",                        (195, 75, 115),  "tile_017.png",      "Raises letter value to next letter value"),
    ("⤺",    "Mimic",                        (95, 130, 155), "tile_018.png",      "Copies next letter value"),
    ("Γ",  "Ceiling",                      (230, 180, 65),  "tile_019.png",    "Sets all letters in word to maximum letter value"),
    ("∑",    "Sum",                          (135, 90, 180), "tile_020.png",        "Replaces letter value with sum of all letters in word"),
    ("0",    "Zero",                         ramp_NUM(0),     "tile_021.png",       "Sets letter value to 0"),
    ("1",    "One",                          ramp_NUM(1),     "tile_022.png",       "Sets letter value to 1"),
    ("2",    "Two",                          ramp_NUM(2),     "tile_023.png",       "Sets letter value to 2"),
    ("3",    "Three",                        ramp_NUM(3),     "tile_024.png",       "Sets letter value to 3"),
    ("4",    "Four",                         ramp_NUM(4),     "tile_025.png",       "Sets letter value to 4"),
    ("5",    "Five",                         ramp_NUM(5),     "tile_026.png",       "Sets letter value to 5"),
    ("6",    "Six",                          ramp_NUM(6),     "tile_027.png",       "Sets letter value to 6"),
    ("7",    "Seven",                        ramp_NUM(7),     "tile_028.png",       "Sets letter value to 7"),
    ("8",    "Eight",                        ramp_NUM(8),     "tile_029.png",       "Sets letter value to 8"),
    ("9",    "Nine",                         ramp_NUM(9),     "tile_030.png",       "Sets letter value to 9"),
    ("10",   "Ten",                          ramp_NUM(10),    "tile_031.png",      "Sets letter value to 10"),
    ("50",   "Fifty",                        ramp_NUM(11),    "tile_032.png",      "Sets letter value to 50"),
    ("100",  "Hundred",                      ramp_NUM(12),    "tile_033.png",     "Sets letter value to 100"),
    ("2┋", "Double vertical symmetry",     ramp_VS(2),      "tile_034.png",        "Doubles vertically symmetric letters"),
    ("3┉", "Triple horizontal symmetry",   ramp_HS(3),      "tile_035.png",        "Triples horizontally symmetric letters"),
    ("4⭯", "Quadruple rotational symmetry",ramp_RS(4),      "tile_036.png",        "Quadruples rotationally symmetric letters"),
    ("10−", "Inverter",                     (110, 165, 110),  "tile_037.png",   "Revalues letter to max(10 - value, 0)"),
    ("A1",  "Position in alphabet",         (90, 175, 135), "tile_038.png",  "Revalues letter to its alphabet position"),
    ("☥",    "Reviver",                      (85, 185, 125),  "tile_039.png",    "Reactivates all bonus squares in the word"),
]

# 40..51: 5L..10L and 5W..10W
for n in range(5, 11):
    entries.append((f"{n}L", f"{n}x letter", ramp_L(n), f"tile_{len(entries):03d}.png", f"Multiplies the letter value by {n}"))
for n in range(5, 11):
    entries.append((f"{n}W", f"{n}x word",   ramp_W(n), f"tile_{len(entries):03d}.png", f"Multiplies the word value by {n}"))

# 52..91: Category multipliers (3..10 C, 2/4..10 V, 3..10 VS, 2/4..10 HS, 2/3/5..10 RS)
for n in range(3, 11):
    entries.append((f"{n}C",  f"{n}x consonants",          ramp_C(n),  f"tile_{len(entries):03d}.png",  f"Multiplies consonant values by {n}"))
for n in tuple(x for x in range(2, 11) if x != 3):
    entries.append((f"{n}V",  f"{n}x vowels",              ramp_V(n),  f"tile_{len(entries):03d}.png",  f"Multiplies vowel values by {n}"))
for n in range(3, 11):
    entries.append((f"{n}┋", f"{n}x vertical symmetry",   ramp_VS(n), f"tile_{len(entries):03d}.png", f"Multiplies vertically symmetric letters by {n}"))
for n in tuple(x for x in range(2, 11) if x != 3):
    entries.append((f"{n}┉", f"{n}x horizontal symmetry", ramp_HS(n), f"tile_{len(entries):03d}.png", f"Multiplies horizontally symmetric letters by {n}"))
for n in tuple(x for x in range(2, 11) if x != 4):
    entries.append((f"{n}⭯", f"{n}x rotational symmetry", ramp_RS(n), f"tile_{len(entries):03d}.png", f"Multiplies rotationally symmetric letters by {n}"))

# 92..103: 12 GMP Math sequences (Gold/Bronze light -> dark)
math_defs = [
    ("Fₙ",   "Fibonacci",        "Fibonacci number of the letter value"),
    ("Lₙ",   "Lucas",            "Lucas number of the letter value"),
    ("n#",   "Primorial",        "Primorial of the letter value"),
    ("Cₙ",   "Catalan",          "Catalan number of the letter value"),
    ("²ⁿCₙ", "Central binomial", "Central binomial coefficient of the letter value"),
    ("p(n)", "Partition",        "Partition number of the letter value"),
    ("!n",   "Subfactorial",     "Subfactorial (derangements) of the letter value"),
    ("Bₙ",   "Bell",             "Bell number of the letter value"),
    ("Pₙ",   "Pell",             "Pell number of the letter value"),
    ("Tₙ",   "Tribonacci",       "Tribonacci number of the letter value"),
    ("Qₙ",   "Tetranacci",       "Tetranacci number of the letter value"),
    ("n!!",  "Double factorial", "Double factorial of the letter value"),
]
for idx, (lbl, name, desc) in enumerate(math_defs):
    rgb = lerp_rgb((230, 205, 85), (75, 50, 12), idx / 11.0)
    entries.append((lbl, name, rgb, f"tile_{len(entries):03d}.png", desc))

# 104..119: Letter^3..10 and +WordLength^3..10
for n in range(3, 11):
    entries.append((f"n{to_superscript(n)}",  f"Letter power {n}",      ramp_LP(n), f"tile_{len(entries):03d}.png", f"Raises letter value to power {n}"))
for n in range(3, 11):
    entries.append((f"...{to_superscript(n)}", f"Word length power {n}", ramp_WP(n), f"tile_{len(entries):03d}.png", f"Adds word length raised to power {n}"))

# 120..126: Word length^1, LCM 1..n, Motzkin, Schröder, Multiset, Rising factorial, Hyper-power
entries.append(("...", "Word length", ramp_WP(1), "tile_120.png", "Adds word length"))
entries.append(("[n]", "LCM 1..n", (145, 120, 32), "tile_121.png", "Least common multiple of 1 to letter value"))
entries.append(("Mₙ", "Motzkin", (130, 105, 28), "tile_122.png", "Motzkin number of the letter value"))
entries.append(("Sₙ", "Schröder", (115, 92, 24), "tile_123.png", "Schröder number of the letter value"))
entries.append(("⟨,⟩", "Multiset coefficient", (165, 125, 85), "tile_124.png", "Multiset coefficient with next letter value"))
entries.append(("↑", "Rising factorial", (140, 105, 165), "tile_125.png", "Rising factorial with next letter value"))
# entries.append(("^^", "Hyper-power", (175, 70, 130), "tile_126.png", "Raises letter value to product of current and next letter values"))
entries.append(("Jₙ", "Jacobsthal", (100, 82, 20), "tile_126.png", "Jacobsthal number of the letter value"))

# 127: Wall (transparent PNG over solid black itemColor)
entries.append(("", "Wall", (0, 0, 0), "tile_127.png", "Impassable wall square"))

# Image.new("RGBA", (100, 100), (0, 0, 0, 0)).save(os.path.join(OUT_DIR, "tile_127.png"), "PNG")

assert len(entries) == 128, f"Expected 128 entries (0..127), got {len(entries)}"

for idx, (lbl, name, rgb, fname, desc) in enumerate(entries):
    make_tile(lbl, rgb, os.path.join(OUT_DIR, fname), transparent=(idx == 127))

print(f"Generated {len(entries)} uniform 100x100 PNG icons in ./{OUT_DIR}/!")