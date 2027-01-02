"""Запускает ISO в QEMU с пустым диском, работает мышью и клавиатурой, проверяет картинку.

В конце перезагружает машину и смотрит, что сохранённый файл остался на диске.
"""
import os, subprocess, sys, time

with open('disk.img', 'wb') as disk:
    disk.truncate(32 * 1024 * 1024)

def boot():
    # -M pc: там диск сидит на обычном IDE, как в VirtualBox
    return subprocess.Popen(['qemu-system-x86_64', '-M', 'pc', '-m', '256', '-cdrom', sys.argv[1],
                             '-drive', 'file=disk.img,format=raw,if=ide', '-boot', 'd',
                             '-serial', 'file:serial.log', '-display', 'none', '-monitor', 'stdio'],
                            stdin=subprocess.PIPE, stdout=subprocess.DEVNULL, text=True)

qemu = boot()

def send(command, pause=0.4):
    qemu.stdin.write(command + '\n')
    qemu.stdin.flush()
    time.sleep(pause)

def shot(name):
    send('screendump ' + name, 2)
    with open(name, 'rb') as f:
        assert f.readline().strip() == b'P6'
        width, height = map(int, f.readline().split())
        f.readline()
        data = f.read()
    return lambda x, y: data[(y * width + x) * 3:][:3].hex()

failed = []

def check(name, condition):
    print(name, 'OK' if condition else 'ОШИБКА')
    if not condition:
        failed.append(name)

KEYS = {' ': 'spc', '.': 'dot', '>': 'shift-dot', '\n': 'ret'}

def type_text(text):
    for letter in text:
        send('sendkey ' + KEYS.get(letter, letter), 0.2)

def hotkey(keys):                       # клавиша вместе с Super (Win)
    send('sendkey meta_l-' + keys, 1.5)

time.sleep(20)
type_text('ivan')                         # первый запуск: имя и пароль
send('sendkey ret')
type_text('1234')
send('sendkey ret', 4)
start = shot('desktop.ppm')
check('после создания пользователя - рабочий стол', start(900, 600) == '2e1a6e')
def cpu_load(seconds):                   # доля одного ядра, которую ест эмулятор
    def used():
        with open('/proc/%d/stat' % qemu.pid) as f:
            fields = f.read().rsplit(')', 1)[1].split()
        return (int(fields[11]) + int(fields[12])) / os.sysconf('SC_CLK_TCK')
    before = used()
    time.sleep(seconds)
    return (used() - before) / seconds

load = cpu_load(10)
print('загрузка процессора в простое: %d%%' % (load * 100))
check('процессор отдыхает', load < 0.5)
check('курсор в центре', start(512, 384) == '000000' and start(513, 386) == 'ffffff')

# курсор в левый нижний угол, потом на кнопку "Пуск"
for _ in range(12):
    send('mouse_move -100 100', 0.1)
send('mouse_move 60 -20')
send('mouse_button 1')
send('mouse_button 0', 1)
menu = shot('menu.ppm')
check('мышь двигается', menu(513, 386) == 'c0c0c0')
check('меню открылось мышью', menu(200, 600) == 'c0c0c0')

send('sendkey esc', 1)
check('Esc закрывает меню', shot('closed.ppm')(200, 600) == '2e1a6e')

position = [0, 0]

def move_to(x, y):
    while position != [x, y]:
        dx = max(-50, min(50, x - position[0]))
        dy = max(-50, min(50, y - position[1]))
        send('mouse_move %d %d' % (dx, dy), 0.1)
        position[0] += dx
        position[1] += dy

def click(x, y):
    move_to(x, y)
    send('mouse_button 1')
    send('mouse_button 0', 1)

for _ in range(12):                      # курсор в левый верхний угол
    send('mouse_move -100 -100', 0.1)

hotkey('ret')                            # консоль на весь экран
check('консоль открывается', shot('term.ppm')(900, 600) == '101018')
type_text('echo kitten > fromterm.txt\nmkdir games\n')

hotkey('m')                              # два окна: консоль слева, сапёр справа
two = shot('two.ppm')
check('окна встают плиткой', two(516, 8) == '4b0082' and two(6, 28) == '808080' and two(300, 600) == '101018')

hotkey('p')                              # третье окно - справа снизу
move_to(600, 600)
send('mouse_button 1')
move_to(700, 600)
send('mouse_button 0', 1)
check('в Paint можно рисовать', shot('paint.ppm')(650, 600) == '000000')

hotkey('spc')
check('окно становится главным', shot('main.ppm')(140, 374) == '000000')
hotkey('f')
check('окно на весь экран', shot('full.ppm')(386, 374) == '000000')
hotkey('f')

hotkey('q')
hotkey('q')
check('окна закрываются клавишей', shot('one.ppm')(900, 600) == '101018')

hotkey('2')
check('второй рабочий стол пуст', shot('empty.ppm')(900, 600) == '2e1a6e')
hotkey('b')                              # Блокнот
type_text('hello')
note = shot('notes.ppm')
check('Блокнот печатает', any(note(x, y) == '000000' for x in range(312, 356) for y in range(293, 309)))

send('sendkey meta_l', 1)
check('клавиша Win открывает меню', shot('win.ppm')(250, 385) == '4b0082')
send('sendkey esc', 1)
busy = cpu_load(5)
print('загрузка с двумя программами: %d%%' % (busy * 100))
check('ждущие программы не грузят процессор', busy < 0.5)

hotkey('1')
check('первый рабочий стол на месте', shot('back.ppm')(900, 600) == '101018')
hotkey('shift-2')                        # консоль переезжает к Блокноту
check('окно переносится на другой стол', shot('moved.ppm')(900, 600) == '2e1a6e')
hotkey('2')

send('sendkey alt-shift', 0.5)           # русская раскладка
hotkey('left')                           # выбрать Блокнот (он слева)
type_text('ghbdtn')
shot('both.ppm')
# Блокнот в левой плитке: "Сохранить"
click(6 + (502 - 424) // 2 + 145, 269)
shot('saved.ppm')

send('quit')
qemu.wait(timeout=20)
with open('disk.img', 'rb') as disk:
    data = disk.read(2 * 1024 * 1024)
check('диск размечен', data[:8] == b'INDIGOF2')
check('заметка записана на диск', 'helloпривет'.encode() in data and 'Заметка.txt'.encode() in data)
check('консоль пишет файлы', b'fromterm.txt' in data and b'kitten' in data)

qemu = boot()                           # вторая загрузка с тем же диском
time.sleep(20)
check('после перезагрузки просит войти', shot('login.ppm')(200, 600) == '2e1a6e')
type_text('1111')                         # неверный пароль не пускает
send('sendkey ret', 4)
check('неверный пароль не пускает', shot('wrong.ppm')(100, 742) == '2e1a6e')
type_text('1234')
send('sendkey ret', 4)
check('верный пароль пускает', shot('in.ppm')(100, 742) != '2e1a6e')
position[:] = [0, 0]
for _ in range(16):
    send('mouse_move -100 -100', 0.1)
hotkey('e')                              # Проводник: games, fromterm.txt, Заметка.txt
explorer = shot('explorer.ppm')
check('Проводник видит файл после перезагрузки',
      any(explorer(x, y) == '000000' for x in range(52, 150) for y in range(152, 170)))

click(300, 161)                          # два щелчка по заметке открывают Блокнот
click(300, 161)
check('Проводник открывает файл в Блокноте', shot('open.ppm')(516, 8) == '4b0082')
hotkey('q')

hotkey('i')                              # "О системе": роняем саму программу
click(822, 409)
crash = shot('crash.ppm')
check('упавшая программа закрыта с сообщением', crash(307, 310) == '4b0082' and crash(330, 340) == 'c0c0c0')
click(800, 600)                          # закрыть сообщение
send('sendkey meta_l', 1)
check('система после этого работает', shot('alive.ppm')(250, 385) == '4b0082')
send('sendkey esc', 1)

hotkey('i')                              # а теперь ошибка в ядре
click(822, 443)
click(822, 443)
check('экран ошибки', shot('panic.ppm')(20, 20) == '1e0f5c')
send('sendkey ret', 20)
again = shot('again.ppm')
check('после Enter перезагрузка', again(900, 600) == '2e1a6e' and again(100, 742) == '2e1a6e')
type_text('1234')
send('sendkey ret', 4)
position[:] = [0, 0]
for _ in range(16):
    send('mouse_move -100 -100', 0.1)
hotkey('s')                              # "Настройки": тема "Море"
click(412, 255)
check('тема меняется', shot('theme.ppm')(1, 300) == '0e4f6e')
send('quit')
qemu.wait(timeout=20)
with open('serial.log', errors='replace') as log:
    print('--- журнал ядра ---\n' + log.read())
sys.exit(1 if failed else 0)
