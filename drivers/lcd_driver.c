/**
 * @file lcd_driver.c
 * @author Imaarov
 * @brief Minimal SSD1306 driver for ATmega32 using hardware TWI.
 *
 * This file owns the SSD1306/TWI communication only.
 * The application owns and draws into its framebuffer, then passes
 * that framebuffer to lcd_flush().
 */

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>

#include "lcd_driver.h"

/* SSD1306 configuration for a 128x64 display. */
#define SSD1306_ADDR    0x3C
#define OLED_COLUMNS    16U       /* 16 text cells, 8 pixels each */
#define OLED_PAGES      8U        /* 8 pages, 8 pixels high each */
#define OLED_WIDTH      (OLED_COLUMNS * 8U)
#define OLED_SLA_W      (SSD1306_ADDR << 1)

static uint8_t cursor_x = 0;


/* -------------------------------------------------------------------------- */
/* TWI / I2C low-level functions                                              */
/* -------------------------------------------------------------------------- */

static void twi_init(void)
{
    /* ATmega32 TWI pins: PC0 = SCL, PC1 = SDA. */
    DDRC &= (uint8_t)~(_BV(PC0) | _BV(PC1));

    /* Enable internal pull-ups. External pull-ups may also be required. */
    PORTC |= _BV(PC0) | _BV(PC1);

    /* TWI clock = 100 kHz when F_CPU = 16 MHz and prescaler = 1. */
    TWSR = 0x00;
    TWBR = (uint8_t)((F_CPU / 100000UL - 16UL) / 2UL);

    TWCR = _BV(TWEN);
}

static void twi_start(void)
{
    TWCR = _BV(TWINT) | _BV(TWSTA) | _BV(TWEN);

    while (!(TWCR & _BV(TWINT)))
    {
        /* Wait for START condition transmission to complete. */
    }
}

static void twi_write(uint8_t data)
{
    TWDR = data;
    TWCR = _BV(TWINT) | _BV(TWEN);

    while (!(TWCR & _BV(TWINT)))
    {
        /* Wait for byte transmission to complete. */
    }
}

static void twi_stop(void)
{
    TWCR = _BV(TWINT) | _BV(TWEN) | _BV(TWSTO);

    while (TWCR & _BV(TWSTO))
    {
        /* Wait until STOP has been sent. */
    }
}


/* -------------------------------------------------------------------------- */
/* SSD1306 command and addressing helpers                                    */
/* -------------------------------------------------------------------------- */

static void oled_commands(const uint8_t *commands, uint8_t count)
{
    uint8_t i;

    twi_start();
    twi_write(OLED_SLA_W);
    twi_write(0x00); /* SSD1306 control byte: following bytes are commands. */

    for (i = 0; i < count; i++)
    {
        twi_write(commands[i]);
    }

    twi_stop();
}

/* Set a pixel column (0..127) and page (0..7) in page-addressing mode. */
static void oled_set_pixel_position(uint8_t column, uint8_t page)
{
    uint8_t commands[3];

    commands[0] = (uint8_t)(0xB0 | (page & 0x07));
    commands[1] = (uint8_t)(0x00 | (column & 0x0F));
    commands[2] = (uint8_t)(0x10 | ((column >> 4) & 0x0F));

    oled_commands(commands, 3);
}

/* Text coordinates use 8-pixel-wide cells, not individual pixels. */
static void oled_set_text_position(uint8_t x, uint8_t page)
{
    oled_set_pixel_position((uint8_t)(x * 8U), page);
}

/* Clear the physical display directly; no application framebuffer is used. */
static void oled_clear(void)
{
    uint8_t page;
    uint8_t column;

    for (page = 0; page < OLED_PAGES; page++)
    {
        oled_set_pixel_position(0, page);

        twi_start();
        twi_write(OLED_SLA_W);
        twi_write(0x40); /* SSD1306 control byte: following bytes are data. */

        for (column = 0; column < OLED_WIDTH; column++)
        {
            twi_write(0x00);
        }

        twi_stop();
    }

    cursor_x = 0;
    oled_set_text_position(0, 0);
}


/* -------------------------------------------------------------------------- */
/* Small 5x7 font                                                             */
/* -------------------------------------------------------------------------- */

/* Only the characters used by the original text interface are included. */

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

static const uint8_t f_right[5] = {
    0x08, 0x08, 0x2A, 0x1C, 0x08
};

static const uint8_t f_left[5] = {
    0x08, 0x1C, 0x2A, 0x08, 0x08
};

static const uint8_t f_up[5] = {
    0x04, 0x02, 0x7F, 0x02, 0x04
};

static const uint8_t f_down[5] = {
    0x10, 0x20, 0x7F, 0x20, 0x10
};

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


/* -------------------------------------------------------------------------- */
/* Public LCD-compatible API                                                  */
/* -------------------------------------------------------------------------- */

void lcd_init(void)
{
    static const uint8_t init_commands[] = {
        0xAE,             /* Display OFF */
        0xD5, 0x80,       /* Display clock */
        0xA8, 0x3F,       /* Multiplex ratio: 64 rows */
        0xD3, 0x00,       /* Display offset */
        0x40,             /* Display start line */
        0x8D, 0x14,       /* Charge pump */
        0x20, 0x02,       /* Page addressing mode */
        0xA1,             /* Segment remap */
        0xC8,             /* COM scan direction */
        0xDA, 0x12,       /* COM pin configuration */
        0x81, 0x7F,       /* Contrast */
        0xD9, 0xF1,       /* Pre-charge period */
        0xDB, 0x40,       /* VCOMH level */
        0xA4,             /* Display follows RAM */
        0xA6,             /* Normal display */
        0xAF              /* Display ON */
    };

    _delay_ms(50);

    twi_init();

    oled_commands(init_commands, (uint8_t)sizeof(init_commands));

    _delay_ms(10);

    lcd_cmd(0x01); /* Clear display. */
}

void lcd_cmd(uint8_t c)
{
    if (c == 0x01) /* Clear display. */
    {
        oled_clear();
    }
    else if (c == 0x02) /* Return home. */
    {
        cursor_x = 0;
        oled_set_text_position(0, 0);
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
        x = OLED_COLUMNS - 1U;
    }

    if (y >= OLED_PAGES)
    {
        y = OLED_PAGES - 1U;
    }

    cursor_x = x;
    oled_set_text_position(x, y);
}

void lcd_puts(const char *s)
{
    uint8_t i;
    const uint8_t *glyph;

    if ((s == 0) || (cursor_x >= OLED_COLUMNS))
    {
        return;
    }

    twi_start();
    twi_write(OLED_SLA_W);
    twi_write(0x40); /* Following bytes are display data. */

    while ((*s != '\0') && (cursor_x < OLED_COLUMNS))
    {
        glyph = font_get(*s++);

        /* Five glyph columns. */
        for (i = 0; i < 5; i++)
        {
            twi_write(glyph[i]);
        }

        /* Three blank columns: each text cell is eight pixels wide. */
        twi_write(0x00);
        twi_write(0x00);
        twi_write(0x00);

        cursor_x++;
    }

    twi_stop();
}

/*
 * Transfer an application-owned 128x64 framebuffer to the OLED.
 * The framebuffer uses SSD1306 page layout: 128 bytes per page,
 * with each byte representing eight vertical pixels.
 */
void lcd_flush(const uint8_t *buffer)
{
    uint8_t page;
    uint8_t column;

    if (buffer == 0)
    {
        return;
    }

    for (page = 0; page < OLED_PAGES; page++)
    {
        oled_set_pixel_position(0, page);

        twi_start();
        twi_write(OLED_SLA_W);
        twi_write(0x40); /* Following bytes are display data. */

        for (column = 0; column < OLED_WIDTH; column++)
        {
            uint16_t index = (uint16_t)page * OLED_WIDTH + column;
            twi_write(buffer[index]);
        }

        twi_stop();
    }
}
