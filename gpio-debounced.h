#include "state-machine.h"
#include <stdbool.h>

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
    volatile register8_t *port_in;
    uint8_t pin_mask;
    uint8_t sample_count;
    bool invert;
    state_machine machine;
} gpio_debounced;


void gpio_debounced_init(gpio_debounced *gpiod, volatile register8_t  *port_i, uint8_t pin_m);
void gpio_debounced_poll(state_machine *m);
void gpio_debounced_timeout(state_machine *m);
uint8_t gpio_debounced_value(gpio_debounced *gpd); 
