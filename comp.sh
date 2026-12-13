#!/bin/sh

avr-gcc -mmcu=atmega32 -DF_CPU=16000000UL -Os -o main.elf main.c drivers/lcd_driver.c drivers/adc_driver.c drivers/graphic_driver.c
avr-objcopy -O ihex -R .eeprom main.elf main.hex
