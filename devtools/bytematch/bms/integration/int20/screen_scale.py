#!/usr/bin/env python3
"""FPS text and health HUD boxes in the frames of probe.py's points720 scenario (integration 20).

usage: screen_scale.py <evidence/points720>
Lane bms-r9-resizecheck's measurement: the bounding box of the bright green cl_showfps text in the
top right and of the amber health number and icon in the bottom left of each 1280x720 jpeg, plus
the mat_hidpi_ui_scale value and mat_hidpi_info lines the console printed before it. Writes
screen-metrics.json and fps-crops.png beside the frames. Needs Pillow.
"""
import json
import re
import sys
from pathlib import Path

from PIL import Image, ImageDraw


def box(pixels):
    if not pixels:
        return None
    xs, ys = zip(*pixels)
    return dict(left=min(xs), top=min(ys), right=max(xs), bottom=max(ys),
                width=max(xs) - min(xs) + 1, height=max(ys) - min(ys) + 1)


def main():
    out = Path(sys.argv[1])
    console = (out / 'console.log').read_text(errors='replace')
    result, crops = {}, []
    for tag in ('points_start', 'native', 'points', 'native_again'):
        image = Image.open(out / ('points720_%s.jpg' % tag)).convert('RGB')
        w, h = image.size
        pixels = image.load()
        fps = [(x, y) for y in range(100) for x in range(w // 3, w)
               if pixels[x, y][1] > 140 and pixels[x, y][1] > 1.65 * max(pixels[x, y][0], pixels[x, y][2])]
        health = [(x, y) for y in range(h * 8 // 10, h) for x in range(w // 6)
                  if pixels[x, y][0] > 225 and 85 < pixels[x, y][1] < 222 and pixels[x, y][2] < 55]
        state = re.split(r': INT20_STATE_%s\s*\n' % tag.upper(), console, maxsplit=1)
        state = re.split(r': INT20_SHOT ', state[1])[0] if len(state) > 1 else ''
        scale = re.search(r'"mat_hidpi_ui_scale" = "([\d.]+)"', state)
        result[tag] = dict(jpeg=[w, h], ui_scale=scale and float(scale[1]), fps_text=box(fps),
                           amber_health=box(health),
                           hidpi_info=[l.split(': ', 1)[-1] for l in state.splitlines()
                                       if re.search(r'drawable|backbuffer|window|points', l, re.I)][:8])
        crop = Image.new('RGB', (700, 60))
        crop.paste(image.crop((w - 700, 0, w, 40)), (0, 18))
        ImageDraw.Draw(crop).text((4, 3), tag, fill='white')
        crops.append(crop)
    sheet = Image.new('RGB', (1402, 122), 'gray')
    for i, crop in enumerate(crops):
        sheet.paste(crop, (i % 2 * 702, i // 2 * 62))
    sheet.save(out / 'fps-crops.png')
    (out / 'screen-metrics.json').write_text(json.dumps(result, indent=1) + '\n')
    print(json.dumps(result, indent=1))


if __name__ == '__main__':
    main()
