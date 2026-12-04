/**
 * @file main.c
 * @author Imaarov
 * @brief A super basic Oscilloscope with ATMega32
 *  built with simulIDE in GNU/Linux just for the project of university
 * @version 0.1
 * @date 2026-12-04
 * 
 * @copyright Copyright (c) 2026
 * 
 */
#include <stdint.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <avr/io.h>
#include <util/delay.h>

#include "drivers/lcd_driver.h"

#define VREF 5U
#define SAMPLE_DEPTH 1024

static void adc_init(void)
{
    /* PA0 = ADC0 */
    DDRA &= ~_BV(PA0);
    PORTA &= ~_BV(PA0);

    /* AVCC reference, ADC0 */
    ADMUX = _BV(REFS0);

    /* enable ADC, prescaler = 128 */
    ADCSRA =
        _BV(ADEN) |
        _BV(ADPS2) |
        _BV(ADPS1) |
        _BV(ADPS0);
}

static uint16_t adc_read(void)
{
    /* start*/
    ADCSRA |= _BV(ADSC);

    /* wit until conversion completes */
    while (ADCSRA & _BV(ADSC))
    {
    }

    return ADC;
}

static void display_adc(uint16_t value)
{
    char text[5];

    text[0] = '0' + value / 1000;
    text[1] = '0' + (value / 100) % 10;
    text[2] = '0' + (value / 10) % 10;
    text[3] = '0' + value % 10;
    text[4] = '\0';

    lcd_gotoxy(0, 0);
    lcd_puts(text);
}

int main(void)
{
    lcd_init();

    adc_init();

    while (1)
    {
        uint16_t value = adc_read();

        display_adc(((value * VREF) / SAMPLE_DEPTH));

        _delay_ms(100);
    }
}
