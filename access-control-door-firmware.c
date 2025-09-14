/* Access Control Door Firmware */

#include <avr/io.h>
#include <util/delay.h>
#include <stdbool.h>

#include "state-machine.h"
#include "state-machine-attiny404.h"
#include "gpio-debounced.h"
#include "servo-timera.h"
#include "led-timerb.h"

gpio_debounced sensor_door; // true if door is closed.
gpio_debounced sensor_device; // true if device is in box
gpio_debounced sensor_button; // true if pressed
gpio_debounced signal_lock; // true when access control EPS32 locks device.

servo_timera servo_lock;
led_timerb led_status;

enum main_states {
    MAIN_STATE_STOP,
    MAIN_STATE_READY,
    MAIN_STATE_WAITING,
    MAIN_STATE_UPDATING,
    MAIN_STATE_COMPLETE
};

#define SERVO_POSITION_LOCKED 150
#define SERVO_POSITION_UNLOCKED 30

void main_button_out(bool val);
void main_door_lock(state_machine *);
void main_door_unlock(state_machine *); 
bool signal_lock_lock();
bool sensor_door_closed();
bool sensor_device_present();
void led_notify(state_machine *main, state_machine *from, uint8_t from_state);
void led_status_lock(); 
void led_status_unlock();


void main_notify(state_machine *main, state_machine *from, uint8_t from_state) {
    /* Signal Pin */
    
    if (from == &signal_lock.machine && from->state == GPIO_DEBOUNCED_UPDATE) {
        if (signal_lock_lock()) {
            if (sensor_door_closed() && sensor_device_present()) {
                main_door_lock(main);
            } else {
                state_machine_set_state(main, MAIN_STATE_WAITING);
            }
        } else { /* Signal is to unlock */
            main_door_unlock(main);
        }
    }

    /* Door or Device Pins */

    if ((from == &sensor_door.machine || from == &sensor_device.machine) && from->state == GPIO_DEBOUNCED_UPDATE) {
        if (main->state == MAIN_STATE_WAITING) {
            if (signal_lock_lock() && sensor_door_closed() && sensor_device_present()) {
                main_door_lock(main);
            }
        }
    }

    /* Button */

    if (from == &sensor_button.machine && from->state == GPIO_DEBOUNCED_UPDATE) {

        if (main->state == MAIN_STATE_UPDATING) {
            /* If in the process of locking, send the relase signal*/
            if (signal_lock_lock() && sensor_door_closed() && sensor_device_present()) {
                main_button_out(sensor_button.value);
            }
        } else {
            /* While locked, pass though button presses for enrole etc.*/
            if (signal_lock_lock()) {
                main_button_out(sensor_button.value);  
            } else { /* Unlocked, validate lockable state. */
                if (sensor_door_closed() && sensor_device_present()) {
                    main_button_out(sensor_button.value);
                } else {
                    main_button_out(false);
                }
            }
        }
    }

    /* Servo */ 

    if (from == &servo_lock.machine && from->state == SERVO_TIMERA_DONE) {
        state_machine_set_state(main, MAIN_STATE_COMPLETE);
        state_machine_set_state(main, MAIN_STATE_READY);
    }

    /* Update Status LED */

    led_notify(main, from, from_state);
}

void led_notify(state_machine *main, state_machine *from, uint8_t from_state) {
    if (main->state == MAIN_STATE_UPDATING) {
        led_timerb_set(&led_status, LED_TIMERB_OFF); 
        return;
    }

    if (main->state == MAIN_STATE_WAITING) {
        led_status_unlock();
    }

    if (signal_lock_lock()) {
        led_status_lock();
    } else {
        led_status_unlock();
    }
}

void led_status_lock() {
    if (led_status.machine.state != LED_TIMERB_OFF) { 
        led_timerb_set(&led_status, LED_TIMERB_OFF); 
    }
}

void led_status_unlock() {
    uint8_t current = led_status.machine.state;

    if (!sensor_door_closed()) {
        if (current != LED_TIMERB_FLASH_EVEN) {
            led_timerb_set(&led_status, LED_TIMERB_FLASH_EVEN);  
        }

        return;
    }

    if (!sensor_device_present()) {
        if (current != LED_TIMERB_BREATH) {
            led_timerb_set(&led_status, LED_TIMERB_DIM);
        }

        return;
    }

    if (current != LED_TIMERB_ON) {
        return led_timerb_set(&led_status, LED_TIMERB_ON);
    }
}

void main_door_lock(state_machine *main) {
    servo_timera_set_position(&servo_lock, SERVO_POSITION_LOCKED); 
    state_machine_set_state(main, MAIN_STATE_UPDATING);
}

void main_door_unlock(state_machine *main) {
    main_button_out(false);
    servo_timera_set_position(&servo_lock, SERVO_POSITION_UNLOCKED); 
    state_machine_set_state(main, MAIN_STATE_UPDATING);
}

void main_button_out(bool val) {
    if (val) {
        PORTA.OUT |= PIN4_bm;
    } else {
        PORTA.OUT &= ~(PIN4_bm);
    }
}

bool signal_lock_lock() {
    return signal_lock.value ? true : false;
}


bool sensor_door_closed() {
    return sensor_door.value ? true : false;
}

bool sensor_device_present() {
    return sensor_device.value ? true : false;
}


int main () {
    /* Select 10Mhz */ 
    CPU_CCP = CCP_IOREG_gc;
    CLKCTRL.MCLKCTRLB = CLKCTRL_PDIV_2X_gc | (1 << CLKCTRL_PEN_bp);
    CPU_CCP = CCP_IOREG_gc;

    led_timerb_init(&led_status);

    /* Button Out Port A Pin 4*/
    PORTA.DIR |= PIN4_bm;
    PORTA.OUT &= ~(PIN4_bm);

    /* Door Sensor Port A Pin 6 + Pull-Up*/
    PORTA.DIR &= ~(PIN6_bm);
    PORTA.PIN6CTRL |= PORT_PULLUPEN_bm;

    gpio_debounced_init(&sensor_door, &PORTA.IN, PIN6_bm);
    sensor_door.invert = true;
    sensor_door.time = 1;
    sensor_door.samples = 3;
    sensor_door.value = gpio_debounced_value(&sensor_door);
    
    /* Device Sensor Port A Pin 2 + Pull-Up*/
    PORTA.DIR &= ~(PIN2_bm);
    PORTA.PIN2CTRL |= PORT_PULLUPEN_bm;

    gpio_debounced_init(&sensor_device, &PORTA.IN, PIN2_bm);
    sensor_device.invert = true;
    sensor_device.time = 1;
    sensor_device.samples = 3;
    sensor_device.value = gpio_debounced_value(&sensor_device);

    /* Button Sensor Port A Pin 7 + Pull-Up*/
    PORTA.DIR &= ~(PIN7_bm);
    PORTA.PIN7CTRL |= PORT_PULLUPEN_bm;

    gpio_debounced_init(&sensor_button, &PORTA.IN, PIN7_bm);
    sensor_button.invert = true;
    sensor_button.time = 1;
    sensor_button.samples = 3;
    sensor_button.value = gpio_debounced_value(&sensor_button);

    /* Lock Signal Port A Pin 1 + Pull-Up*/
    PORTA.DIR &= ~(PIN1_bm);
    PORTA.PIN1CTRL |= PORT_PULLUPEN_bm;

    gpio_debounced_init(&signal_lock, &PORTA.IN, PIN1_bm);
    signal_lock.invert = false;
    signal_lock.time = 1;
    signal_lock.samples = 3;
    signal_lock.value = true; //If not locked then do unlock.

    state_machine main_door;
    state_machine_init(&main_door, MAIN_STATE_STOP, NULL, NULL, NULL, &main_notify);

    state_machine_list main_notify_sensor_door = {NULL, &main_door, NULL};
    state_machine_add_notify(&sensor_door.machine, &main_notify_sensor_door);

    state_machine_list main_notify_sensor_device = {NULL, &main_door, NULL};
    state_machine_add_notify(&sensor_device.machine, &main_notify_sensor_device);

    state_machine_list main_notify_sensor_button = {NULL, &main_door, NULL};
    state_machine_add_notify(&sensor_button.machine, &main_notify_sensor_button);

    state_machine_list main_notify_signal_lock = {NULL, &main_door, NULL};
    state_machine_add_notify(&signal_lock.machine, &main_notify_signal_lock);


    servo_timera_init(&servo_lock);
    
    state_machine_list main_notify_servo_lock = {NULL, &main_door, NULL};
    state_machine_add_notify(&servo_lock.machine, &main_notify_servo_lock);

    state_machine* to_poll[] = {
        &main_door,
        &led_status.machine,
        &sensor_door.machine,
        &sensor_device.machine,
        &sensor_button.machine,
        &signal_lock.machine,
        &servo_lock.machine
    };

    state_machine_attiny404_poll_rtc_timeout_10ms(to_poll, 7);
}
