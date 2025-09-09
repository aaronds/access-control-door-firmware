#include "state-machine.h"

enum servo_timera_states {
    SERVO_TIMERA_STOP,
    SERVO_TIMERA_READY,
    SERVO_TIMERA_UPDATING,
    SERVO_TIMERA_DONE
};

typedef struct servo_timera {
    uint8_t step;
    uint8_t time;
    uint8_t degrees;
    uint16_t ready_timeout;
    state_machine machine;
} servo_timera;

#define SERVO_TIMERA_PERIOD_COUNT 25000
#define SERVO_TIMERA_CMP_MIN 1000
#define SERVO_TIMERA_CMP_MAX 2000

#define SERVO_UPDATE_TIME 100
#define SERVO_READY_TIME 255
#define SERVO_READY_TIMEOUTS 5
#define SERVO_TIMERA_CMP_PER_DEG 5



void servo_timera_init(servo_timera *servo);
void servo_timera_timeout(state_machine *m);
void servo_timera_set_position(servo_timera *servo, uint8_t degrees);
void servo_timera_stop(servo_timera *servo);

