/*
 * FreeRTOS V202212.00
 * Copyright (C) 2020 Amazon.com, Inc. or its affiliates. All Rights Reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of
 * this software and associated documentation files (the "Software"), to deal in
 * the Software without restriction, including without limitation the rights to
 * use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
 * the Software, and to permit persons to whom the Software is furnished to do so,
 * subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
 * FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
 * IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 * https://www.FreeRTOS.org
 * https://github.com/FreeRTOS
 *
 */

/* FreeRTOS kernel includes. */
#include <FreeRTOS.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdbool.h>
#include <task.h>
#include <queue.h>


#include "uart.h"


int xGetCoreID( void );
void vSendString( const char * s );


int xGetCoreID( void )
{
int id;

	__asm ("csrr %0, mhartid" : "=r" ( id ) );

	return id;
}

void vSendString( const char *s )
{
	portENTER_CRITICAL();
    write_uart_string(uart_instance[0], s);
	portEXIT_CRITICAL();
}

/* Priorities used by the tasks. */
#define mainQUEUE_RECEIVE_TASK_PRIORITY    ( tskIDLE_PRIORITY + 2 )
#define mainQUEUE_SEND_TASK_PRIORITY       ( tskIDLE_PRIORITY + 1 )

/* The rate at which data is sent to the queue.  The 200ms value is converted
 * to ticks using the pdMS_TO_TICKS() macro. */
#define mainQUEUE_SEND_FREQUENCY_MS        pdMS_TO_TICKS( 1000 )

/* The maximum number items the queue can hold.  The priority of the receiving
 * task is above the priority of the sending task, so the receiving task will
 * preempt the sending task and remove the queue items each time the sending task
 * writes to the queue.  Therefore the queue will never have more than one item in
 * it at any time, and even with a queue length of 1, the sending task will never
 * find the queue full. */
#define mainQUEUE_LENGTH                   ( 1 )

/*-----------------------------------------------------------*/

/* The queue used by both tasks. */
static QueueHandle_t xQueue = NULL;

/*-----------------------------------------------------------*/
static int int_to_str(int value, char *buf, int base) {
    char temp[32];
    int i = 0, len = 0;
    bool is_negative = false;

    if (value == 0) {
        buf[0] = '0';
        return 1;
    }

    if (value < 0 && base == 10) {
        is_negative = true;
        value = -value;
    }

    while (value != 0) {
        int rem = value % base;
        temp[i++] = (rem > 9) ? (rem - 10) + 'a' : rem + '0';
        value /= base;
    }

    if (is_negative) {
        buf[len++] = '-';
    }

    while (i > 0) {
        buf[len++] = temp[--i];
    }

    return len;
}

void sprintf(char* str, const char *format, ...) {
    va_list args;
    va_start(args, format);

    char *out = str;

    for (const char *p = format; *p != '\0'; p++) {
        if (*p != '%') {
            *out++ = *p;
            continue;
        }

        p++; // Move to the format specifier
        switch (*p) {
            case 's': {
                const char *s = va_arg(args, const char *);
                if (!s) s = "(null)";
                while (*s) *out++ = *s++;
                break;
            }
            case 'd': {
                int d = va_arg(args, int);
                out += int_to_str(d, out, 10);
                break;
            }
            case 'x': {
                int x = va_arg(args, int);
                out += int_to_str(x, out, 16);
                break;
            }
            case 'c': {
                char c = (char)va_arg(args, int);
                *out++ = c;
                break;
            }
            case '%': {
                *out++ = '%';
                break;
            }
            default: {
                // Copy unsupported specifiers literally
                *out++ = '%';
                if (*p) *out++ = *p;
                break;
            }
        }
    }

    *out = '\0'; // Null-terminate the string
    va_end(args);
}

int __clzdi2(unsigned long long a)
{
    int n = 0;
    if (a <= 0x00000000FFFFFFFFULL) { n += 32; a <<= 32; }
    if (a <= 0x0000FFFFFFFFFFFFULL) { n += 16; a <<= 16; }
    if (a <= 0x00FFFFFFFFFFFFFFULL) { n += 8;  a <<= 8;  }
    if (a <= 0x0FFFFFFFFFFFFFFFULL) { n += 4;  a <<= 4;  }
    if (a <= 0x3FFFFFFFFFFFFFFFULL) { n += 2;  a <<= 2;  }
    if (a <= 0x7FFFFFFFFFFFFFFFULL) { n += 1; }
    return n;
}

void memset(void *dst, int val, size_t n) {
    uint8_t* p_dst = dst;
    for (size_t i = 0; i < n; i++, p_dst++) {
        *p_dst = val & 0xff;
    }
}

void memcpy(void *dst, const void *src, size_t n) {
    uint8_t* p_dst = dst;
    const uint8_t* p_src = src;
    for (size_t i = 0; i < n; i++, p_dst++, p_src++) {
        *p_dst = *p_src;
    }
}

static void prvQueueSendTask( void * pvParameters )
{
    TickType_t xNextWakeTime;
    const unsigned long ulValueToSend = 100UL;
    const char * const pcMessage1 = "Transfer1";
    const char * const pcMessage2 = "Transfer2";
    int f = 1;

    /* Remove compiler warning about unused parameter. */
    ( void ) pvParameters;

    /* Initialise xNextWakeTime - this only needs to be done once. */
    xNextWakeTime = xTaskGetTickCount();

    for( ; ; )
    {
        write_uart_string(uart_instance[0], "TrnxTask\r\n");
        char buf[ 40 ];

        sprintf( buf, "%d: %s: %s\r\n", xGetCoreID(),
                 pcTaskGetName( xTaskGetCurrentTaskHandle() ),
                 ( f ) ? pcMessage1 : pcMessage2 );
        vSendString( buf );
        f = !f;

        /* Place this task in the blocked state until it is time to run again. */
        write_uart_string(uart_instance[0], "TrnxTask: taskDelayUntil\r\n");
        vTaskDelayUntil( &xNextWakeTime, mainQUEUE_SEND_FREQUENCY_MS );
        write_uart_string(uart_instance[0], "TrnxTask: taskDelayUntil Complete\r\n");

        /* Send to the queue - causing the queue receive task to unblock and
         * toggle the LED.  0 is used as the block time so the sending operation
         * will not block - it shouldn't need to block as the queue should always
         * be empty at this point in the code. */
        write_uart_string(uart_instance[0], "TrnxTask: queueSend\r\n");
        xQueueSend( xQueue, &ulValueToSend, 0U );
        write_uart_string(uart_instance[0], "TrnxTask: queueSend complete\r\n");
    }
}

/*-----------------------------------------------------------*/

static void prvQueueReceiveTask( void * pvParameters )
{
    unsigned long ulReceivedValue = 0;
    const unsigned long ulExpectedValue = 100UL;
    const char * const pcMessage1 = "Blink1";
    const char * const pcMessage2 = "Blink2";
    const char * const pcFailMessage = "Unexpected value received";
    int f = 1;

    /* Remove compiler warning about unused parameter. */
    ( void ) pvParameters;

    for( ; ; )
    {
        write_uart_string(uart_instance[0], "RecvTask\r\n");
        char buf[ 40 ];

        /* Wait until something arrives in the queue - this task will block
         * indefinitely provided INCLUDE_vTaskSuspend is set to 1 in
         * FreeRTOSConfig.h. */
        write_uart_string(uart_instance[0], "RecvTask: Waiting\r\n");
        xQueueReceive( xQueue, &ulReceivedValue, portMAX_DELAY );
        write_uart_string(uart_instance[0], "RecvTask: Waiting complete\r\n");

        /*  To get here something must have been received from the queue, but
         * is it the expected value?  If it is, toggle the LED. */
        if( ulReceivedValue == ulExpectedValue )
        {
            sprintf( buf, "%d: %s: %s\r\n", xGetCoreID(),
                     pcTaskGetName( xTaskGetCurrentTaskHandle() ),
                     ( f ) ? pcMessage1 : pcMessage2 );
            vSendString( buf );
            f = !f;

            ulReceivedValue = 0U;
        }
        else
        {
            sprintf( buf, "%s: %d != %d\r\n", pcFailMessage, ulReceivedValue, ulExpectedValue);
            vSendString( buf );
        }
    }
}

/*-----------------------------------------------------------*/

int main_blinky( void )
{
    vSendString( "Hello FreeRTOS!\r\n" );

    /* Create the queue. */
    xQueue = xQueueCreate( mainQUEUE_LENGTH, sizeof( uint32_t ) );

    if( xQueue != NULL )
    {
        /* Start the two tasks as described in the comments at the top of this
         * file. */
        xTaskCreate( prvQueueReceiveTask, "Rx", configMINIMAL_STACK_SIZE * 2U, NULL,
                     mainQUEUE_RECEIVE_TASK_PRIORITY, NULL );
        xTaskCreate( prvQueueSendTask, "Tx", configMINIMAL_STACK_SIZE * 2U, NULL,
                     mainQUEUE_SEND_TASK_PRIORITY, NULL );
    }

    vTaskStartScheduler();

    return 0;
}
