/**
 * @file adc_driver.c
 * @author Imaarov
 * @brief ATmega32 ADC driver.
 */

#include "adc_driver.h"

#include <avr/io.h>


void adc_init(void)
{
    /* PA0 / ADC0 */
    DDRA &= ~_BV(PA0);
    PORTA &= ~_BV(PA0);

    /* AVCC reference, ADC0 */
    ADMUX = _BV(REFS0);

    /* Timer0 Compare Match: ADTS = 011 */
    SFIOR =
    (SFIOR & ~(
        _BV(ADTS2) |
        _BV(ADTS1) |
        _BV(ADTS0)
    )) |
    _BV(ADTS1) |
    _BV(ADTS0);

    /* Enable ADC, auto-trigger, interrupt, prescaler 128 */
    ADCSRA =
    _BV(ADEN)  |
    _BV(ADATE) |
    _BV(ADIE)  |
    _BV(ADPS2) |
    _BV(ADPS1) |
    _BV(ADPS0);

    /* Start the initial conversion */
    ADCSRA |= _BV(ADSC);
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
