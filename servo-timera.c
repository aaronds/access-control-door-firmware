#include <avr/io.h>
#include <util/delay.h>

#include "servo-timera.h"


void servo_timera_init(servo_timera *servo) {
    PORTB.DIR |= _BV(DD3);

    servo->step = 0;
    servo->time = 0;

    /* TCA0 Single Slope PWM */

    PORTMUX.CTRLC = PORTMUX_TCA00_bm;

    TCA0.SINGLE.CTRLB = TCA_SINGLE_CMP0EN_bm | TCA_SINGLE_WGMODE_SINGLESLOPE_gc;
    TCA0.SINGLE.EVCTRL &= ~(TCA_SINGLE_CNTEI_bm);

    TCA0.SINGLE.CTRLA = TCA_SINGLE_CLKSEL_DIV8_gc;
    TCA0.SINGLE.PERBUF = SERVO_TIMERA_PERIOD_COUNT; // 50ms period.

    state_machine_init(&servo->machine, SERVO_TIMERA_STOP, servo, NULL, &servo_timera_timeout, NULL);
}

void servo_timera_set_position(servo_timera *servo, uint8_t degrees) {
    if (degrees > 180) {
        degrees = 180;
    }

    servo->degrees = degrees;

    TCA0.SINGLE.CMP0BUF = SERVO_TIMERA_CMP_MIN + (SERVO_TIMERA_CMP_PER_DEG * degrees);

    if (servo->machine.state == SERVO_TIMERA_STOP) {
        TCA0.SINGLE.CTRLA |= TCA_SINGLE_ENABLE_bm;
    }

    state_machine_set_state_timeout(&servo->machine, SERVO_TIMERA_UPDATING, SERVO_UPDATE_TIME);
}

void servo_timera_timeout(state_machine *m) {
    servo_timera *servo = (servo_timera *) m->data;

    if (m->state == SERVO_TIMERA_UPDATING) {
        servo->ready_timeout = SERVO_READY_TIMEOUTS;
        state_machine_set_state(m, SERVO_TIMERA_DONE); 
        state_machine_set_state_timeout(m, SERVO_TIMERA_READY, SERVO_READY_TIME); 
    }

    if (m->state == SERVO_TIMERA_READY) {
        if (servo->ready_timeout) {
            servo->ready_timeout--;
            state_machine_set_state_timeout(m, SERVO_TIMERA_READY, SERVO_READY_TIME); 
        } else {
            servo_timera_stop(servo);            
        }
    }
}

void servo_timera_stop(servo_timera *servo) {
    TCA0.SINGLE.CTRLA &= ~(TCA_SINGLE_ENABLE_bm);
    TCA0.SINGLE.CMP0BUF = 0;
    state_machine_set_state(&servo->machine, SERVO_TIMERA_STOP);
}
