#ifndef __DDS_H__
#define __DDS_H__

#include "STC8H.H"

// DDS waveform table types
#define WAVE_SINE      0
#define WAVE_SQUARE    1
#define WAVE_TRIANGLE  2

extern unsigned long xdata phase_acc;
extern unsigned long xdata ftw;
extern unsigned char xdata current_wave;
extern unsigned long xdata output_freq;

void DDS_Init(void);
void DDS_SetFrequency(unsigned long freq_hz);
void DDS_SetWave(unsigned char wave_type);
void DDS_Start(void);
void DDS_Stop(void);

#endif
