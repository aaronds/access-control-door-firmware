#include "gpio-debounced.h"

void gpio_debounced_init(gpio_debounced *gpiod, volatile register8_t  *port_i, uint8_t pin_m) {
    gpiod->port_in = port_i;
    gpiod->pin_mask = pin_m;
    gpiod->sample_count = 0;

    state_machine_init(&gpiod->machine, GPIO_DEBOUNCED_VALID, gpiod, &gpio_debounced_poll, &gpio_debounced_timeout, NULL);
}

void gpio_debounced_poll(state_machine *m) {
    uint8_t value;
    gpio_debounced *gpd = (gpio_debounced *)m->data;

    if (m->state == GPIO_DEBOUNCED_STOP || m->state == GPIO_DEBOUNCED_VALID) {
        value = gpio_debounced_value(gpd);

        if (value != gpd->value) {
            if (gpd->samples) {
                gpd->sample_count = 0;
                state_machine_set_state_timeout(m, GPIO_DEBOUNCED_BOUNCE, gpd->time);
            } else {
                gpd->value = value;
                state_machine_set_state(m, GPIO_DEBOUNCED_UPDATE);
                state_machine_set_state(m, GPIO_DEBOUNCED_VALID);
            }
        }
    }
}

void gpio_debounced_timeout(state_machine *m) {
    uint8_t value;
    gpio_debounced *gpd = (gpio_debounced *)m->data;

    if (m->state == GPIO_DEBOUNCED_BOUNCE) {
        value = gpio_debounced_value(gpd);

        //TODO: Bouncing between values.
        if (value == gpd->value) {
            gpd->sample_count = 0;
            state_machine_set_state(m, GPIO_DEBOUNCED_VALID);
        } else {
            gpd->sample_count++;
            if (gpd->sample_count >= gpd->samples) {
                gpd->value = value;
                state_machine_set_state(m, GPIO_DEBOUNCED_UPDATE);
                state_machine_set_state(m, GPIO_DEBOUNCED_VALID);
            } else {
                state_machine_set_state_timeout(m, GPIO_DEBOUNCED_BOUNCE, gpd->time);
            }
        }
    }
}

uint8_t gpio_debounced_value(gpio_debounced *gpd) {
    uint8_t value = (*gpd->port_in & gpd->pin_mask);

    value = value ? true : false;

    if (gpd->invert) {
        value = !value;
    }

    return value;
}
