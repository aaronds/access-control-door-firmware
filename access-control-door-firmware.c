/* Access Control Door Firmware */

#include <avr/io.h>
#include <util/delay.h>

#include "state-machine.h"

int main () {
    /* Select 10Mhz */ 
    CPU_CCP = CCP_IOREG_gc;
    CLKCTRL.MCLKCTRLB = CLKCTRL_PDIV_2X_gc | (1 << CLKCTRL_PEN_bp);
    CPU_CCP = CCP_IOREG_gc;


}
