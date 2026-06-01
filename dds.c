#include "dds.h"
#include "wavetable.h"
#include "ad7801.h"

unsigned long xdata phase_acc = 0;
unsigned long xdata ftw = 0;
unsigned char xdata current_wave = WAVE_SINE;
unsigned long xdata output_freq = 1000;        // default 1KHz

void DDS_Init(void)
{
    // Timer2 config: 16-bit auto-reload, 1T mode
    // T2CON: TF2(7) EXF2(6) RCLK(5) TCLK(4) EXEN2(3) TR2(2) C_T2(1) CP_RL2(0)
    // For auto-reload: CP_RL2 = 0, C_T2 = 0 (internal clock), TR2 = 0 (stopped for now)
    T2CON = 0x00;

    // AUXR: T0x12(7) T1x12(6) UART_M0x6(5) T2R(4) T2_C_T(3) T2x12(2) EXTRAM(1) S1ST2(0)
    // Set T2x12 = 1 (1T mode), T2_C_T = 0 (internal clock)
    AUXR |= T2x12;
    AUXR &= ~T2_C_T;

    // Load reload value: 65536 - FCLK/200000
    // 40MHz: 65536 - 200 = 65336 → T2H=0xFF, T2L=0x38
    T2H = (DDS_TIMER_RELOAD >> 8) & 0xFF;
    T2L = DDS_TIMER_RELOAD & 0xFF;

    // Enable Timer2 interrupt
    ET2 = 1;

    // Set initial frequency
    DDS_SetFrequency(output_freq);
    DDS_SetWave(WAVE_SINE);
}

void DDS_SetFrequency(unsigned long freq_hz)
{
    unsigned long f;
    float f_ftw;

    if (freq_hz < 1)   f = 1;
    else if (freq_hz > 10000) f = 10000;
    else                f = freq_hz;

    output_freq = f;

    // FTW = f * 2^32 / Fs
    // 2^32 / 200000 = 4294967296 / 200000 = 21474.83648
    f_ftw = (float)f * 4294967296.0 / (float)DDS_SAMPLE_RATE;
    ftw = (unsigned long)f_ftw;
}

void DDS_SetWave(unsigned char wave_type)
{
    if (wave_type > WAVE_TRIANGLE) return;
    current_wave = wave_type;
}

void DDS_Start(void)
{
    phase_acc = 0;
    TR2 = 1;     // Start Timer2
}

void DDS_Stop(void)
{
    TR2 = 0;     // Stop Timer2
}

// Timer2 ISR — DDS core
void Timer2_ISR(void) interrupt 5
{
    unsigned char idx;
    unsigned char val;

    // Clear Timer2 interrupt flag
    // On STC8H, TF2 is in both T2CON.7 and AUINTIF.0 — clear both
    TF2 = 0;

    // 32-bit phase accumulator
    phase_acc += ftw;

    // Upper 8 bits index into wave table
    idx = (unsigned char)(phase_acc >> 24);

    // Look up and output
    switch (current_wave) {
        case WAVE_SQUARE:
            val = SquareTable[idx];
            break;
        case WAVE_TRIANGLE:
            val = TriangleTable[idx];
            break;
        case WAVE_SINE:
        default:
            val = SineTable[idx];
            break;
    }

    AD7801_Write(val);
}
