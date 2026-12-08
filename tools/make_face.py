from io import BytesIO
from pathlib import Path
from urllib.request import urlopen
from PIL import Image, ImageDraw, ImageFilter, ImageFont

url = 'https://raw.githubusercontent.com/hikikomori82/osifont/2e9aa86a8a09b044e08c00f5a4a2505dc3ca9f6e/osifont.ttf'
font_data = urlopen(url).read()


def glyph(text, size, stroke):
    font = ImageFont.truetype(BytesIO(font_data), size)
    box = font.getbbox(text, anchor='ls', stroke_width=stroke)
    left, top, right, bottom = box
    im = Image.new('1', (right-left, bottom-top))
    ImageDraw.Draw(im).text((-left, -top), text, font=font, fill=1, stroke_width=stroke, anchor='ls')
    ink = im.getbbox()
    return im.crop(ink), top + ink[1]


def layout(size):
    shapes = [glyph(c, size, max(1, size//110)) for c in '0123456789']
    h, top = glyph('h', 3*size//4, 0)
    pad = 4
    padded = Image.new('L', (h.width+2*pad, h.height+2*pad))
    padded.paste(h.convert('L'), (pad, pad))
    light = padded.filter(ImageFilter.MinFilter(5)).convert('1')
    ink = light.getbbox()
    shapes.append((light.crop(ink), top-pad+ink[1]))
    w = max(im.width for im, _ in shapes[:10])
    return shapes, w, 4*w + shapes[-1][0].width + 40


for size in range(500, 0, -1):
    shapes, w, width = layout(size)
    if width <= 792:
        break
baseline = (480 - max(y + im.height for im, y in shapes) - min(y for _, y in shapes))//2
shapes.append(glyph('↑ Set       ↓ Cancel', 48, 0))
shapes.extend(glyph(s, 34, 0) for s in ('Charging...', 'Learning battery life...', 'Estimated battery life:', 'h', 'd', *'0123456789'))
data = bytearray()
rows = []
for im, y in shapes:
    rows.append(f'    {{{len(data)}, {im.width}, {im.height}, {y}}}')
    data.extend(im.tobytes())
Path('src/display/assets/face.bin').write_bytes(data)
Path('src/display/assets/face.h').write_text('#pragma once\nstruct Glyph { int offset, width, height, top; };\nconstexpr Glyph glyphs[] = {\n' + ',\n'.join(rows) + '\n};\n' + f'constexpr int cell = {w}, origin = {(800-width)//2}, baseline = {baseline};\n')
print(f'{size}px, {width}px wide')
