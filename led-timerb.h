#include "state-machine.h"

enum led_timerb_states {
    LED_TIMERB_OFF,
    LED_TIMERB_ON,
    LED_TIMERB_FLASH_EVEN,
    LED_TIMERB_FLASH_SHORT,
    LED_TIMERB_BREATH,
    LED_TIMERB_DIM
};

typedef struct led_timerb {
    uint8_t time; //Time between steps (flash, breath etc)
    uint8_t sequence;
    state_machine machine;
} led_timerb;


void led_timerb_init(led_timerb *timerb);
void led_timerb_set(led_timerb *led,enum led_timerb_states state);
void led_timerb_timeout(state_machine *m);

#define LED_TIMERB_MIN 1
#define LED_TIMERB_STEPS 40
#define LED_TIMERB_DIM 5

#define LED_FLASH_SHORT_PERIOD 20
