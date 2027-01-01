from PIL import Image

def remove_white_bg(in_path, out_path, threshold=240, target_size=(100, 100)):
    img = Image.open(in_path).convert("RGBA")
    px = img.load()
    w, h = img.size

    # Make near-white pixels transparent (with smooth edge feathering)
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if r >= threshold and g >= threshold and b >= threshold:
                px[x, y] = (r, g, b, 0)

    # Crop tightly to non-transparent bounding box and resize to 100x100
    bbox = img.getbbox()
    if bbox:
        img = img.crop(bbox)
    if target_size:
        img = img.resize(target_size, Image.Resampling.LANCZOS)

    img.save(out_path, "PNG")
    print("Saved transparent PNG:", out_path)

# Example usage:
remove_white_bg("malus_1L_raw.png", "malus_1L.png")
remove_white_bg("malus_2L_raw.png", "malus_2L.png")
remove_white_bg("malus_3L_raw.png", "malus_3L.png")
remove_white_bg("malus_4L_raw.png", "malus_4L.png")