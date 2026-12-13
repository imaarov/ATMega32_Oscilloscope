#ifndef GRAPHIC_DRIVER
#define GRAPHIC_DRIVER

#include <stdint.h>

#define SAMPLE_COUNT         128U

void clear_framebuffer(void);
void draw_pixel(uint8_t x, uint8_t y);
void draw_line(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1);
void draw_waveform(void);
uint8_t map_sample_to_y(uint16_t sample);

#endif
