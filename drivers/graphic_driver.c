#include "graphic_driver.h"
#include "lcd_driver.h"

uint8_t framebuffer[LCD_BUFFER_SIZE];
volatile uint16_t samples[SAMPLE_COUNT];

void clear_framebuffer(void) {
    for (uint16_t i = 0; i < LCD_BUFFER_SIZE; i++) {
        framebuffer[i] = 0;
    }
}

void draw_pixel(uint8_t x, uint8_t y) {
    if (x >= LCD_WIDTH || y >= LCD_HEIGHT) {
        return;
    }

    uint8_t page = y / 8;
    uint8_t bit  = y % 8;

    uint16_t index = (uint16_t)page * LCD_WIDTH + x;

    framebuffer[index] |= (uint8_t)(1U << bit);
}

void draw_line(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1) {
    int16_t x = x0;
    int16_t y = y0;

    int16_t dx = (int16_t)x1 - x0;
    int16_t dy = (int16_t)y1 - y0;

    int16_t sx = dx >= 0 ? 1 : -1;
    int16_t sy = dy >= 0 ? 1 : -1;

    if (dx < 0)
        dx = -dx;
    if (dy < 0)
        dy = -dy;

    dy = -dy;

    int16_t error = dx + dy;

    while (1) {
        draw_pixel((uint8_t)x, (uint8_t)y);

        if (x == x1 && y == y1) {
            break;
        }

        int16_t e2 = 2 * error;

        if (e2 >= dy) {
            error += dy;
            x += sx;
        }

        if (e2 <= dx) {
            error += dx;
            y += sy;
        }
    }
}

uint8_t map_sample_to_y(uint16_t sample) {
    if (sample > 1023U) {
        sample = 1023U;
    }

    uint32_t scaled = ((uint32_t)sample * (LCD_HEIGHT - 1U)) / 1023U;

    return (uint8_t)((LCD_HEIGHT - 1U) - scaled);
}

void draw_waveform(void) {
    uint8_t previous_y = map_sample_to_y(samples[0]);

    for (uint8_t i = 1; i < SAMPLE_COUNT; i++) {
        uint8_t current_y = map_sample_to_y(samples[i]);

        draw_line(i - 1, previous_y, i, current_y);

        previous_y = current_y;
    }
}

