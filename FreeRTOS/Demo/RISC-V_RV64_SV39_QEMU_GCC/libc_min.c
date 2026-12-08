/* Linked with -nostdlib. */

#include <stddef.h>
#include <stdint.h>

void * memset( void * pvDest, int iValue, size_t xLength )
{
    uint8_t * pucDest = pvDest;

    while( xLength-- != 0 )
    {
        *pucDest++ = ( uint8_t ) iValue;
    }

    return pvDest;
}

void * memcpy( void * pvDest, const void * pvSource, size_t xLength )
{
    uint8_t * pucDest = pvDest;
    const uint8_t * pucSource = pvSource;

    while( xLength-- != 0 )
    {
        *pucDest++ = *pucSource++;
    }

    return pvDest;
}

int memcmp( const void * pv1, const void * pv2, size_t xLength )
{
    const uint8_t * puc1 = pv1;
    const uint8_t * puc2 = pv2;

    for( ; xLength != 0; xLength--, puc1++, puc2++ )
    {
        if( *puc1 != *puc2 )
        {
            return ( int ) *puc1 - ( int ) *puc2;
        }
    }

    return 0;
}

size_t strlen( const char * pcString )
{
    size_t xLength = 0;

    while( pcString[ xLength ] != '\0' )
    {
        xLength++;
    }

    return xLength;
}

/* The toolchain's libgcc is built medlow; its __clzdi2 cannot reach a table
 * linked at 0x80000000, so provide one here. */
int __clzdi2( uint64_t ullValue )
{
    int n = 0;

    if( ullValue == 0 )
    {
        return 64;
    }

    while( ( ullValue & ( 1ULL << 63 ) ) == 0 )
    {
        ullValue <<= 1;
        n++;
    }

    return n;
}
