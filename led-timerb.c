#include <avr/io.h>
#include <util/delay.h>

#include "led-timerb.h"

const uint8_t LED_TIMERB_BREATH_SAMPLES[256] = { 0,12,18,22,25,28,30,33,35,37,39,41,42,44,45,47,48,50,51,52,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,70,71,72,73,73,74,75,75,76,77,77,78,79,79,80,80,81,82,82,83,83,84,84,85,85,86,86,87,87,87,88,88,89,89,90,90,90,91,91,91,92,92,92,93,93,93,94,94,94,94,95,95,95,95,96,96,96,96,97,97,97,97,97,98,98,98,98,98,98,99,99,99,99,99,99,99,99,99,99,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,99,99,99,99,99,99,99,99,99,99,98,98,98,98,98,98,97,97,97,97,97,96,96,96,96,95,95,95,95,94,94,94,94,93,93,93,92,92,92,91,91,91,90,90,90,89,89,88,88,87,87,87,86,86,85,85,84,84,83,83,82,82,81,80,80,79,79,78,77,77,76,75,75,74,73,73,72,71,70,70,69,68,67,66,65,64,63,62,61,60,59,58,57,56,55,54,52,51,50,48,47,45,44,42,41,39,37,35,33,30,28,25,22,18,12 };

void led_timerb_init(led_timerb *led) {
    PORTA.DIR |= _BV(DD5);

    TCB0.CCMP = (0x00FF);  //Compare 0, Top 255

    TCB0.CTRLB |= TCB_CCMPEN_bm;
    TCB0.CTRLB |= TCB_CNTMODE_PWM8_gc; // 8-bit PWM.

    TCB0.CTRLA |= TCB_CLKSEL_CLKDIV2_gc;
    TCB0.CTRLA |= TCB_ENABLE_bm;

    led->time = 0;
    led->sequence = 0;
    state_machine_init(&led->machine, LED_TIMERB_OFF, led, NULL, &led_timerb_timeout, NULL);
}

void led_timerb_set_pwm(enum led_timerb_states state, uint8_t sequence) {
    switch (state) {

        case LED_TIMERB_ON:
            TCB0.CCMPH = LED_TIMERB_MIN + LED_TIMERB_STEPS; 
            break;

        case LED_TIMERB_FLASH_EVEN:
            if (sequence < 128) {
                TCB0.CCMPH = 0;
            } else {
                TCB0.CCMPH = LED_TIMERB_MIN + LED_TIMERB_STEPS; 
            }
            break;

        case LED_TIMERB_FLASH_SHORT:
            if (sequence < LED_FLASH_SHORT_PERIOD) {
                TCB0.CCMPH = 0;
            } else {
                TCB0.CCMPH = LED_TIMERB_MIN + LED_TIMERB_STEPS; 
            }

            break;

        case LED_TIMERB_BREATH:
            TCB0.CCMPH = LED_TIMERB_BREATH_SAMPLES[sequence];   
            break;

        case LED_TIMERB_OFF:
        default:
            TCB0.CCMPH = 0;
            break;
    }
}

void led_timerb_set(led_timerb *led,enum led_timerb_states state) {
    state_machine_set_state_timeout(&led->machine, state, led->time);
    led_timerb_set_pwm(state, led->sequence);
}

void led_timerb_timeout(state_machine *m) {
    led_timerb *led = (led_timerb *) m->data;

    if (led->sequence < 0xff) {
        led->sequence++;
    } else {
        led->sequence = 0;
    }

    led_timerb_set_pwm(m->state, led->sequence);

    state_machine_set_state_timeout(m, m->state, led->time);
}
