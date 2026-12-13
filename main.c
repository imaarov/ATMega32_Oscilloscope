/**
 * @file main.c
 * @author Imaarov
 * @brief ATmega32 16MHz oscilloscope application.
 *
 * Hardware access is provided by adc_driver and lcd_driver.
 * The application owns the sample array and the graphics framebuffer.
 *
 */
#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <avr/interrupt.h>
#include <avr/io.h>
#include <stdint.h>
#include <util/atomic.h>

#include "drivers/graphic_driver.h"
#include "drivers/lcd_driver.h"

#define TIMER0_COMPARE_VALUE 61U

#define TRIGGER_LEVEL     512U
#define TRIGGER_ARM_LEVEL 508U

static volatile uint8_t sample_count    = 0;
static volatile uint8_t trigger_armed   = 0;
static volatile uint8_t capture_started = 0;
static volatile uint8_t capture_ready   = 0;

extern uint8_t framebuffer[LCD_BUFFER_SIZE];
extern volatile uint16_t samples[SAMPLE_COUNT];

/* timer */
static void timer0_init(void)
{
    TCCR0 = 0;
    OCR0  = TIMER0_COMPARE_VALUE;
    TCNT0 = 0;

    TIMSK |= _BV(OCIE0);
    TIFR = _BV(OCF0);
}

static void timer0_start(void)
{
    TCNT0 = 0;
    TIFR  = _BV(OCF0);

    TCCR0 = _BV(WGM01) | _BV(CS01) | _BV(CS00);
}

static void timer0_stop(void) { TCCR0 &= ~(_BV(CS02) | _BV(CS01) | _BV(CS00)); }

/* adc */

static void adc_init(void)
{
    DDRA &= ~_BV(PA0);
    PORTA &= ~_BV(PA0);

    ADMUX = _BV(REFS0);

    ADCSRA = _BV(ADEN) | _BV(ADPS2) | _BV(ADPS1) | _BV(ADPS0);

    ADCSRA |= _BV(ADSC);

    while (ADCSRA & _BV(ADSC))
    {
    }

    (void)ADC;

    ADCSRA = _BV(ADEN) | _BV(ADIE) | _BV(ADIF) | _BV(ADPS2) | _BV(ADPS1) | _BV(ADPS0);
}

/* timer interrupt: start an adc conversion */

ISR(TIMER0_COMP_vect)
{
    if (!(ADCSRA & _BV(ADSC)))
    {
        ADCSRA |= _BV(ADSC);
    }
}

/* adc interrupt: trigger and acquire */

ISR(ADC_vect)
{
    uint16_t value = ADC;

    if (!capture_started)
    {
        if (value <= TRIGGER_ARM_LEVEL)
        {
            trigger_armed = 1;
        }

        if (trigger_armed && value >= TRIGGER_LEVEL)
        {
            samples[0] = value;

            sample_count    = 1;
            capture_started = 1;
            trigger_armed   = 0;
        }

        return;
    }

    samples[sample_count] = value;
    sample_count++;

    if (sample_count >= SAMPLE_COUNT)
    {
        timer0_stop();
        capture_ready = 1;
    }
}

/* acquisition */

static void start_capture(void)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        sample_count    = 0;
        trigger_armed   = 0;
        capture_started = 0;
        capture_ready   = 0;

        timer0_start();
    }
}

/* main */
int main(void)
{
    lcd_init();

    clear_framebuffer();
    lcd_flush(framebuffer);

    timer0_init();
    adc_init();

    sei();

    start_capture();

    while (1)
    {
        if (capture_ready)
        {
            clear_framebuffer();

            // TODO maybe add a grid to this
            draw_waveform();

            // TODO maybe i should make the framebuffer local and dont able to deal with this in
            // application level?
            lcd_flush(framebuffer);

            start_capture();
        }
    }

    return 0;
}
