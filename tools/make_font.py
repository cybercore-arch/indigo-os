"""Делает common/font_data.h из Open Sans: сглаженные буквы разной ширины.

Запуск: python3 tools/make_font.py [путь к OpenSans.ttf]
"""
import sys
from PIL import Image, ImageDraw, ImageFont

PATH = sys.argv[1] if len(sys.argv) > 1 else \
    '/usr/share/fonts/truetype/google-fonts/ofl/opensans/OpenSans[wdth,wght].ttf'
CODES = list(range(32, 127)) + [0x401] + list(range(0x410, 0x450)) + [0x451, 0x2116]
# имя, начертание, размер, высота строки, базовая линия
FACES = [('small', 'Regular', 14, 16, 13),
         ('big', 'Regular', 20, 32, 23),
         ('bold', 'SemiBold', 19, 32, 23),
         ('title', 'SemiBold', 72, 96, 74)]

out = ['// Сгенерировано tools/make_font.py из Open Sans (vendor/opensans/OFL.txt)',
       '#pragma once', '#include "font.h"', '']
for name, style, size, height, base in FACES:
    font = ImageFont.truetype(PATH, size)
    font.set_variation_by_name(style)
    glyphs, alpha = [], []
    for c in CODES:
        left, top, right, bottom = font.getbbox(chr(c), anchor='ls')
        w, h = right - left, bottom - top
        glyphs.append('    {0x%04X, %d, %d, %d, %d, %d, %d},' %
                      (c, round(font.getlength(chr(c))), left, base + top, w, h, len(alpha)))
        if w and h:
            im = Image.new('L', (w, h))
            ImageDraw.Draw(im).text((-left, -top), chr(c), font=font, fill=255, anchor='ls')
            alpha += list(im.tobytes())
    out.append('static const uint8_t %s_ALPHA[] = {' % name.upper())
    out += ['    ' + ','.join(map(str, alpha[i:i + 24])) + ',' for i in range(0, len(alpha), 24)]
    out += ['};', 'static const glyph_t %s_GLYPHS[] = {' % name.upper()] + glyphs + ['};', '']

out.append('const font_t FONTS[FONT_COUNT] = {')
out += ['    {%d, %d, %s_GLYPHS, %s_ALPHA},' % (f[3], len(CODES), f[0].upper(), f[0].upper()) for f in FACES]
out.append('};')
open('common/font_data.h', 'w').write('\n'.join(out) + '\n')
