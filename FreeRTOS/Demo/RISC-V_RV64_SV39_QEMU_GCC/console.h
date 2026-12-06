#ifndef CONSOLE_H
#define CONSOLE_H

#include <stdint.h>

/* Polled, not task safe; vSendString() is. */
void vConsolePutChar( char c );
void vConsoleWrite( const char * s );
void vConsoleWriteHex( uint64_t ullValue );
void vConsoleWriteDec( uint64_t ullValue );

void vSendString( const char * s );

#endif /* CONSOLE_H */
