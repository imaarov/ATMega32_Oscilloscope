/**
 * @file adc_driver.c
 * @author Imaarov
 * @brief ATmega32 ADC driver.
 */

#include "adc_driver.h"

#include <avr/io.h>

void adc_init(void)
{
    /* PA0 / ADC0 as input, pull-up disabled */
    DDRA &= ~_BV(PA0);
    PORTA &= ~_BV(PA0);

    /* AVCC reference, ADC0, right-adjusted result */
    ADMUX = _BV(REFS0);

    /*
     * Enable ADC.
     * Prescaler = 128.
     *
     * ADC clock = 16MHz / 128 = 125kHz.
     */
    ADCSRA =
    _BV(ADEN)  |
    _BV(ADPS2) |
    _BV(ADPS1) |
    _BV(ADPS0);
}

uint16_t adc_read(void)
{
    /* Start conversion */
    ADCSRA |= _BV(ADSC);

    /* Wait until conversion completes */
    while (ADCSRA & _BV(ADSC))
    {
    }

    /* Return 10-bit ADC result */
    return ADC;
}
