#include "ad7801.h"

void AD7801_Init(void)
{
    // P0 port: push-pull output for data bus (strong drive)
    P0M0 = 0xFF;
    P0M1 = 0x00;

    // CS and WR pins idle high
    AD7801_CS = 1;
    AD7801_WR = 1;

    // Output mid-scale (128 = 0V in bipolar mode, Vref/2 in unipolar)
    AD7801_PORT = 128;
    AD7801_CS   = 0;
    AD7801_WR   = 0;
    _nop_();
    AD7801_WR   = 1;
    AD7801_CS   = 1;
}

void AD7801_Write(unsigned char val)
{
    AD7801_CS   = 0;           // 1. Select chip
    AD7801_PORT = val;         // 2. Place data on bus
    AD7801_WR   = 0;           // 3. Assert write
    _nop_();                   // 4. Hold ~25ns at 40MHz (>15ns min)
    AD7801_WR   = 1;           // 5. Latch data on WR rising edge
    AD7801_CS   = 1;           // 6. Deselect chip
}
