from collections import deque
from PIL import Image

def remove_outer_white_bg(in_path, out_path, threshold=235, feather=20, target_size=(100, 100)):
    img = Image.open(in_path).convert("RGBA")
    px = img.load()
    w, h = img.size

    def is_white(x, y, cutoff):
        r, g, b, a = px[x, y]
        return r >= cutoff and g >= cutoff and b >= cutoff

    visited = bytearray(w * h)
    q = deque()

    # Seed flood-fill from all 4 outer corners
    for cx, cy in ((0, 0), (w - 1, 0), (0, h - 1), (w - 1, h - 1)):
        if is_white(cx, cy, threshold):
            visited[cy * w + cx] = 1
            q.append((cx, cy))

    while q:
        x, y = q.popleft()
        px[x, y] = (255, 255, 255, 0)
        for nx, ny in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
            if 0 <= nx < w and 0 <= ny < h:
                idx = ny * w + nx
                if not visited[idx] and is_white(nx, ny, threshold):
                    visited[idx] = 1
                    q.append((nx, ny))

    # Smooth 1-pixel anti-aliased fringe next to removed background
    fringe_cutoff = max(0, threshold - feather)
    for y in range(h):
        for x in range(w):
            if not visited[y * w + x] and is_white(x, y, fringe_cutoff):
                touches_bg = any(
                    0 <= nx < w and 0 <= ny < h and visited[ny * w + nx]
                    for nx, ny in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1))
                )
                if touches_bg:
                    r, g, b, _ = px[x, y]
                    lum = (r + g + b) / 3.0
                    alpha = int(max(0, min(255, (threshold - lum) / max(1, feather) * 255)))
                    px[x, y] = (r, g, b, alpha)

    # Crop tightly to non-transparent tile bounds and resize to 100x100
    bbox = img.getbbox()
    if bbox:
        img = img.crop(bbox)
    if target_size:
        img = img.resize(target_size, Image.Resampling.LANCZOS)

    img.save(out_path, "PNG")
    print("Saved:", out_path)

if __name__ == "__main__":
    for raw_name, out_name in [
        ("malus_1L_raw.png", "malus_1L.png"),
        ("malus_2L_raw.png", "malus_2L.png"),
        ("malus_3L_raw.png", "malus_3L.png"),
        ("malus_4L_raw.png", "malus_4L.png"),
    ]:
        remove_outer_white_bg(raw_name, out_name)