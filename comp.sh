#!/bin/sh

avr-gcc -mmcu=atmega32 -DF_CPU=16000000UL -Os -o main.elf main.c lcd_driver.c adc_driver.c
avr-objcopy -O ihex -R .eeprom main.elf main.hex
