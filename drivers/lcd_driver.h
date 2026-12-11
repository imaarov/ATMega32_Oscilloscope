#ifndef LCD_DRIVER_H
#define LCD_DRIVER_H

#include <stdint.h>

#define LCD_WIDTH         128U
#define LCD_HEIGHT        64U
#define LCD_BUFFER_SIZE   ((LCD_WIDTH * LCD_HEIGHT) / 8U)

void lcd_init(void);

/* Text API: x is a character column (0..15), y is a page (0..7). */
void lcd_cmd(uint8_t c);
void lcd_gotoxy(uint8_t x, uint8_t y);
void lcd_puts(const char *s);

/* Transfer an application-owned 128x64 SSD1306 framebuffer. */
void lcd_flush(const uint8_t *buffer);

#endif
