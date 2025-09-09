#include "state-machine.h"

enum gpio_debounced_states {
    GPIO_DEBOUNCED_STOP,
    GPIO_DEBOUNCED_VALID,
    GPIO_DEBOUNCED_BOUNCE,
    GPIO_DEBOUNCED_UPDATE
};

typedef struct gpio_debounced {
    uint8_t value;
    uint8_t samples;
    uint8_t time;
    uint8_t *port_in;
    uint8_t pin_mask;
    uint8_t sample_count;
    state_machine machine;
} gpio_debounced;


void gpio_debounced_init(gpio_debounced *gpiod, uint8_t *port_i, uint8_t pin_m, uint8_t samples, uint8_t time);
void gpio_debounced_poll(state_machine *m);
void gpio_debounced_timeout(state_machine *m);
