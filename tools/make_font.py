"""Делает kernel/font_data.h из шрифта DejaVu Sans Mono (8x16, латиница и кириллица)."""
from PIL import Image, ImageDraw, ImageFont
codes = list(range(32, 127)) + [0x401] + list(range(0x410, 0x450)) + [0x451]
font = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf', 12)
out = ['// Сгенерировано tools/make_font.py из DejaVu Sans Mono', '#pragma once', '#include <stdint.h>', '',
       'static const struct { uint16_t code; uint8_t rows[16]; } FONT[] = {']
for c in codes:
    im = Image.new('1', (8, 16)); d = ImageDraw.Draw(im); d.fontmode = '1'
    d.text((0, 1), chr(c), font=font, fill=1)
    rows = [sum((0x80 >> x) for x in range(8) if im.getpixel((x, y))) for y in range(16)]
    out.append('    {0x%04X, {%s}},' % (c, ','.join(map(str, rows))))
out.append('};')
open('kernel/font_data.h', 'w').write('\n'.join(out) + '\n')
