from PIL import Image, ImageDraw, ImageFont

TILES = [
    ("-1L", (180, 180, 0), "malus_1L.png"),
    ("-2L", (150, 150, 0), "malus_2L.png"),
    ("-3L", (100, 100, 0), "malus_3L.png"),
    ("-4L", (50, 50, 0),   "malus_4L.png"),
]

def clamp(v):
    return max(0, min(255, int(round(v))))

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

    # 1. Full-bleed diagonal gradient + beveled frame (0..8 px)
    for y in range(size):
        for x in range(size):
            t = (x + y) / (2.0 * (size - 1))
            scale = 1.25 - 0.55 * t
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

    # 2. Large font auto-fitted to ~76% of the inner tile width
    inner_target = int(size * 0.76)
    pt = int(size * 0.54)
    font = load_bold_font(pt)
    probe = ImageDraw.Draw(img)
    while pt > 16 and (probe.textbbox((0, 0), label, font=font)[2] - probe.textbbox((0, 0), label, font=font)[0]) > inner_target:
        pt -= 1
        font = load_bold_font(pt)

    mask = Image.new("L", (size, size), 0)
    mask_draw = ImageDraw.Draw(mask)
    bbox = mask_draw.textbbox((0, 0), label, font=font)
    tw, th = bbox[2] - bbox[0], bbox[3] - bbox[1]
    tx = (size - tw) // 2 - bbox[0]
    ty = (size - th) // 2 - bbox[1]
    mask_draw.text((tx, ty), label, font=font, fill=255)

    # 3. Crisp dark outline + bottom-right drop shadow + top-left bevel highlight
    draw = ImageDraw.Draw(img)
    draw.text((tx + 2, ty + 2), label, font=font, fill=(18, 18, 0, 230))
    draw.text((tx - 1, ty - 1), label, font=font, fill=(clamp(r0 * 1.5 + 45), clamp(g0 * 1.5 + 45), 35, 220))

    # 4. Olive-gold gradient fill for the large text
    text_grad = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    tpx = text_grad.load()
    y0, y1 = max(0, ty + bbox[1]), min(size - 1, ty + bbox[3])
    span = max(1, y1 - y0)
    boost = 1.75 if r0 <= 60 else (1.40 if r0 <= 110 else 1.20)
    for y in range(y0, y1 + 1):
        ty_norm = (y - y0) / float(span)
        s = boost * (1.24 - 0.44 * ty_norm)
        tr = clamp(r0 * s + 32 * (1.0 - ty_norm))
        tg = clamp(g0 * s + 32 * (1.0 - ty_norm))
        tb = clamp(14 * (1.0 - ty_norm))
        for x in range(size):
            tpx[x, y] = (tr, tg, tb, 255)

    img.paste(text_grad, (0, 0), mask)
    img.save(out_path, "PNG")
    print("Saved:", out_path)

if __name__ == "__main__":
    for label, rgb, fname in TILES:
        make_tile(label, rgb, fname)