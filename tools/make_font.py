"""Делает common/font_data.h: буквы разной ширины.

Запуск: python3 tools/make_font.py
"""
from PIL import Image, ImageDraw, ImageFont

FONTS = '/usr/share/fonts/truetype/'
SANS = FONTS + 'dejavu/DejaVuSans.ttf'
BOLD = FONTS + 'dejavu/DejaVuSans-Bold.ttf'
SMOOTH = FONTS + 'google-fonts/ofl/opensans/OpenSans[wdth,wght].ttf'
CODES = list(range(32, 127)) + [0x401] + list(range(0x410, 0x450)) + [0x451, 0x2116]
MONO = FONTS + 'dejavu/DejaVuSansMono.ttf'
MONO_BOLD = FONTS + 'dejavu/DejaVuSansMono-Bold.ttf'
# имя, файл, размер, высота строки, базовая линия, режим ('1' - без сглаживания)
TITLE = ('title', SMOOTH, 72, 96, 74, 'L')
SETS = [
    [('small', SANS, 12, 16, 13, '1'), ('big', SANS, 16, 32, 22, '1'), ('bold', BOLD, 13, 32, 22, '1')],
    [('smooth_small', SMOOTH, 13, 16, 13, 'L'), ('smooth_big', SMOOTH, 18, 32, 22, 'L'),
     ('smooth_bold', SMOOTH, 16, 32, 22, 'L')],
    [('mono_small', MONO, 12, 16, 13, '1'), ('mono_big', MONO, 15, 32, 22, '1'),
     ('mono_bold', MONO_BOLD, 13, 32, 22, '1')],
]
FACES = [face for faces in SETS for face in faces] + [TITLE]

out = ['// Сгенерировано tools/make_font.py из DejaVu и Open Sans (см. vendor/)',
       '#pragma once', '#include "font.h"', '']
for name, path, size, height, base, mode in FACES:
    font = ImageFont.truetype(path, size)
    if path == SMOOTH:
        font.set_variation_by_name('SemiBold' if 'bold' in name or name == 'title' else 'Regular')
    glyphs, alpha = [], []
    for c in CODES:
        left, top, right, bottom = font.getbbox(chr(c), mode=mode, anchor='ls')
        w, h = right - left, bottom - top
        glyphs.append('    {0x%04X, %d, %d, %d, %d, %d, %d},' %
                      (c, round(font.getlength(chr(c), mode=mode)), left, base + top, w, h, len(alpha)))
        if w and h:
            im = Image.new('L', (w, h))
            d = ImageDraw.Draw(im)
            d.fontmode = mode
            d.text((-left, -top), chr(c), font=font, fill=255, anchor='ls')
            alpha += list(im.tobytes())
    out.append('static const uint8_t %s_ALPHA[] = {' % name.upper())
    out += ['    ' + ','.join(map(str, alpha[i:i + 24])) + ',' for i in range(0, len(alpha), 24)]
    out += ['};', 'static const glyph_t %s_GLYPHS[] = {' % name.upper()] + glyphs + ['};', '']

def entry(face):
    return '{%d, %d, %s_GLYPHS, %s_ALPHA}' % (face[3], len(CODES), face[0].upper(), face[0].upper())


out.append('const font_t FONTS[3][FONT_COUNT] = {')
out += ['    {%s},' % ', '.join(entry(f) for f in faces + [TITLE]) for faces in SETS]
out.append('};')
open('common/font_data.h', 'w').write('\n'.join(out) + '\n')
