#include "freq_counter.h"

volatile unsigned char xdata det_state = DET_IDLE;
volatile unsigned int  xdata t1_over = 0;
volatile unsigned int  xdata gate_timer = 0;
volatile unsigned int  xdata timeout_timer = 0;
volatile unsigned char xdata current_range = RANGE_SHORT;
volatile unsigned int  xdata current_gate_ovf = GATE_SHORT;
volatile float xdata measured_freq = 0.0;

// Snapshot variables captured at gate edges
static unsigned long xdata start_nx, start_ns;
static unsigned long xdata end_nx, end_ns;
static volatile unsigned int xdata t0_over;

// Auto-range tables
static const unsigned int code gate_ovf_table[3] = {GATE_SHORT, GATE_NORMAL, GATE_LONG};
static const unsigned int code nx_threshold[3]    = {1000, 100, 0};

// Atomically read T0 24-bit counter — disables T0 ISR during read
static unsigned long Read_T0(void)
{
    unsigned char th, tl;
    unsigned int  over;
    ET0 = 0;
    th   = TH0;
    tl   = TL0;
    over = t0_over;
    if (TF0) over++;
    ET0 = 1;
    return ((unsigned long)over << 16) | ((unsigned int)th << 8) | tl;
}

// Atomically read T1 24-bit counter — disables T1 ISR during read
static unsigned long Read_T1(void)
{
    unsigned char th, tl;
    unsigned int  over;
    ET1 = 0;
    th   = TH1;
    tl   = TL1;
    over = t1_over;
    if (TF1) over++;
    ET1 = 1;
    return ((unsigned long)over << 16) | ((unsigned int)th << 8) | tl;
}

void FreqCounter_Init(void)
{
    FreqCounter_Stop();
    TMOD = 0x15;           // T0 mode1 counter, T1 mode1 timer
    AUXR |= (T0x12 | T1x12);  // 1T mode for both (STC8H standard)
    t0_over = 0;
    t1_over = 0;
    gate_timer = 0;
    timeout_timer = 0;
    det_state = DET_IDLE;
}

void FreqCounter_Start(void)
{
    FreqCounter_Init();
    current_range = RANGE_SHORT;
    current_gate_ovf = gate_ovf_table[current_range];
    P3 |= 0x14;            // pull-ups on P3.2, P3.4
    TR0 = 1; TR1 = 1;
    ET0 = 1; ET1 = 1; EX0 = 1;
    IT0 = 1; PX0 = 1;
}

void FreqCounter_Stop(void)
{
    TR0 = 0; TR1 = 0;
    ET0 = 0; ET1 = 0; EX0 = 0;
    det_state = DET_IDLE;
}

unsigned char FreqCounter_IsDone(void)
{
    return (det_state == DET_DONE);
}

void FreqCounter_Compute(void)
{
    unsigned long nx = end_nx - start_nx;
    unsigned long ns = end_ns - start_ns;
    if (ns > 0 && nx > 0) {
        measured_freq = ((float)nx / (float)ns) * F_STD;
    } else {
        measured_freq = 0.0;
    }
}

unsigned char FreqCounter_NeedsRetry(void)
{
    unsigned long nx = end_nx - start_nx;
    if (current_range < RANGE_LONG && nx < nx_threshold[current_range])
        return 1;
    return 0;
}

void FreqCounter_Retry(void)
{
    current_range++;
    current_gate_ovf = gate_ovf_table[current_range];
    FreqCounter_Stop();
    FreqCounter_Start();
}

// Timer0 ISR — counter overflow (interrupt 1)
void Timer0_ISR(void) interrupt 1
{
    t0_over++;
}

// INT0 ISR — gate control (interrupt 0)
void Int0_ISR(void) interrupt 0
{
    if (det_state == DET_IDLE) {
        start_nx     = Read_T0();
        start_ns     = Read_T1();
        gate_timer    = 0;
        timeout_timer = 0;
        det_state     = DET_GATING;
        EX0 = 0;              // wait until gate time elapses
    }
    else if (det_state == DET_WAIT) {
        end_nx    = Read_T0();
        end_ns    = Read_T1();
        det_state = DET_DONE;
        EX0 = 0;
    }
}
