/*
 * Rx/Tx/YieldA/YieldB are privileged (S-mode).  Rx/Tx exercise the tick and
 * kernel yields (SSIP).  YieldA/YieldB check that taskYIELD() (ecall -> shim
 * -> SSIP) switches: A clears a flag and yields, B sets it.  Requires
 * configUSE_TIME_SLICING 0.
 *
 * User runs in U-mode; it only counts and calls taskYIELD() (a U-mode
 * ecall).  It shares priority 0 with the idle task, which also yields
 * (configIDLE_SHOULD_YIELD), so the two alternate.
 *
 * Until user pages are mapped, the U-mode task and the MMU fault checks are
 * selected with mainTEST (make TEST=n); each one ends in the exception
 * handler:
 *   1: create User           -> instruction page fault (0xc) from U-mode
 *   2: S-mode load, unmapped -> load page fault (0xd) from S-mode
 *   3: S-mode store to code  -> store page fault (0xf) from S-mode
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
#define mainUSER_TASK_STACK_WORDS          ( 256 )

#ifndef mainTEST
    #define mainTEST    0
#endif

extern char __kernel_data_end__[];

static QueueHandle_t xQueue = NULL;

static volatile uint32_t ulYieldFlag = 0;
static volatile BaseType_t xYieldTestDone = pdFALSE;

static volatile uint64_t ullUserCounter = 0;
static volatile uint64_t ullUserYields = 0;
static StackType_t xUserTaskStack[ mainUSER_TASK_STACK_WORDS ] __attribute__( ( aligned( 16 ) ) );

/*-----------------------------------------------------------*/

static void prvQueueSendTask( void * pvParameters )
{
    TickType_t xNextWakeTime;
    const uint32_t ulValueToSend = 100UL;

    ( void ) pvParameters;

    #if ( mainTEST == 2 )
        ( void ) *( volatile uint32_t * ) __kernel_data_end__;
    #elif ( mainTEST == 3 )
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
        ullUserCounter++;

        if( ( ullUserCounter & 0xFFFF ) == 0 )
        {
            ullUserYields++;
            taskYIELD();
        }
    }
}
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
        .xRegions       = { { 0 } },
    };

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
    #if ( mainTEST == 1 )
        xTaskCreateRestricted( &xUserTaskParameters, NULL );
    #else
        ( void ) xUserTaskParameters;
    #endif

    vTaskStartScheduler();

    return 0;
}
