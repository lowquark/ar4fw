#include "hw/hw.h"
#include "hw/led.h"
#include "hw/stepper.h"

int main() {
    hw_init();

    while(1) {
        hw_delay_ms(250);

        hw_led_toggle();

        static int scale = 1;
        scale = scale == 1 ? -1 : 1;

        hw_stepper_set_rate(0, scale * 33333);
        hw_stepper_set_rate(1, scale * 25000);
        hw_stepper_set_rate(2, scale * 20000);
        hw_stepper_set_rate(3, scale * 16666);
        hw_stepper_set_rate(4, scale * 14285);
        hw_stepper_set_rate(5, scale * 12500);

        // hw_send_message();
    }
}
