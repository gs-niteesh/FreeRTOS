#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include "platform.h"

/* mtimecmp is written only by the M-mode shim (address passed from start.S). */
#define configMTIME_BASE_ADDRESS        ( MTIME_ADDR )
#define configMTIMECMP_BASE_ADDRESS     ( MTIMECMP_BASE )

#define configUSE_PREEMPTION            1
/* The taskYIELD test in main_blinky.c needs a tick never to switch between
 * equal-priority tasks. */
#define configUSE_TIME_SLICING          0
#define configUSE_IDLE_HOOK             0
#define configUSE_TICK_HOOK             0
#define configCPU_CLOCK_HZ              ( MTIME_FREQ_HZ )   /* mtime rate, not the core clock. */
#define configTICK_RATE_HZ              ( ( TickType_t ) 1000 )
#define configMAX_PRIORITIES            ( 7 )
#define configMINIMAL_STACK_SIZE        ( ( unsigned short ) 256 )
#define configTOTAL_HEAP_SIZE           ( ( size_t ) 64 * 1024 )
#define configMAX_TASK_NAME_LEN         ( 16 )
#define configUSE_TRACE_FACILITY        0
#define configUSE_16_BIT_TICKS          0
#define configIDLE_SHOULD_YIELD         1
#define configUSE_MUTEXES               1
#define configQUEUE_REGISTRY_SIZE       8
#define configCHECK_FOR_STACK_OVERFLOW  2
#define configUSE_RECURSIVE_MUTEXES     1
#define configUSE_MALLOC_FAILED_HOOK    1
#define configUSE_APPLICATION_TASK_TAG  0
#define configUSE_COUNTING_SEMAPHORES   1
#define configGENERATE_RUN_TIME_STATS   0
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 1

/* Software timer definitions. */
#define configUSE_TIMERS                1
#define configTIMER_TASK_PRIORITY       ( configMAX_PRIORITIES - 1 )
#define configTIMER_QUEUE_LENGTH        6
#define configTIMER_TASK_STACK_DEPTH    ( 256 )

/* RISC-V definitions. */
#define configISR_STACK_SIZE_WORDS      2048

/* MPU (Sv39 MMU) definitions. */
#define configENABLE_MPU                            1
#define configUSE_MPU_WRAPPERS_V1                   0
#define configSYSTEM_CALL_STACK_SIZE                512
#define configPROTECTED_KERNEL_OBJECT_POOL_SIZE     16
/* Kernel root: 6 pages; each unprivileged task: 3 more (root, RAM L1, RAM L0). */
#define configPAGE_TABLE_POOL_SIZE                  16
/* Device memory the kernel side touches, besides mtime. */
#define configKERNEL_DEVICE_REGIONS                 { { NS16550_BASE, 0x100 } }

/* Assert definitions. */
void vAssertCalled( const char * pcFile, unsigned long ulLine );
#define configASSERT( x )    do { if( !( x ) ) vAssertCalled( __FILE__, __LINE__ ); } while( 0 )

#define INCLUDE_vTaskPrioritySet            1
#define INCLUDE_uxTaskPriorityGet           1
#define INCLUDE_vTaskDelete                 1
#define INCLUDE_vTaskSuspend                1
#define INCLUDE_vTaskDelayUntil             1
#define INCLUDE_vTaskDelay                  1
#define INCLUDE_eTaskGetState               1
#define INCLUDE_xTimerPendFunctionCall      1
#define INCLUDE_xTaskAbortDelay             1
#define INCLUDE_xTaskGetCurrentTaskHandle   1
#define INCLUDE_xTaskGetHandle              1
#define INCLUDE_xSemaphoreGetMutexHolder    1

#endif /* FREERTOS_CONFIG_H */
