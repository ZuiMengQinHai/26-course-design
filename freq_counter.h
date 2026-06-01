#ifndef __FREQ_COUNTER_H__
#define __FREQ_COUNTER_H__

#include "STC8H.H"

// Detection states
#define DET_IDLE     0
#define DET_GATING   1
#define DET_WAIT     2
#define DET_DONE     3

// Auto-range tiers
#define RANGE_SHORT  0
#define RANGE_NORMAL 1
#define RANGE_LONG   2

extern volatile unsigned char xdata det_state;
extern volatile unsigned int  xdata t1_over;
extern volatile unsigned int  xdata gate_timer;
extern volatile unsigned int  xdata timeout_timer;
extern volatile unsigned char xdata current_range;
extern volatile unsigned int  xdata current_gate_ovf;
extern volatile float xdata measured_freq;

void FreqCounter_Init(void);
void FreqCounter_Start(void);
void FreqCounter_Stop(void);
unsigned char FreqCounter_IsDone(void);
void FreqCounter_Compute(void);
unsigned char FreqCounter_NeedsRetry(void);
void FreqCounter_Retry(void);

#endif
