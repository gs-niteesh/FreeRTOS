/*
 * All tasks run in S-mode.  Rx/Tx exercise the tick and kernel yields (SSIP).
 * YieldA/YieldB check that taskYIELD() (ecall -> shim -> SSIP) switches: A
 * clears a flag and yields, B sets it.  Requires configUSE_TIME_SLICING 0.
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

static QueueHandle_t xQueue = NULL;

static volatile uint32_t ulYieldFlag = 0;
static volatile BaseType_t xYieldTestDone = pdFALSE;

/*-----------------------------------------------------------*/

static void prvQueueSendTask( void * pvParameters )
{
    TickType_t xNextWakeTime;
    const uint32_t ulValueToSend = 100UL;

    ( void ) pvParameters;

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

int main_blinky( void )
{
    xQueue = xQueueCreate( mainQUEUE_LENGTH, sizeof( uint32_t ) );
    configASSERT( xQueue != NULL );

    xTaskCreate( prvQueueReceiveTask, "Rx", configMINIMAL_STACK_SIZE * 2U, NULL,
                 mainQUEUE_RECEIVE_TASK_PRIORITY, NULL );
    xTaskCreate( prvQueueSendTask, "Tx", configMINIMAL_STACK_SIZE * 2U, NULL,
                 mainQUEUE_SEND_TASK_PRIORITY, NULL );
    xTaskCreate( prvYieldTaskA, "YieldA", configMINIMAL_STACK_SIZE * 2U, NULL,
                 mainYIELD_TEST_PRIORITY, NULL );
    xTaskCreate( prvYieldTaskB, "YieldB", configMINIMAL_STACK_SIZE * 2U, NULL,
                 mainYIELD_TEST_PRIORITY, NULL );

    vTaskStartScheduler();

    return 0;
}
