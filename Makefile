CC=avr-gcc
CFLAGS=-I. -Wall -Os -DF_CPU=10000000 -mmcu=attiny404
DEPS = state-machine.h state-machine-attiny404.h gpio-debounced.h led-timerb.h servo-timera.h 
OBJ = state-machine.o state-machine-attiny404.o gpio-debounced.o led-timerb.o servo-timera.o access-control-door-firmware.c

%.o: %.c $(DEPS)
	$(CC) -c -o $@ $< $(CFLAGS)

access-control-door-firmware: $(OBJ)
	$(CC) -o $@ $^ $(CFLAGS)

