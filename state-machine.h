#include <avr/io.h>
#include <util/delay.h>
#include <inttypes.h>
#include <string.h>

#ifndef __STATE_MACHINE
#define __STATE_MACHINE

typedef struct state_machine state_machine;
typedef struct state_machine_list state_machine_list;
typedef struct state_machine_state_set state_machine_state_set;

struct state_machine_list {
    state_machine_list *next;
    state_machine *machine;
    state_machine_state_set *state_set;
};

void state_machine_list_init(state_machine_list *l);
state_machine_list *state_machine_list_add(state_machine_list *start, state_machine_list *add);

struct state_machine {
    uint8_t state;
    uint8_t remaining;
    void *data;
    state_machine_list *to_notify;
    void (*poll_function)(state_machine *m);
    void (*timeout_function)(state_machine *m);
    void (*notify_function)(state_machine *m, state_machine *from, uint8_t fromState);
};

struct state_machine_state_set {
    uint8_t *states;
    uint8_t length;
};

void state_machine_init(state_machine *m, uint8_t state, void *data, void (*poll_fn)(state_machine *m), void (*timeout_fn)(state_machine *m), void (*notify_function)(state_machine *m, state_machine *from, uint8_t fromState));

void state_machine_set_state(state_machine *m, uint8_t state);
void state_machine_set_state_timeout(state_machine *m, uint8_t state, uint8_t timeout);

void state_machine_add_notify(state_machine *from, state_machine_list *to_add);

//void state_machine_poll(state_machine_list *l, uint16_t prevTime, uint16_t currentTime);
void state_machine_timeout_one(state_machine *m);

uint8_t state_machine_in_state(state_machine *machine, uint8_t state);
uint8_t state_machine_in_states(state_machine *machine, state_machine_state_set *set);
uint8_t state_machine_list_all_in_states(state_machine_list *list); 

#endif
