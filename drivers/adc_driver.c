/**
 * @file adc_driver.c
 * @author Imaarov
 * @brief setup the ADC and make it ready to use and start for taking samples of voltage and give it to us
 * @version 0.1
 * @date 2026-12-04
 * 
 * @copyright Copyright (c) 2026
 * 
 */
#include "adc_driver.h"

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>

void adc_init(void)
{
    /* PA0 / ADC0 as input, pull-up disabled */
    DDRA  &= ~_BV(PA0);
    PORTA &= ~_BV(PA0);

    /* AVCC reference, ADC0, right-adjusted result */
    ADMUX = _BV(REFS0);

    /* ADTS = 000: Free-running mode */
    SFIOR &= ~(
        _BV(ADTS2) |
        _BV(ADTS1) |
        _BV(ADTS0)
    );

    /*
     * enable ADC
     * enable auto triggering
     * enable ADC interrupt
     * prescaler = 128
     *
     * ADC clock = 16MHz / 128 = 125kHz
     */
    ADCSRA =
        _BV(ADEN)  |
        _BV(ADATE) |
        _BV(ADIE)  |
        _BV(ADPS2) |
        _BV(ADPS1) |
        _BV(ADPS0);

    /* start the first conversion */
    ADCSRA |= _BV(ADSC);
}
