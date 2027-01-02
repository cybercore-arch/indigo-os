// Системные вызовы: единственный способ программы попросить что-то у ядра
#pragma once
#include "interrupts.h"

void syscall(frame_t *frame);
