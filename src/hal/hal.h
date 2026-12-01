#ifndef HAL_H
#define HAL_H

#include <stdbool.h>
#include <stdint.h>

/* Bring up the hardware hal manages. Call once, first thing in main. */
void hal_init(void);

/* On-board LED (Teensy 4.1 pin 13). */
void hal_led_set(bool on);
void hal_led_toggle(void);

/* Milliseconds since hal_init(). Wraps after ~49.7 days. */
uint32_t hal_millis(void);

/* Busy-wait for at least ms milliseconds. */
void hal_delay_ms(uint32_t ms);

/* Put the hardware in a safe state and halt. Never returns. */
_Noreturn void hal_panic(void);

#endif /* HAL_H */
