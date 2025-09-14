#include <avr/io.h>
#include <util/delay.h>

#include "led-timerb.h"

const uint8_t LED_TIMERB_BREATH_SAMPLES[256] = {
0,5,7,8,10,11,12,12,13,14,15,15,16,16,17,17,17,18,18,18,19,19,19,19,19,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,19,19,19,19,19,18,18,18,17,17,17,16,16,15,15,14,13,12,12,11,10,8,7,5,0,5,7,8,10,11,12,12,13,14,15,15,16,16,17,17,17,18,18,18,19,19,19,19,19,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,19,19,19,19,19,18,18,18,17,17,17,16,16,15,15,14,13,12,12,11,10,8,7,5,0,5,7,8,10,11,12,12,13,14,15,15,16,16,17,17,17,18,18,18,19,19,19,19,19,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,19,19,19,19,19,18,18,18,17,17,17,16,16,15,15,14,13,12,12,11,10,8,7,5,0,5,7,8,10,11,12,12,13,14,15,15,16,16,17,17,17,18,18,18,19,19,19,19,19,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,19,19,19,19,19,18,18,18,17,17,17,16,16,15,15,14,13,12,12,11,10,8,7,5
};

void led_timerb_init(led_timerb *led) {
    PORTA.DIR |= _BV(DD5);

    TCB0.CCMP = (0x00FF);  //Compare 0, Top 255

    TCB0.CTRLB |= TCB_CCMPEN_bm;
    TCB0.CTRLB |= TCB_CNTMODE_PWM8_gc; // 8-bit PWM.

    TCB0.CTRLA |= TCB_CLKSEL_CLKDIV2_gc;
    TCB0.CTRLA |= TCB_ENABLE_bm;

    led->time = 1;
    led->sequence = 0;
    state_machine_init(&led->machine, LED_TIMERB_OFF, led, NULL, &led_timerb_timeout, NULL);
}

void led_timerb_set_pwm(enum led_timerb_states state, uint8_t sequence) {
    switch (state) {

        case LED_TIMERB_ON:
            TCB0.CCMPH = LED_TIMERB_MIN + LED_TIMERB_STEPS; 
            break;

        case LED_TIMERB_FLASH_EVEN:
            uint8_t flash_seq = sequence / 5;
            TCB0.CCMPH = flash_seq % 2 ? 0 : LED_TIMERB_MIN + LED_TIMERB_STEPS; 
            break;

        case LED_TIMERB_FLASH_SHORT:
            TCB0.CCMPH = sequence % 10 == 0 ? LED_TIMERB_MIN + LED_TIMERB_STEPS : 0; 
            /*
            if (sequence < LED_FLASH_SHORT_PERIOD) {
                TCB0.CCMPH = 0;
            } else {
                TCB0.CCMPH = LED_TIMERB_MIN + LED_TIMERB_STEPS; 
            }
            */

            break;

        case LED_TIMERB_BREATH:
            TCB0.CCMPH = LED_TIMERB_BREATH_SAMPLES[sequence];   
            break;
        
        case LED_TIMERB_DIM:
            TCB0.CCMPH = LED_TIMERB_DIM;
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
