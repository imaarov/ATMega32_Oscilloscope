/**
 * @file lcd_driver.c
 * @author Imaarov
 * @brief Ideally you should have the HAL for this part or use AI for this, the project focus is not making lcd driver, there are lots of driver headers and source you can use, this is one of them
 * @version 0.1
 * @date 2026-12-04
 * 
 * @copyright Copyright (c) 2026
 * 
 */
#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>
#include "lcd_driver.h"

/* SimulIDE SSD1306 default address: decimal 62 = 0x3E */
#define SSD1306_ADDR  0x3C
#define OLED_COLUMNS  16
#define OLED_PAGES    8

#define OLED_SLA_W    (SSD1306_ADDR << 1)

static uint8_t cursor_x = 0;



static void twi_init(void)
{
    /* PC0 = SCL, PC1 = SDA */
    DDRC &= ~((1 << PC0) | (1 << PC1));

    /* enable internal pull-ups */
    PORTC |= (1 << PC0) | (1 << PC1);

    /* TWI clock = 100 kHz when F_CPU = 16 MHz */
    TWSR = 0x00;
    TWBR = (uint8_t)((F_CPU / 100000UL - 16UL) / 2UL);

    TWCR = (1 << TWEN);
}

static void twi_start(void)
{
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);

    while (!(TWCR & (1 << TWINT)))
    {
    }
}

static void twi_write(uint8_t data)
{
    TWDR = data;
    TWCR = (1 << TWINT) | (1 << TWEN);

    while (!(TWCR & (1 << TWINT)))
    {
    }
}

static void twi_stop(void)
{
    TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);

    while (TWCR & (1 << TWSTO))
    {
    }
}


/* ---------- SSD1306 commands ---------- */

static void oled_commands(const uint8_t *commands, uint8_t count)
{
    uint8_t i;

    twi_start();
    twi_write(OLED_SLA_W);
    twi_write(0x00);             /* Command control byte */

    for (i = 0; i < count; i++)
    {
        twi_write(commands[i]);
    }

    twi_stop();
}

/*
 * Each text row uses one 8-pixel-high OLED page.
 * x is a text column (0..15), y is a page (0..7).
 */
static void oled_set_position(uint8_t x, uint8_t y)
{
    uint8_t column = x * 8;
    uint8_t commands[3];

    commands[0] = 0xB0 | (y & 0x07);
    commands[1] = 0x00 | (column & 0x0F);
    commands[2] = 0x10 | ((column >> 4) & 0x0F);

    oled_commands(commands, 3);
}

static void oled_clear(void)
{
    uint8_t page;
    uint8_t i;

    for (page = 0; page < OLED_PAGES; page++)
    {
        oled_set_position(0, page);

        twi_start();
        twi_write(OLED_SLA_W);
        twi_write(0x40);         /* Display data control byte */

        for (i = 0; i < 128; i++)
        {
            twi_write(0x00);
        }

        twi_stop();
    }

    cursor_x = 0;
    oled_set_position(0, 0);
}


/* ---------- Small 5x7 font ---------- */

/* Only the characters used by your current game are included. */

static const uint8_t f_space[5] = {
    0x00, 0x00, 0x00, 0x00, 0x00
};

static const uint8_t f_dot[5] = {
    0x00, 0x00, 0x60, 0x60, 0x00
};

static const uint8_t f_A[5] = {
    0x7E, 0x11, 0x11, 0x11, 0x7E
};

static const uint8_t f_E[5] = {
    0x7F, 0x49, 0x49, 0x49, 0x41
};

static const uint8_t f_G[5] = {
    0x3E, 0x41, 0x49, 0x49, 0x7A
};

static const uint8_t f_M[5] = {
    0x7F, 0x02, 0x0C, 0x02, 0x7F
};

static const uint8_t f_O[5] = {
    0x3E, 0x41, 0x41, 0x41, 0x3E
};

static const uint8_t f_P[5] = {
    0x7F, 0x09, 0x09, 0x09, 0x06
};

static const uint8_t f_R[5] = {
    0x7F, 0x09, 0x19, 0x29, 0x46
};

static const uint8_t f_S[5] = {
    0x46, 0x49, 0x49, 0x49, 0x31
};

static const uint8_t f_V[5] = {
    0x1F, 0x20, 0x40, 0x20, 0x1F
};

static const uint8_t f_a[5] = {
    0x20, 0x54, 0x54, 0x54, 0x78
};

static const uint8_t f_e[5] = {
    0x38, 0x54, 0x54, 0x54, 0x18
};

static const uint8_t f_k[5] = {
    0x7F, 0x10, 0x28, 0x44, 0x00
};

static const uint8_t f_r[5] = {
    0x7C, 0x08, 0x04, 0x04, 0x08
};

static const uint8_t f_s[5] = {
    0x48, 0x54, 0x54, 0x54, 0x20
};

static const uint8_t f_t[5] = {
    0x04, 0x3F, 0x44, 0x40, 0x20
};

static const uint8_t f_y[5] = {
    0x0C, 0x50, 0x50, 0x50, 0x3C
};

static const uint8_t f_right[5] = { 0x08, 0x08, 0x2A, 0x1C, 0x08 };  /* → */
static const uint8_t f_left[5]  = { 0x08, 0x1C, 0x2A, 0x08, 0x08 };  /* ← */
static const uint8_t f_up[5]    = { 0x04, 0x02, 0x7F, 0x02, 0x04 };  /* ↑ */
static const uint8_t f_down[5]  = { 0x10, 0x20, 0x7F, 0x20, 0x10 };  /* ↓ */

static const uint8_t f_0[5] = {0x3E, 0x51, 0x49, 0x45, 0x3E};
static const uint8_t f_1[5] = {0x00, 0x42, 0x7F, 0x40, 0x00};
static const uint8_t f_2[5] = {0x42, 0x61, 0x51, 0x49, 0x46};
static const uint8_t f_3[5] = {0x21, 0x41, 0x45, 0x4B, 0x31};
static const uint8_t f_4[5] = {0x18, 0x14, 0x12, 0x7F, 0x10};
static const uint8_t f_5[5] = {0x27, 0x45, 0x45, 0x45, 0x39};
static const uint8_t f_6[5] = {0x3C, 0x4A, 0x49, 0x49, 0x30};
static const uint8_t f_7[5] = {0x01, 0x71, 0x09, 0x05, 0x03};
static const uint8_t f_8[5] = {0x36, 0x49, 0x49, 0x49, 0x36};
static const uint8_t f_9[5] = {0x06, 0x49, 0x49, 0x29, 0x1E};

static const uint8_t f_asterisk[5] = {
    0x14, 0x08, 0x3E, 0x08, 0x14
};

static const uint8_t *font_get(char c)
{
    switch (c)
    {
        case ' ': return f_space;
        case '.': return f_dot;

        case 'A': return f_A;
        case 'E': return f_E;
        case 'G': return f_G;
        case 'M': return f_M;
        case 'O': return f_O;
        case 'P': return f_P;
        case 'R': return f_R;
        case 'S': return f_S;
        case 'V': return f_V;

        case 'a': return f_a;
        case 'e': return f_e;
        case 'k': return f_k;
        case 'r': return f_r;
        case 's': return f_s;
        case 't': return f_t;
        case 'y': return f_y;
        case '>': return f_right;
        case '<': return f_left;
        case 'v': return f_down;
        case '^': return f_up;
        case '*': return f_asterisk;
        case '0': return f_0;
        case '1': return f_1;
        case '2': return f_2;
        case '3': return f_3;
        case '4': return f_4;
        case '5': return f_5;
        case '6': return f_6;
        case '7': return f_7;
        case '8': return f_8;
        case '9': return f_9;

        default: return f_space;
    }
}


/* ---------- LCD-compatible functions ---------- */

void lcd_init(void)
{
    static const uint8_t init_commands[] = {
        0xAE,             /* Display OFF */
        0xD5, 0x80,       /* Clock */
        0xA8, 0x3F,       /* Multiplex ratio: 64 rows */
        0xD3, 0x00,       /* Display offset */
        0x40,             /* Start line */
        0x8D, 0x14,       /* Charge pump */
        0x20, 0x02,       /* Page addressing mode */
        0xA1,             /* Segment remap */
        0xC8,             /* COM scan direction */
        0xDA, 0x12,       /* COM pin configuration */
        0x81, 0x7F,       /* Contrast */
        0xD9, 0xF1,       /* Pre-charge */
        0xDB, 0x40,       /* VCOMH level */
        0xA4,             /* Display follows RAM */
        0xA6,             /* Normal display */
        0xAF              /* Display ON */
    };

    _delay_ms(50);

    twi_init();

    oled_commands(
        init_commands,
        (uint8_t)sizeof(init_commands)
    );

    _delay_ms(10);

    lcd_cmd(0x01);
}

void lcd_cmd(uint8_t c)
{
    if (c == 0x01)           /* Keep existing LCD clear calls */
    {
        oled_clear();
    }
    else if (c == 0x02)      /* Home */
    {
        cursor_x = 0;
        oled_set_position(0, 0);
    }
    else
    {
        oled_commands(&c, 1);
    }
}

void lcd_gotoxy(uint8_t x, uint8_t y)
{
    if (x >= OLED_COLUMNS)
    {
        x = OLED_COLUMNS - 1;
    }

    if (y >= OLED_PAGES)
    {
        y = OLED_PAGES - 1;
    }

    cursor_x = x;
    oled_set_position(x, y);
}

void lcd_puts(const char *s)
{
    uint8_t i;
    const uint8_t *glyph;

    if (s == 0 || cursor_x >= OLED_COLUMNS)
    {
        return;
    }

    twi_start();
    twi_write(OLED_SLA_W);
    twi_write(0x40);         /* Display data */

    while (*s && cursor_x < OLED_COLUMNS)
    {
        glyph = font_get(*s++);

        /* Five character columns */
        for (i = 0; i < 5; i++)
        {
            twi_write(glyph[i]);
        }

        /* Three blank columns: each text cell is 8 pixels wide */
        twi_write(0x00);
        twi_write(0x00);
        twi_write(0x00);

        cursor_x++;
    }

    twi_stop();
}

