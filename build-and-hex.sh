#!/bin/bash
make
avr-objcopy -j .text -j .data -O ihex access-control-door-firmware access-control-door-firmware.hex
