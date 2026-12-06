
#include "FreeRTOS.h"
#include "task.h"
#include "console.h"

#define REG_THR      0x00
#define REG_LSR      0x05
#define LSR_THRE     0x20

static volatile uint8_t * const pucUart = ( volatile uint8_t * ) NS16550_BASE;

void vConsolePutChar( char c )
{
    while( ( pucUart[ REG_LSR ] & LSR_THRE ) == 0 )
    {
    }

    pucUart[ REG_THR ] = ( uint8_t ) c;
}

void vConsoleWrite( const char * s )
{
    while( *s != '\0' )
    {
        if( *s == '\n' )
        {
            vConsolePutChar( '\r' );
        }

        vConsolePutChar( *s++ );
    }
}

void vConsoleWriteHex( uint64_t ullValue )
{
    int i;

    vConsoleWrite( "0x" );

    for( i = 60; i >= 0; i -= 4 )
    {
        vConsolePutChar( "0123456789abcdef"[ ( ullValue >> i ) & 0xF ] );
    }
}

void vConsoleWriteDec( uint64_t ullValue )
{
    char cBuf[ 21 ];
    int i = sizeof( cBuf ) - 1;

    cBuf[ i ] = '\0';

    do
    {
        cBuf[ --i ] = ( char ) ( '0' + ( ullValue % 10 ) );
        ullValue /= 10;
    } while( ullValue != 0 );

    vConsoleWrite( &cBuf[ i ] );
}

void vSendString( const char * s )
{
    taskENTER_CRITICAL();
    vConsoleWrite( s );
    taskEXIT_CRITICAL();
}
