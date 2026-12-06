/*
 * Privileged (S-mode) tasks:
 *  - Rx/Tx: queue pair, exercising the tick and kernel yields (SSIP).  Rx
 *    also reports the U-mode task's counters.
 *  - YieldA/YieldB: check that taskYIELD() (ecall -> shim -> SSIP) switches:
 *    A clears a flag and yields, B sets it.  Requires configUSE_TIME_SLICING 0.
 *
 * Unprivileged (U-mode) tasks, which cannot call kernel APIs yet:
 *  - User: counts and calls taskYIELD() (a U-mode ecall).  Its counters live
 *    in its only region, xUserData.  It shares priority 0 with the idle task,
 *    which also yields (configIDLE_SHOULD_YIELD), so the two alternate.
 *  - Bad: created only for make TEST=3..6.  Breaks a rule once; the port
 *    deletes it and the rest of the system carries on.
 *
 * make TEST=n:
 *   1: S-mode load from unmapped memory -> load page fault, system halts
 *   2: S-mode store to kernel code       -> store page fault, system halts
 *   3: Bad reads kernel data              -> load page fault, Bad deleted
 *   4: Bad writes its read-only region    -> store page fault, Bad deleted
 *   5: Bad calls a kernel API directly    -> instruction page fault, Bad deleted
 *   6: Bad reads User's stack             -> load page fault, Bad deleted
 */

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "console.h"

#define mainQUEUE_RECEIVE_TASK_PRIORITY    ( tskIDLE_PRIORITY + 2 )
#define mainQUEUE_SEND_TASK_PRIORITY       ( tskIDLE_PRIORITY + 1 )
#define mainYIELD_TEST_PRIORITY            ( tskIDLE_PRIORITY + 3 )
#define mainQUEUE_SEND_FREQUENCY_MS        pdMS_TO_TICKS( 1000 )
#define mainQUEUE_LENGTH                   ( 1 )
#define mainYIELD_TEST_ITERATIONS          ( 1000 )

/* Unprivileged stacks and regions are whole, aligned pages. */
#define mainPAGE_SIZE                      ( 4096 )
#define mainUSER_TASK_STACK_WORDS          ( mainPAGE_SIZE / sizeof( StackType_t ) )

#ifndef mainTEST
    #define mainTEST    0
#endif

typedef union
{
    struct
    {
        volatile uint64_t ullCount;
        volatile uint64_t ullYields;
    } x;
    uint8_t ucPage[ mainPAGE_SIZE ];
} UserPage_t;

extern char __kernel_data_end__[];

static QueueHandle_t xQueue = NULL;

static volatile uint32_t ulYieldFlag = 0;
static volatile BaseType_t xYieldTestDone = pdFALSE;

static UserPage_t xUserData __attribute__( ( aligned( mainPAGE_SIZE ) ) );
static StackType_t xUserTaskStack[ mainUSER_TASK_STACK_WORDS ] __attribute__( ( aligned( mainPAGE_SIZE ) ) );

#if ( mainTEST >= 3 )
    static UserPage_t xBadReadOnly __attribute__( ( aligned( mainPAGE_SIZE ) ) );
    static StackType_t xBadTaskStack[ mainUSER_TASK_STACK_WORDS ] __attribute__( ( aligned( mainPAGE_SIZE ) ) );
#endif

/*-----------------------------------------------------------*/

static void prvQueueSendTask( void * pvParameters )
{
    TickType_t xNextWakeTime;
    const uint32_t ulValueToSend = 100UL;

    ( void ) pvParameters;

    #if ( mainTEST == 1 )
        ( void ) *( volatile uint32_t * ) __kernel_data_end__;
    #elif ( mainTEST == 2 )
        *( volatile uint32_t * ) prvQueueSendTask = 0;
    #endif

    xNextWakeTime = xTaskGetTickCount();

    for( ; ; )
    {
        vTaskDelayUntil( &xNextWakeTime, mainQUEUE_SEND_FREQUENCY_MS );
        xQueueSend( xQueue, &ulValueToSend, 0U );
    }
}
/*-----------------------------------------------------------*/

static void prvQueueReceiveTask( void * pvParameters )
{
    uint32_t ulReceivedValue;
    uint32_t ulCount = 0;

    ( void ) pvParameters;

    for( ; ; )
    {
        xQueueReceive( xQueue, &ulReceivedValue, portMAX_DELAY );

        taskENTER_CRITICAL();
        {
            vConsoleWrite( ( ulReceivedValue == 100UL ) ? "Blink " : "Unexpected value " );
            vConsoleWriteDec( ++ulCount );
            vConsoleWrite( ", tick = " );
            vConsoleWriteDec( xTaskGetTickCount() );
            vConsoleWrite( ", User: count = " );
            vConsoleWriteDec( xUserData.x.ullCount );
            vConsoleWrite( ", yields = " );
            vConsoleWriteDec( xUserData.x.ullYields );
            vConsoleWrite( "\n" );
        }
        taskEXIT_CRITICAL();
    }
}
/*-----------------------------------------------------------*/

static void prvYieldTaskA( void * pvParameters )
{
    uint32_t ulPass = 0, i;

    ( void ) pvParameters;

    for( i = 0; i < mainYIELD_TEST_ITERATIONS; i++ )
    {
        ulYieldFlag = 0;
        taskYIELD();

        if( ulYieldFlag == 1 )
        {
            ulPass++;
        }
    }

    xYieldTestDone = pdTRUE;

    taskENTER_CRITICAL();
    {
        vConsoleWrite( "taskYIELD test: " );
        vConsoleWriteDec( ulPass );
        vConsoleWrite( "/" );
        vConsoleWriteDec( mainYIELD_TEST_ITERATIONS );
        vConsoleWrite( ( ulPass == mainYIELD_TEST_ITERATIONS ) ? " switches, PASS\n" : " switches, FAIL\n" );
    }
    taskEXIT_CRITICAL();

    vTaskDelete( NULL );
}
/*-----------------------------------------------------------*/

static void prvYieldTaskB( void * pvParameters )
{
    ( void ) pvParameters;

    while( xYieldTestDone == pdFALSE )
    {
        ulYieldFlag = 1;
        taskYIELD();
    }

    vTaskDelete( NULL );
}
/*-----------------------------------------------------------*/

static void prvUserTask( void * pvParameters )
{
    ( void ) pvParameters;

    for( ; ; )
    {
        xUserData.x.ullCount++;

        if( ( xUserData.x.ullCount & 0xFFFF ) == 0 )
        {
            xUserData.x.ullYields++;
            taskYIELD();
        }
    }
}
/*-----------------------------------------------------------*/

#if ( mainTEST >= 3 )

    static void prvBadTask( void * pvParameters )
    {
        ( void ) pvParameters;

        #if ( mainTEST == 3 )
            ( void ) *( volatile QueueHandle_t * ) &xQueue;
        #elif ( mainTEST == 4 )
            xBadReadOnly.x.ullCount = 1;
        #elif ( mainTEST == 5 )
            vTaskDelay( 1 );
        #elif ( mainTEST == 6 )
            ( void ) *( volatile StackType_t * ) xUserTaskStack;
        #endif

        /* Not reached: the access above faults and the task is deleted. */
        for( ; ; )
        {
            taskYIELD();
        }
    }

#endif /* mainTEST >= 3 */
/*-----------------------------------------------------------*/

int main_blinky( void )
{
    static const TaskParameters_t xUserTaskParameters =
    {
        .pvTaskCode     = prvUserTask,
        .pcName         = "User",
        .usStackDepth   = mainUSER_TASK_STACK_WORDS,
        .pvParameters   = NULL,
        .uxPriority     = tskIDLE_PRIORITY, /* No portPRIVILEGE_BIT: U-mode. */
        .puxStackBuffer = xUserTaskStack,
        .xRegions       = { { &xUserData, sizeof( xUserData ), portMPU_REGION_READ_WRITE } },
    };

    #if ( mainTEST >= 3 )
        static const TaskParameters_t xBadTaskParameters =
        {
            .pvTaskCode     = prvBadTask,
            .pcName         = "Bad",
            .usStackDepth   = mainUSER_TASK_STACK_WORDS,
            .pvParameters   = NULL,
            .uxPriority     = mainQUEUE_RECEIVE_TASK_PRIORITY,
            .puxStackBuffer = xBadTaskStack,
            .xRegions       = { { &xBadReadOnly, sizeof( xBadReadOnly ), portMPU_REGION_READ_ONLY } },
        };
    #endif

    xQueue = xQueueCreate( mainQUEUE_LENGTH, sizeof( uint32_t ) );
    configASSERT( xQueue != NULL );

    xTaskCreate( prvQueueReceiveTask, "Rx", configMINIMAL_STACK_SIZE * 2U, NULL,
                 mainQUEUE_RECEIVE_TASK_PRIORITY | portPRIVILEGE_BIT, NULL );
    xTaskCreate( prvQueueSendTask, "Tx", configMINIMAL_STACK_SIZE * 2U, NULL,
                 mainQUEUE_SEND_TASK_PRIORITY | portPRIVILEGE_BIT, NULL );
    xTaskCreate( prvYieldTaskA, "YieldA", configMINIMAL_STACK_SIZE * 2U, NULL,
                 mainYIELD_TEST_PRIORITY | portPRIVILEGE_BIT, NULL );
    xTaskCreate( prvYieldTaskB, "YieldB", configMINIMAL_STACK_SIZE * 2U, NULL,
                 mainYIELD_TEST_PRIORITY | portPRIVILEGE_BIT, NULL );
    xTaskCreateRestricted( &xUserTaskParameters, NULL );

    #if ( mainTEST >= 3 )
        xTaskCreateRestricted( &xBadTaskParameters, NULL );
    #endif

    vTaskStartScheduler();

    /* Only reached if there was not enough heap to start the scheduler. */
    return 0;
}
