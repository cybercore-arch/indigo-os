"""Делает common/icon_data.h: свои значки Indigo в двух размерах, 32 и 16 точек.

Стиль общий с логотипом: тёмная обводка, индиго и лаванда. Рисуется без сглаживания.
"""
from PIL import Image, ImageDraw

COLORS = [None, 0x14082E, 0x2E1A6E, 0x4B00BE, 0x8A72E8, 0xCDC5F0, 0xFFFFFF,
          0x808080, 0xC0C0C0, 0xFF5C8A, 0x3CC8A0, 0xFFC83C]
T, OUT, DEEP, INDIGO, VIOLET, LAV, WHITE, GRAY, SILVER, PINK, MINT, GOLD = range(12)


def folder(d):
    d.polygon([(2, 7), (11, 7), (14, 10), (28, 10), (28, 27), (2, 27)], fill=INDIGO, outline=OUT)
    d.rectangle([5, 11, 25, 16], fill=WHITE, outline=OUT)
    d.polygon([(2, 27), (6, 14), (31, 14), (27, 27)], fill=VIOLET, outline=OUT)
    d.line([(8, 16), (28, 16)], fill=LAV)


def mines(d):
    for a, b in [((15, 1), (15, 30)), ((1, 15), (30, 15)), ((6, 6), (25, 25)), ((25, 6), (6, 25))]:
        d.line([a, b], fill=LAV, width=2)
    d.ellipse([7, 7, 24, 24], fill=INDIGO, outline=OUT)
    d.rectangle([11, 11, 14, 14], fill=WHITE)
    d.point([(15, 11), (11, 15)], fill=LAV)


def paint(d):
    d.ellipse([1, 7, 27, 29], fill=LAV, outline=OUT)
    d.ellipse([17, 20, 23, 25], fill=T, outline=OUT)
    for x, y, c in [(6, 12, PINK), (13, 9, GOLD), (5, 19, MINT), (11, 22, INDIGO)]:
        d.ellipse([x, y, x + 5, y + 4], fill=c, outline=OUT)
    d.polygon([(28, 1), (31, 4), (19, 18), (16, 15)], fill=GOLD, outline=OUT)
    d.polygon([(16, 15), (19, 18), (13, 21)], fill=INDIGO, outline=OUT)


def notes(d):
    d.polygon([(6, 3), (21, 3), (27, 9), (27, 29), (6, 29)], fill=WHITE, outline=OUT)
    d.polygon([(21, 3), (21, 9), (27, 9)], fill=LAV, outline=OUT)
    for y in (13, 17, 21, 25):
        d.line([(10, y), (23 if y != 25 else 18, y)], fill=INDIGO)
    for x in (9, 13, 17):
        d.rectangle([x, 1, x + 1, 5], fill=SILVER, outline=OUT)


def about(d):
    d.rectangle([2, 3, 29, 23], fill=SILVER, outline=OUT)
    d.rectangle([5, 6, 26, 20], fill=DEEP, outline=OUT)
    d.polygon([(15, 8), (19, 14), (19, 16), (17, 18), (13, 18), (11, 16), (11, 14)],
              fill=VIOLET, outline=OUT)
    d.line([(13, 14), (13, 16)], fill=WHITE)
    d.rectangle([12, 24, 19, 26], fill=GRAY, outline=OUT)
    d.rectangle([6, 27, 25, 30], fill=SILVER, outline=OUT)


def power(d):
    d.ellipse([2, 2, 29, 29], fill=INDIGO, outline=OUT)
    d.arc([8, 9, 23, 24], 305, 235, fill=WHITE, width=3)
    d.rectangle([14, 6, 17, 15], fill=WHITE, outline=INDIGO)


def text_file(d):
    d.polygon([(7, 2), (20, 2), (26, 8), (26, 30), (7, 30)], fill=WHITE, outline=OUT)
    d.polygon([(20, 2), (20, 8), (26, 8)], fill=LAV, outline=OUT)
    for y in (13, 17, 21, 25):
        d.line([(11, y), (22, y)], fill=GRAY)


def picture(d):
    d.rectangle([2, 5, 29, 27], fill=WHITE, outline=OUT)
    d.rectangle([5, 8, 26, 24], fill=LAV, outline=OUT)
    d.polygon([(6, 23), (13, 14), (17, 19), (20, 16), (25, 23)], fill=INDIGO)
    d.ellipse([19, 10, 23, 14], fill=GOLD)


def settings(d):
    for a, b in [((15, 1), (15, 30)), ((1, 15), (30, 15)), ((5, 5), (26, 26)), ((26, 5), (5, 26))]:
        d.line([a, b], fill=SILVER, width=5)
    d.ellipse([5, 5, 26, 26], fill=SILVER, outline=OUT)
    d.ellipse([10, 10, 21, 21], fill=INDIGO, outline=OUT)
    d.rectangle([13, 13, 15, 15], fill=LAV)


def terminal(d):
    d.rectangle([1, 3, 30, 28], fill=SILVER, outline=OUT)
    d.rectangle([4, 7, 27, 25], fill=DEEP, outline=OUT)
    d.line([(7, 11), (11, 15), (7, 19)], fill=WHITE, width=2)
    d.rectangle([13, 20, 21, 21], fill=LAV)


ICONS = [('FOLDER', folder), ('MINES', mines), ('PAINT', paint), ('NOTES', notes),
         ('ABOUT', about), ('POWER', power), ('TEXT', text_file), ('PICTURE', picture), ('SETTINGS', settings),
         ('TERMINAL', terminal)]


def draw(paint_icon, size):
    im = Image.new('P', (32, 32), T)
    d = ImageDraw.Draw(im)
    paint_icon(d)
    if size != 32:
        im = im.resize((size, size), Image.NEAREST)
    return list(im.tobytes())


def main():
    out = ['// Сгенерировано tools/make_icons.py', '#pragma once', '#include <stdint.h>', '',
           'static const uint32_t ICON_COLORS[] = {%s};' %
           ', '.join('0x%06X' % (c or 0) for c in COLORS)]
    for size in (32, 16):
        out.append('static const uint8_t ICONS_%d[ICON_COUNT][%d] = {' % (size, size * size))
        out += ['    {%s},' % ','.join(map(str, draw(f, size))) for _, f in ICONS]
        out.append('};')
    open('common/icon_data.h', 'w').write('\n'.join(out) + '\n')


main()
