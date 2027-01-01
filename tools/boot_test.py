"""Запускает ISO в QEMU, двигает мышь, жмёт клавиши и проверяет картинку."""
import subprocess, sys, time

qemu = subprocess.Popen(['qemu-system-x86_64', '-M', 'q35', '-m', '256', '-cdrom', sys.argv[1],
                         '-display', 'none', '-monitor', 'stdio'],
                        stdin=subprocess.PIPE, stdout=subprocess.DEVNULL, text=True)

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

time.sleep(20)
start = shot('desktop.ppm')
check('рабочий стол', start(700, 300) == '2e1a6e')
check('курсор в центре', start(512, 384) == '000000' and start(513, 386) == 'ffffff')

# курсор в левый нижний угол, потом на кнопку "Пуск"
for _ in range(12):
    send('mouse_move -100 100', 0.1)
send('mouse_move 60 -20')
send('mouse_button 1')
send('mouse_button 0', 1)
menu = shot('menu.ppm')
check('мышь двигается', menu(512, 384) == '2e1a6e')
check('меню открылось мышью', menu(200, 600) == 'c0c0c0')

send('sendkey esc', 1)
check('Esc закрывает меню', shot('closed.ppm')(200, 600) == '2e1a6e')

for letter in 'hello':
    send('sendkey ' + letter, 0.2)
typed = shot('typed.ppm')
check('буквы печатаются', any(typed(x, y) == '000000' for x in range(60, 140) for y in range(90, 122)))

send('sendkey meta_l', 1)
check('клавиша Win открывает меню', shot('win.ppm')(200, 600) == 'c0c0c0')

send('quit')
qemu.wait(timeout=20)
sys.exit(1 if failed else 0)
