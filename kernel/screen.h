// Экран: рисуем в задний буфер и копируем готовый кадр в видеопамять
#pragma once

void screen_init(void *framebuffer, int width, int height, int pitch_bytes);
void screen_present(void);
