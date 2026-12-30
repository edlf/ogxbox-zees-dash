#include "chip_port.h"

void WriteChipPort(unsigned short port, unsigned char value)
{
    __asm
    {
        mov dx, port
        mov al, value
        out dx, al
    }
}
