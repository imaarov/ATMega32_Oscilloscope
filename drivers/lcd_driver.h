#ifndef LCD_DRIVER_H
#define LCD_DRIVER_H

#include <stdint.h>

void lcd_init(void);
void lcd_cmd(uint8_t c);
void lcd_gotoxy(uint8_t x, uint8_t y);
void lcd_puts(const char *s);

#endif

