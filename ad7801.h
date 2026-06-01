#ifndef __AD7801_H__
#define __AD7801_H__

#include "STC8H.H"
#include <intrins.h>

// AD7801 pin mapping
#define AD7801_PORT  P0          // DB0-DB7 data bus (moved from P1 due to XTAL conflict)
sbit AD7801_CS   = P3^5;        // Chip select, active low
sbit AD7801_WR   = P3^6;        // Write strobe, active low
// PD, LDAC, CLR, REFIN are hardwired — see pin connections document

void AD7801_Init(void);
void AD7801_Write(unsigned char val);

#endif
