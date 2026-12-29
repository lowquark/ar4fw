#include "hw/hw.h"
#include "hw/led.h"
#include "hw/stepper.h"

#include <math.h>

int main() {
    hw_init();

    float t = 0.0f;

    while(1) {
        hw_delay_ms(25);

        t += 0.025f;

        hw_led_toggle();

        static int scale = 1;
        scale = scale == 1 ? -100 : 1;

        static int rates[HW_STEPPER_COUNT];
        rates[0] = scale * 333;
        rates[1] = scale * 250;
        rates[2] = scale * 200;
        rates[3] = scale * 166;
        rates[4] = scale * 142;
        rates[5] = lroundf(1e3f * sinf(t));

        hw_stepper_set_rates(rates);

        // hw_send_message();
    }
}
