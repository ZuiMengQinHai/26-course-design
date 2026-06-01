#include "STC8H.H"
#include <stdio.h>
#include "ad7801.h"
#include "oled.h"
#include "encoder.h"
#include "dds.h"
#include "freq_counter.h"

// MODE button: toggle Generator ↔ Frequency Counter (moved from P2.4 to P2.7 for I2C SDA)
sbit MODE_BTN = P2^7;
// Mode LED indicator (P2.1): HIGH=Generator, LOW=Counter
sbit MODE_LED = P2^1;

#define MODE_GENERATOR  0
#define MODE_COUNTER    1
unsigned char sys_mode = MODE_GENERATOR;

// Display refresh tick (incremented each main loop iteration)
static unsigned int disp_tick;

// MODE button debounce — sampled in Timer1 ISR
static unsigned char mode_btn_cnt;
#define MODE_BTN_THRESH  50   // ~50ms hold to confirm press

// ------------------------------------------------------------------
// Timer1 configuration — dual role:
//   Generator mode: 1KHz auto-reload for encoder scanning
//   Counter mode:   16-bit free-run for gate timing
// ------------------------------------------------------------------
static void Timer1_Config_EncScan(void)
{
    TR1 = 0;
    // Timer1 mode 0 (STC8H: 16-bit auto-reload), 1T @ 40MHz
    TMOD &= 0x0F;                  // clear T1 mode bits → mode 0
    AUXR |= T1x12;                 // 1T mode
    // FCLK / 1000 = reload interval; reload = 65536 - FCLK/1000
    // 40MHz: 65536 - 40000 = 25536 → TH1=0x63, TL1=0xC0
    TH1 = (unsigned char)(T1_ENC_RELOAD >> 8);
    TL1 = (unsigned char)(T1_ENC_RELOAD & 0xFF);
    ET1 = 1;                       // enable Timer1 interrupt
    TR1 = 1;
}

static void Timer1_Config_GateTimer(void)
{
    TR1 = 0;
    // Timer1 mode 1 (16-bit no auto-reload), 1T → 40MHz
    TMOD &= 0x0F;
    TMOD |= 0x10;                  // T1 mode 1
    AUXR |= T1x12;                 // 1T mode
    TH1 = 0;
    TL1 = 0;
    ET1 = 1;
    TR1 = 1;
}

// Forward declarations — called from Timer1 ISR before their definitions
static void SwitchToGenerator(void);
static void SwitchToCounter(void);
static void Display_Update(void);

// ------------------------------------------------------------------
// Shared Timer1 ISR (interrupt 3)
// ------------------------------------------------------------------
void Timer1_ISR(void) interrupt 3
{
    if (sys_mode == MODE_GENERATOR) {
        Encoder_Scan();            // poll encoder at 1KHz
    } else {
        // Frequency counter gate timing
        t1_over++;
        if (det_state == DET_GATING || det_state == DET_WAIT) {
            gate_timer++;
            if (det_state == DET_GATING && gate_timer >= current_gate_ovf) {
                det_state = DET_WAIT;
                IE0 = 0;
                EX0 = 1;
                timeout_timer = 0;        // reset timeout: start counting from WAIT entry
            }
            if (det_state == DET_WAIT) {
                timeout_timer++;          // only increment during WAIT phase
                if (timeout_timer >= TIMEOUT_OVF) {
                    det_state = DET_DONE;
                    EX0 = 0;
                }
            }
        }
    }

    // --- MODE button debounce (both modes) ---
    if (MODE_BTN == 0) {
        if (mode_btn_cnt < 255) mode_btn_cnt++;
    } else {
        if (mode_btn_cnt >= MODE_BTN_THRESH) {
            if (sys_mode == MODE_GENERATOR)
                SwitchToCounter();
            else
                SwitchToGenerator();
            // disp_tick cleared by SwitchTo*(), main loop will refresh within ~0.25s
        }
        mode_btn_cnt = 0;
    }
}

// ------------------------------------------------------------------
// Mode switching
// ------------------------------------------------------------------
static void SwitchToGenerator(void)
{
    EA = 0;
    FreqCounter_Stop();            // stops T0, T1, INT0
    Timer1_Config_EncScan();       // reconfig T1 for encoder scan
    DDS_Start();                   // starts T2
    EA = 1;
    sys_mode = MODE_GENERATOR;
    disp_tick = 0;                  // force immediate display refresh
    MODE_LED = 1;                   // LED ON — Generator mode
}

static void SwitchToCounter(void)
{
    EA = 0;
    DDS_Stop();                    // stops T2
    Timer1_Config_GateTimer();     // reconfig T1 for gate timer
    FreqCounter_Start();           // starts T0, T1, INT0
    EA = 1;
    sys_mode = MODE_COUNTER;
    disp_tick = 0;
    MODE_LED = 0;                   // LED OFF — Counter mode
}

// ------------------------------------------------------------------
// OLED display update — 3-line layout
//   Line 1: Operating mode
//   Line 2: Frequency
//   Line 3: Waveform (Counter mode shows NONE)
// ------------------------------------------------------------------
static void Display_Update(void)
{
    char buf[21];

    OLED_Clear();

    if (sys_mode == MODE_GENERATOR) {
        OLED_ShowString(0, 0, "MODE: GENERATOR");

        sprintf(buf, "FREQ:%5lu Hz", output_freq);
        OLED_ShowString(2, 0, buf);

        if      (current_wave == WAVE_SINE)     OLED_ShowString(4, 0, "WAVE: SINE");
        else if (current_wave == WAVE_SQUARE)   OLED_ShowString(4, 0, "WAVE: SQUARE");
        else                                    OLED_ShowString(4, 0, "WAVE: TRIANGLE");
    } else {
        OLED_ShowString(0, 0, "MODE: COUNTER");

        if (measured_freq < 0.05) {
            OLED_ShowString(2, 0, "F: NO SIGNAL");
        } else if (measured_freq < 100.0) {
            sprintf(buf, "F:%10.3f Hz", measured_freq);
            OLED_ShowString(2, 0, buf);
        } else {
            sprintf(buf, "F:%10.1f Hz", measured_freq);
            OLED_ShowString(2, 0, buf);
        }

        OLED_ShowString(4, 0, "WAVE: NONE");
    }

    OLED_Update();
}

// ------------------------------------------------------------------
// Main
// ------------------------------------------------------------------
void main(void)
{
    unsigned char enc_cw, enc_ccw;
    unsigned long new_freq;
    unsigned char wave_idx_val;

    // --- Switch to external 40MHz crystal ---
    P_SW2 |= 0x80;                 // Enable XFR access
    XOSCCR = 0xC0;                 // Enable external crystal, high gain, ≤48MHz filter
    while (!(XOSCCR & 0x01));      // Wait for frequency stable (XOSCST)
    CLKDIV = 0x00;                 // No clock division
    CLKSEL = 0x01;                 // Switch system clock to external crystal
    HIRCCR   = 0x00;               // Disable internal 24MHz IRC
    IRC32KCR = 0x00;               // Disable internal 32K IRC
    X32KCR   = 0x00;               // Disable external 32K crystal
    P_SW2 &= ~0x80;                // Close XFR access (software I2C doesn't need it)

    // Hardware initialization
    AD7801_Init();
    OLED_Init();
    P2M0 |= 0x02;                    // P2.1 push-pull output for LED
    P2M1 &= ~0x02;
    MODE_LED = 1;                    // Default: Generator mode, LED ON
    MODE_BTN = 1;                    // Ensure P2.7 latch high for quasi-bidirectional input
    Encoder_Init();
    DDS_Init();
    FreqCounter_Init();

    // Start in generator mode: Sine 1KHz
    Timer1_Config_EncScan();
    DDS_SetFrequency(1000);
    DDS_SetWave(WAVE_SINE);
    EA = 1;
    DDS_Start();
    sys_mode = MODE_GENERATOR;
    mode_btn_cnt = 0;

    Display_Update();
    disp_tick = 0;

    while (1)
    {
        // --- Encoder rotation → adjust frequency ---
        if (sys_mode == MODE_GENERATOR) {
            enc_cw  = Encoder_GetCW();
            enc_ccw = Encoder_GetCCW();

            if (enc_cw > 0 || enc_ccw > 0) {
                new_freq = output_freq;
                // Fast turn (≥4 pulses/loop) → 10Hz step; slow → 1Hz step
                if (enc_cw >= 4 || enc_ccw >= 4) {
                    new_freq += 10 * enc_cw;
                    if (enc_ccw > 0) new_freq -= 10 * enc_ccw;
                } else {
                    new_freq += enc_cw;         // 1Hz per CW pulse
                    if (enc_ccw > 0) new_freq -= enc_ccw;  // 1Hz per CCW pulse
                }

                if (new_freq < 1)     new_freq = 1;
                if (new_freq > 10000) new_freq = 10000;

                if (new_freq != output_freq) {
                    DDS_SetFrequency(new_freq);
                }
            }

            // Encoder button → cycle waveform
            if (Encoder_GetBtnEvent()) {
                wave_idx_val = current_wave + 1;
                if (wave_idx_val > WAVE_TRIANGLE) wave_idx_val = WAVE_SINE;
                DDS_SetWave(wave_idx_val);
            }
        }

        // --- Frequency counter: process measurement result ---
        if (sys_mode == MODE_COUNTER && FreqCounter_IsDone()) {
            FreqCounter_Compute();
            if (FreqCounter_NeedsRetry()) {
                FreqCounter_Retry();
            } else {
                Display_Update();
                FreqCounter_Stop();
                FreqCounter_Start();
                disp_tick = 0;
            }
        }

        // --- Display periodic refresh (~4Hz) ---
        disp_tick++;
        if (disp_tick >= 25000) {
            disp_tick = 0;
            Display_Update();
        }
    }
}
