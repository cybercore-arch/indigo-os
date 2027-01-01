"""Проверяет снимок из QEMU: загрузилась ли система до рабочего стола."""
import sys

with open(sys.argv[1], 'rb') as f:
    assert f.readline().strip() == b'P6'
    width, height = map(int, f.readline().split())
    f.readline()
    data = f.read()

def pixel(x, y):
    i = (y * width + x) * 3
    return data[i:i + 3].hex()

checks = {'обои': (pixel(width // 2, height // 2), '2e1a6e'),
          'панель задач': (pixel(width // 2, height - 20), 'c0c0c0')}
print('Разрешение:', width, 'x', height)
for name, (got, want) in checks.items():
    print(name, got, 'OK' if got == want else 'ОШИБКА, ждали ' + want)
sys.exit(any(got != want for got, want in checks.values()))
