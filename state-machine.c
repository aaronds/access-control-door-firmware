#include "state-machine.h"

void state_machine_list_init(state_machine_list *l) {
    l->next = NULL;
    l->machine = NULL;
    l->state_set = NULL;
}

state_machine_list *state_machine_list_add(state_machine_list *start, state_machine_list *add) {
    add->next = NULL;
    if (!start) {
        return add;
    }

    state_machine_list *cur = start;

    while (cur->next) {
        cur = cur->next;
    }

    cur->next = add;

    return start;
}

void state_machine_init(state_machine *m, uint8_t state, void *data, void (*poll_fn)(state_machine *m), void (*timeout_fn)(state_machine *), void (*notify_fn)(state_machine *m, state_machine *from, uint8_t fromState)) {
    m->state = state;
    m->data = data;
    m->poll_function = poll_fn;
    m->timeout_function = timeout_fn;
    m->notify_function = notify_fn;
    m->to_notify = NULL;
}

void state_machine_set_state(state_machine *m, uint8_t state) {
    state_machine_set_state_timeout(m, state, 0);
}

void state_machine_set_state_timeout(state_machine *m, uint8_t state, uint8_t timeout) {
    uint8_t old_state = m->state;
    m->state = state;
    m->remaining = timeout;

    state_machine_list *cur = m->to_notify;

    while (cur) {
        if (cur->machine && cur->machine->notify_function) {
            cur->machine->notify_function(cur->machine, m, old_state);
        }

        cur = cur->next;
    }
}

void state_machine_add_notify(state_machine *from, state_machine_list *to_add) {
    from->to_notify = state_machine_list_add(from->to_notify, to_add); 
}
/*
uint8_t state_machine_in_state(state_machine *m, uint8_t state) {
    return m->state == state;
}
*/

uint8_t state_machine_in_states(state_machine *m, state_machine_state_set *set) {
    uint8_t i = 0;
    for (i = 0; i < set->length;i++) {
        if (m->state == set->states[i]) {
            return 1;
        }
    }

    return 0;
}

uint8_t state_machine_list_all_in_states(state_machine_list *list) {
    if (!list) {
        return 1;
    }

    while (list) {
        if (list->machine && list->state_set) {
            if (!state_machine_in_states(list->machine, list->state_set)) {
                return 0;
            }
        }

        list = list->next;
    }

    return 1;
}

void state_machine_timeout_one(state_machine *m) {
    if (!m->remaining) {
        return;
    }

    m->remaining--;

    if (!m->remaining && m->timeout_function) {
        m->timeout_function(m); 
    }
}
