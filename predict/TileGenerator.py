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
    for y in range(size):
        for x in range(size):
            t = (x + y) / (2.0 * (size - 1))  # 0.0 (top-left) -> 1.0 (bottom-right)
            scale = 1.25 - 0.55 * t
            r, g, b = clamp(r0 * scale), clamp(g0 * scale), clamp(b0 * scale)

            # Outer beveled frame (0..9 px from edge)
            d = min(x, y, size - 1 - x, size - 1 - y)
            if d < 9:
                bevel = 1.25 if (x < 9 or y < 9) else 0.72
                if 3 <= d <= 5:
                    bevel = 0.85
                r, g, b = clamp(r * bevel), clamp(g * bevel), clamp(b * bevel)
            elif y < size * 0.42:
                # Subtle top gloss sheen
                gloss = 1.0 + 0.14 * (1.0 - y / (size * 0.42))
                r, g, b = clamp(r * gloss), clamp(g * gloss), clamp(b * gloss)

            px[x, y] = (r, g, b, 255)

    draw = ImageDraw.Draw(img)
    try:
        font = ImageFont.truetype("arialbd.ttf", 38)
    except OSError:
        font = ImageFont.load_default()

    bbox = draw.textbbox((0, 0), label, font=font)
    tw, th = bbox[2] - bbox[0], bbox[3] - bbox[1]
    tx = (size - tw) // 2 - bbox[0]
    ty = (size - th) // 2 - bbox[1]

    # Soft shadow + bright embossed text
    draw.text((tx + 2, ty + 2), label, font=font, fill=(20, 20, 0, 200))
    txt_col = (245, 240, 175, 255) if sum(base_rgb) < 250 else (255, 252, 205, 255)
    draw.text((tx, ty), label, font=font, fill=txt_col)

    img.save(out_path, "PNG")
    print("Saved:", out_path)

if __name__ == "__main__":
    for label, rgb, fname in TILES:
        make_tile(label, rgb, fname)