#ifndef HW_H
#define HW_H

#include <stdbool.h>
#include <stdint.h>

/* Bring up the hardware. Call once, first thing in main. */
void hw_init(void);

/* On-board LED (Teensy 4.1 pin 13). */
void hw_led_set(bool on);
void hw_led_toggle(void);

/* Milliseconds since hw_init(). Wraps after ~49.7 days. */
uint32_t hw_millis(void);

/* Busy-wait for at least ms milliseconds. */
void hw_delay_ms(uint32_t ms);

/* Put the hardware in a safe state and halt. Never returns. */
_Noreturn void hw_panic(void);

#endif /* HW_H */
