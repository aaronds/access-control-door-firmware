#include "state-machine-attiny404.h"
#include "led-timerb.h"
#include <stdbool.h>

void state_machine_attiny404_poll_rtc_timeout_10ms(state_machine* machines[], size_t count) {

    uint8_t poll_idx;
    uint8_t timeout_idx;

    while (RTC.STATUS > 0) {
        ;
    }

    RTC.CLKSEL = RTC_CLKSEL_INT32K_gc;
    RTC.CTRLA = RTC_PRESCALER_DIV1_gc | RTC_RTCEN_bm;
    RTC.INTCTRL = RTC_OVF_bm;
    RTC.PER = 328; /* Overflow 99.9 times / second*/

    while (RTC.STATUS > 0) {
        ;
    }

    poll_idx = 0;
    timeout_idx = 0;

    while (true) {
        do {
            if (machines[poll_idx]->poll_function) {
                machines[poll_idx]->poll_function(machines[poll_idx]);
            }

            poll_idx = (poll_idx + 1) % count;
        } while((RTC.INTFLAGS & RTC_OVF_bm) == 0);

        RTC.INTFLAGS = RTC_OVF_bm;

        if (timeout_idx < count && machines[timeout_idx]->timeout_function) {
            state_machine_timeout_one(machines[timeout_idx]);
        }

        timeout_idx = (timeout_idx + 1) % 10;
    }
}
