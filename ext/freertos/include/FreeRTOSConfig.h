#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include <assert.h>
#include <stdint.h>

extern uint32_t SystemCoreClock;

#define configCPU_CLOCK_HZ              SystemCoreClock
#define configTICK_RATE_HZ              1000
#define configUSE_PREEMPTION            1
#define configMAX_PRIORITIES            5
#define configMINIMAL_STACK_SIZE        256          // words
#define configTOTAL_HEAP_SIZE           (32 * 1024)  // bytes
#define configTICK_TYPE_WIDTH_IN_BITS   TICK_TYPE_WIDTH_32_BITS
#define configUSE_IDLE_HOOK             0
#define configUSE_TICK_HOOK             0
#define configUSE_TASK_NOTIFICATIONS    1
#define configCHECK_FOR_STACK_OVERFLOW  2
#define INCLUDE_vTaskDelay              1
#define INCLUDE_vTaskDelayUntil         1

#define configPRIO_BITS                 4
#define configKERNEL_INTERRUPT_PRIORITY       (15 << (8 - configPRIO_BITS))
#define configMAX_SYSCALL_INTERRUPT_PRIORITY  (5  << (8 - configPRIO_BITS))

// Calls the handler directly because assert() compiles to nothing in Release
#define configASSERT(x) \
    ((x) ? (void)0 : __assert_func(__FILE__, __LINE__, __func__, #x))

#define vPortSVCHandler      SVC_Handler
#define xPortPendSVHandler   PendSV_Handler
#define xPortSysTickHandler  SysTick_Handler

#endif
