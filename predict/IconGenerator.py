from PIL import Image, ImageDraw, ImageFont

TILES = [
    ("-1L", (180, 180, 0), "malus_1L.png"),
    ("-2L", (150, 150, 0), "malus_2L.png"),
    ("-3L", (100, 100, 0), "malus_3L.png"),
    ("-4L", (50, 50, 0),   "malus_4L.png"),
]

def clamp(v):
    return max(0, min(255, int(round(v))))

def make_tile(label, base_rgb, out_path, size=100):
    img = Image.new("RGBA", (size, size), (0, 0, 0, 255))
    px = img.load()
    r0, g0, b0 = base_rgb

    # 1. Tile background + beveled border
    for y in range(size):
        for x in range(size):
            t = (x + y) / (2.0 * (size - 1))
            scale = 1.25 - 0.55 * t
            r, g, b = clamp(r0 * scale), clamp(g0 * scale), clamp(b0 * scale)

            d = min(x, y, size - 1 - x, size - 1 - y)
            if d < 9:
                bevel = 1.25 if (x < 9 or y < 9) else 0.72
                if 3 <= d <= 5:
                    bevel = 0.85
                r, g, b = clamp(r * bevel), clamp(g * bevel), clamp(b * bevel)
            elif y < size * 0.42:
                gloss = 1.0 + 0.14 * (1.0 - y / (size * 0.42))
                r, g, b = clamp(r * gloss), clamp(g * gloss), clamp(b * gloss)

            px[x, y] = (r, g, b, 255)

    try:
        font = ImageFont.truetype("arialbd.ttf", 38)
    except OSError:
        font = ImageFont.load_default()

    # 2. Measure text mask
    mask = Image.new("L", (size, size), 0)
    mask_draw = ImageDraw.Draw(mask)
    bbox = mask_draw.textbbox((0, 0), label, font=font)
    tw, th = bbox[2] - bbox[0], bbox[3] - bbox[1]
    tx = (size - tw) // 2 - bbox[0]
    ty = (size - th) // 2 - bbox[1]
    mask_draw.text((tx, ty), label, font=font, fill=255)

    # 3. Emboss shadow (bottom-right) & highlight (top-left)
    draw = ImageDraw.Draw(img)
    draw.text((tx + 2, ty + 2), label, font=font, fill=(clamp(r0 * 0.2), clamp(g0 * 0.2), 0, 220))
    draw.text((tx - 1, ty - 1), label, font=font, fill=(clamp(r0 * 1.45 + 35), clamp(g0 * 1.45 + 35), 25, 210))

    # 4. Olive-gold gradient fill for the text itself (matching each tile's RGB theme)
    text_grad = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    tpx = text_grad.load()
    y0, y1 = max(0, ty + bbox[1]), min(size - 1, ty + bbox[3])
    span = max(1, y1 - y0)
    for y in range(y0, y1 + 1):
        ty_norm = (y - y0) / float(span)  # 0.0 (top) -> 1.0 (bottom)
        # Rich olive-gold gradient scaled from base_rgb (brighter on dark tiles for readability)
        boost = 1.65 if r0 <= 60 else (1.35 if r0 <= 110 else 1.18)
        top_s = boost * 1.22
        bot_s = boost * 0.78
        s = top_s + (bot_s - top_s) * ty_norm
        tr = clamp(r0 * s + 28 * (1.0 - ty_norm))
        tg = clamp(g0 * s + 28 * (1.0 - ty_norm))
        tb = clamp(12 * (1.0 - ty_norm))
        for x in range(size):
            tpx[x, y] = (tr, tg, tb, 255)

    img.paste(text_grad, (0, 0), mask)
    img.save(out_path, "PNG")
    print("Saved:", out_path)

if __name__ == "__main__":
    for label, rgb, fname in TILES:
        make_tile(label, rgb, fname)