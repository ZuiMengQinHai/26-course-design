#ifndef __ENCODER_H__
#define __ENCODER_H__

#include "STC8H.H"

// Pin mapping
sbit ENC_A   = P2^2;        // Rotary encoder phase A
sbit ENC_B   = P2^3;        // Rotary encoder phase B
sbit ENC_BTN = P3^7;        // Encoder push button (waveform switch)

void Encoder_Init(void);
void Encoder_Scan(void);          // Call at 1KHz in Timer1 ISR (sets event flags)
unsigned char Encoder_GetCW(void);      // Call from main loop: returns & clears CW count
unsigned char Encoder_GetCCW(void);     // Call from main loop: returns & clears CCW count
unsigned char Encoder_GetBtnEvent(void);// Call from main loop: returns 1 if btn pressed

#endif
