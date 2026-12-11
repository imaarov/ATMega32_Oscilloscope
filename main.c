/**
 * @file main.c
 * @brief ATmega32 oscilloscope application.
 *
 * Hardware access is provided by adc_driver and lcd_driver.
 * The application owns the sample array and the graphics framebuffer.
 *
 * TODO sections below are intentionally left for the application author:
 * framebuffer operations, coordinate mapping, grid and waveform drawing.
 */

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <stdint.h>
#include <stdlib.h>
#include <util/delay.h>

#include "drivers/adc_driver.h"
#include "drivers/lcd_driver.h"

#define SAMPLE_COUNT          128U
#define SAMPLE_DELAY_US       150U

/* Raw 10-bit ADC readings: valid range is 0..1023. */
static uint16_t samples[SAMPLE_COUNT];

/* SSD1306 page-layout framebuffer: 128 * 64 / 8 = 1024 bytes. */
static uint8_t framebuffer[LCD_BUFFER_SIZE];


/* -------------------------------------------------------------------------- */
/* Data acquisition                                                           */
/* -------------------------------------------------------------------------- */

static void acquire_samples(void)
{
    uint8_t i;

    for (i = 0; i < SAMPLE_COUNT; i++)
    {
        samples[i] = adc_read();

        /*
         * This is a delay AFTER each conversion, not the complete sample
         * period. At 16 MHz with ADC prescaler 128, a normal conversion
         * takes about 104 us, so the approximate sample period is 254 us.
         * This is an initial, simple sampling method; it is not a precision
         * timer-driven sampler.
         */
        _delay_us(SAMPLE_DELAY_US);
    }
}


/* -------------------------------------------------------------------------- */
/* Framebuffer operations - YOUR IMPLEMENTATION                               */
/* -------------------------------------------------------------------------- */

static void clear_framebuffer(void)
{
    /* TODO: Set every byte in framebuffer[] to zero. */
    for (uint16_t i = 0; i < LCD_BUFFER_SIZE; i++)
        framebuffer[i] = 0x00;
}

static void draw_pixel(uint8_t x, uint8_t y)
{
    if (x >= LCD_WIDTH || y >= LCD_HEIGHT)
        return;
    uint8_t page  = y / 8;
    uint8_t bit   = y % 8;
    uint16_t index = (page * 128) + x;

    framebuffer[index] |= (1U << bit);
}


/* -------------------------------------------------------------------------- */
/* Graphics primitives - YOUR IMPLEMENTATION                                  */
/* -------------------------------------------------------------------------- */

static void draw_lineV(uint8_t x0, uint8_t y0,
                      uint8_t x1, uint8_t y1)
{
    // Bresenham's Line Algorithm

    if (y0 > y1)
    {
        uint8_t tempx0 = x0;
        uint8_t tempy0 = y0;
        x0 = x1;
        x1 = tempx0;

        y0 = y1;
        y1 = tempy0;
    }

    int16_t dx_signed = (int16_t)x1 - x0;
    int8_t direction = dx_signed < 0 ? -1 : 1;

    int16_t dx = abs(dx_signed);
    int16_t dy = y1 - y0;

    if (dy != 0)
    {
        int16_t x = x0;
        int16_t p = 2 * dx - dy;

        for (uint16_t i = 0; i < dy + 1; i++)
        {
            draw_pixel(x, y0 + i);

            if (p >= 0)
            {
                x += direction;
                p = p - 2 * dy;
            }
            p = p + 2 * dx;
        }
    }
}
static void draw_lineH(uint8_t x0, uint8_t y0,
                      uint8_t x1, uint8_t y1)
{
    // Bresenham's Line Algorithm

    if (x0 > x1)
    {
        uint8_t tempx0 = x0;
        uint8_t tempy0 = y0;
        x0 = x1;
        x1 = tempx0;

        y0 = y1;
        y1 = tempy0;
    }

    int16_t dx = x1 - x0;
    int16_t dy_signed = (int16_t)y1 - y0;

    int8_t direction = dy_signed < 0 ? -1 : 1;
    int16_t dy = abs(dy_signed);

    if (dx != 0)
    {
        int16_t y = y0;
        int16_t p = 2 * dy - dx;

        for (uint16_t i = 0; i < dx + 1; i++)
        {
            draw_pixel(x0 + i, y);

            if (p >= 0)
            {
                y += direction;
                p = p - 2 * dx;
            }
            p = p + 2 * dy;
        }
    }
}

static void draw_line(uint8_t x0, uint8_t y0,
                      uint8_t x1, uint8_t y1)
{
    if (x0 == x1 && y0 == y1)
    {
        draw_pixel(x0, y0);
        return;
    }
    if (abs(x1 - x0) > abs(y1 - y0))
        draw_lineH(x0, y0, x1, y1);
    else
        draw_lineV(x0, y0, x1, y1);
}
static uint8_t map_sample_to_y(uint16_t sample)
{
    /* TODO: Map an ADC value (0..1023) to a screen Y coordinate (0..63). */
    (void)sample;
    return 0;
}

static void draw_grid(void)
{
    /* TODO: Draw the oscilloscope grid into framebuffer[]. */
    (void)draw_pixel; /* Keep the primitive available for your implementation. */
}

static void draw_waveform(void)
{
    /*
     * TODO:
     * 1. Convert samples[0] to its Y coordinate.
     * 2. Visit the remaining samples.
     * 3. Map each ADC value to a Y coordinate.
     * 4. Connect consecutive samples with draw_line().
     *
     * The sample index can be used as the X coordinate because there are
     * 128 samples and 128 horizontal display pixels.
     */
    (void)draw_line;
    (void)map_sample_to_y;
    (void)samples;
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */

int main(void)
{
    adc_init();
    lcd_init();
    draw_pixel(64, 32);
    draw_pixel(0, 0);
    draw_pixel(127, 63);
    lcd_flush(framebuffer);

    _delay_ms(2000);

    clear_framebuffer();
    lcd_flush(framebuffer);

    while (1)
    {
    }

    return 0;
}
