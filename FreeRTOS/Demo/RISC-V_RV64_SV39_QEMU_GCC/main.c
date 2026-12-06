/* Boot: start.S (M) -> vPortMShimBoot (M) -> main() (S). */

#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"

#include "console.h"

extern void freertos_risc_v_trap_handler( void );
int main_blinky( void );

/*-----------------------------------------------------------*/

int main( void )
{
    uint64_t ullSstatus;

    __asm volatile ( "csrw stvec, %0" ::"r" ( freertos_risc_v_trap_handler ) );

    __asm volatile ( "csrr %0, sstatus" : "=r" ( ullSstatus ) );

    vConsoleWrite( "\nFreeRTOS RISC-V_SV39 port: main() entered in S-mode, sstatus = " );
    vConsoleWriteHex( ullSstatus );
    vConsoleWrite( "\n" );

    return main_blinky();
}
/*-----------------------------------------------------------*/

void freertos_risc_v_application_exception_handler( uint64_t ullScause,
                                                    uint64_t ullSepc,
                                                    uint64_t ullStval )
{
    uint64_t ullSstatus;

    __asm volatile ( "csrr %0, sstatus" : "=r" ( ullSstatus ) );

    vConsoleWrite( ( ullSstatus & portSSTATUS_SPP ) ? "\n*** Exception from S-mode" : "\n*** Exception from U-mode" );
    vConsoleWrite( ": scause = " );
    vConsoleWriteHex( ullScause );
    vConsoleWrite( " sepc = " );
    vConsoleWriteHex( ullSepc );
    vConsoleWrite( " stval = " );
    vConsoleWriteHex( ullStval );
    vConsoleWrite( "\n" );

    for( ; ; )
    {
    }
}
/*-----------------------------------------------------------*/

void vApplicationUserTaskFaultHook( uint64_t ullScause,
                                    uint64_t ullSepc,
                                    uint64_t ullStval )
{
    taskENTER_CRITICAL();
    {
        vConsoleWrite( "*** U-mode task '" );
        vConsoleWrite( pcTaskGetName( NULL ) );
        vConsoleWrite( "' faulted: scause = " );
        vConsoleWriteHex( ullScause );
        vConsoleWrite( " sepc = " );
        vConsoleWriteHex( ullSepc );
        vConsoleWrite( " stval = " );
        vConsoleWriteHex( ullStval );
        vConsoleWrite( ", deleting it\n" );
    }
    taskEXIT_CRITICAL();
}
/*-----------------------------------------------------------*/

void vApplicationMallocFailedHook( void )
{
    taskDISABLE_INTERRUPTS();
    vConsoleWrite( "\n*** Malloc failed\n" );

    for( ; ; )
    {
    }
}
/*-----------------------------------------------------------*/

void vApplicationStackOverflowHook( TaskHandle_t pxTask,
                                    char * pcTaskName )
{
    ( void ) pxTask;

    taskDISABLE_INTERRUPTS();
    vConsoleWrite( "\n*** Stack overflow in task " );
    vConsoleWrite( pcTaskName );
    vConsoleWrite( "\n" );

    for( ; ; )
    {
    }
}
/*-----------------------------------------------------------*/

void vAssertCalled( const char * pcFile,
                    unsigned long ulLine )
{
    taskDISABLE_INTERRUPTS();
    vConsoleWrite( "\n*** Assert failed: " );
    vConsoleWrite( pcFile );
    vConsoleWrite( ":" );
    vConsoleWriteDec( ulLine );
    vConsoleWrite( "\n" );

    for( ; ; )
    {
    }
}
