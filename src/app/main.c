#include "hw/hw.h"
#include "hw/led.h"
#include "hw/stepper.h"

int main() {
    hw_init();

    while(1) {
        hw_delay_ms(250);

        hw_led_toggle();

        static int sign = 1;
        sign = sign == 1 ? -1 : 1;

        hw_stepper_set_rate(0, sign * 33333);
        hw_stepper_set_rate(1, sign * 25000);
        hw_stepper_set_rate(2, sign * 20000);
        hw_stepper_set_rate(3, sign * 16667);
        hw_stepper_set_rate(4, sign * 14286);
        hw_stepper_set_rate(5, sign * 12500);

        // hw_send_message();
    }
}
