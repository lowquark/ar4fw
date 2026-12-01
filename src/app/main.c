#include "hal.h"

int main() {
    hal_init();

    while(1) {
        hal_delay_ms(500);
        hal_led_toggle();
    }
}
