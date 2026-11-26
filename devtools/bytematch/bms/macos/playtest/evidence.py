"""Image heuristics and per-run reports."""
import html
import json
import re
from collections import Counter
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageStat

BLACK = lambda r, g, b: max(r, g, b) <= 16
MAGENTA = lambda r, g, b: r >= 145 and b >= 145 and g <= 0.45 * min(r, b)
WHITE = lambda r, g, b: min(r, g, b) >= 246
LOG = re.compile(r"\b(?:warn(?:ing)?|error|failed|fatal|missing|gl_invalid_\w+|incomplete framebuffer)\b", re.I)
GL = re.compile(r"GL_INVALID|GL_OUT_OF_MEMORY|framebuffer.*incomplete|"
                r"(?:OpenGL|GLSL|shader|ToGL).*(?:error|failed|invalid)", re.I)


def image_metrics(path):
    with Image.open(path) as image:
        size = image.size
        small = image.convert("RGB").resize((256, 144), Image.Resampling.NEAREST)
    pixels = list(small.getdata())
    black, magenta, white = [sum(test(*pixel) for pixel in pixels) / len(pixels)
                             for test in (BLACK, MAGENTA, WHITE)]
    classes = [1 if MAGENTA(*p) else -1 if BLACK(*p) else 0 for p in pixels]
    flags = []
    if black > .97:
        flags.append("near-black")
    if magenta > .97:
        flags.append("near-magenta")
    if white > .97:
        flags.append("near-white")
    if magenta > .10 and black > .10 and magenta + black > .40:
        for step in (2, 4, 8, 16, 32, 64):
            horizontal = vertical = 0
            for y in range(144 - step):
                for x in range(256 - step):
                    index = y * 256 + x
                    value = classes[index]
                    if value:
                        horizontal += value == -classes[index + step]
                        vertical += value == -classes[index + 256 * step]
            # A checkerboard must alternate at a common spacing on both axes.
            if min(horizontal, vertical) > .29 * len(classes):
                flags.append("black-magenta checkerboard")
                break
    # Largest axis-aligned rectangle of low-variance, mutually similar tiles.
    tiles = []
    for y in range(0, 144, 16):
        row = []
        for x in range(0, 256, 16):
            stat = ImageStat.Stat(small.crop((x, y, x + 16, y + 16)))
            row.append(stat.mean if max(stat.stddev) <= 4 else None)
        tiles.append(row)
    largest = 0
    for y, row in enumerate(tiles):
        for x, seed in enumerate(row):
            if seed is None:
                continue
            width = len(row) - x
            for y2, next_row in enumerate(tiles[y:], start=y):
                for dx in range(width):
                    candidate = next_row[x + dx]
                    if candidate is None or max(abs(a - b) for a, b in zip(seed, candidate)) > 12:
                        width = dx
                        break
                if not width:
                    break
                largest = max(largest, width * (y2 - y + 1))
    fraction = largest / (16 * 9)
    if fraction >= .35:
        flags.append("large uniform region")
    return {"pixels": size, "black": black, "magenta": magenta, "white": white,
            "uniform": fraction, "flags": flags}


def transient_flash(paths):
    if len(paths) != 3:
        return False
    frames = []
    for path in paths:
        with Image.open(path) as image:
            frames.append(image.convert("RGB").resize((128, 72)))
    def distance(left, right):
        return sum(ImageStat.Stat(ImageChops.difference(left, right)).mean) / (3 * 255)
    before, middle, after = frames
    return (distance(before, after) < .07 and
            min(distance(before, middle), distance(after, middle)) > .22)


def console_metrics(log):
    lines = [line.strip() for line in log.splitlines() if LOG.search(line) or GL.search(line)]
    groups = Counter(re.sub(r"(?<![a-z])(?:0x[\da-f]+|\d+)", "#", line, flags=re.I) for line in lines)
    return {"warning_or_error_lines": len(lines), "gl_lines": sum(bool(GL.search(line)) for line in lines),
            "error_spam": [key for key, count in groups.items() if count >= 8],
            "examples": groups.most_common(12)}


def reports(root, rows):
    (root / "results.json").write_text(json.dumps(rows, indent=2) + "\n")
    escape = html.escape
    blocks = []
    markdown = ["# Black Mesa playtest", ""]
    for row in rows:
        title = f'{row["name"]} · {row["status"]}'
        details = json.dumps({k: v for k, v in row.items() if k not in ("name", "images", "status")},
                             ensure_ascii=False)
        images = "".join(f'<a href="{escape(p)}"><img loading="lazy" src="{escape(p)}" alt="{escape(title)}"></a>'
                         for p in row.get("images", []))
        blocks.append(f"<article><h2>{escape(title)}</h2>{images}<pre>{escape(details)}</pre></article>")
        markdown.extend([f"## {title}", "", *[f"![Frame]({p})" for p in row.get("images", [])],
                         "", f"    {details}", ""])
    (root / "index.html").write_text(
        '<!doctype html><html lang="en"><meta charset="utf-8"><title>Black Mesa playtest</title>'
        '<style>body{font:16px system-ui;background:#181918;color:#eee;margin:2rem}'
        'article{border-top:1px solid #666;padding-bottom:1rem}img{width:min(31%,400px);margin-right:1%}'
        'pre{white-space:pre-wrap;overflow-wrap:anywhere}h2{font-size:1.1rem}</style>'
        '<h1>Black Mesa playtest</h1>' + "".join(blocks) + '</html>'
    )
    (root / "index.md").write_text("\n".join(markdown))


def calibrate(content, root):
    root.mkdir(parents=True, exist_ok=True)
    samples = {}
    for name, color in (("black", (0, 0, 0)), ("magenta", (255, 0, 255)),
                        ("white", (255, 255, 255)), ("uniform", (50, 78, 120)),
                        ("checkerboard", (0, 0, 0))):
        path = root / f"{name}.png"
        image = Image.new("RGB", (512, 288), color)
        if name == "checkerboard":
            draw = ImageDraw.Draw(image)
            for y in range(0, 288, 32):
                for x in range(0, 512, 32):
                    if (x // 32 + y // 32) % 2:
                        draw.rectangle((x, y, x + 31, y + 31), fill="magenta")
        image.save(path)
        samples[name] = path
    for key in ("ui/themes/classic/images/background.jpg",
                "ui/themes/default/images/newsavethumbnail.png"):
        path = root / Path(key).name
        path.write_bytes(content.read(key))
        samples[path.stem] = path
    expected = {"black": "near-black", "magenta": "near-magenta", "white": "near-white",
                "uniform": "large uniform region", "checkerboard": "black-magenta checkerboard"}
    rows = []
    for name, path in samples.items():
        metrics = image_metrics(path)
        required = expected.get(name)
        ok = required in metrics["flags"] if required else not metrics["flags"]
        rows.append({"name": name, "status": "pass" if ok else "review",
                     "images": [path.name], "metrics": metrics})
    reference = samples["background"]
    flash = transient_flash([reference, samples["white"], reference])
    rows.append({"name": "Transient white frame", "status": "pass" if flash else "fail",
                 "images": [reference.name, samples["white"].name, reference.name]})
    log = console_metrics("GL_INVALID_ENUM in test\n" * 9 + "Warning: test\n")
    rows.append({"name": "Console error spam", "status": "pass" if log["gl_lines"] == 9
                 and len(log["error_spam"]) == 1 else "fail", "console": log})
    reports(root, rows)
    return rows
