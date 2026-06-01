#include "encoder.h"

// Quadrature state transition table
// Index: (prev_A<<3)|(prev_B<<2)|(curr_A<<1)|curr_B
static const char code enc_trans[16] = {
     0,  1, -1,  0,
    -1,  0,  0,  1,
     1,  0,  0, -1,
     0, -1,  1,  0
};

static unsigned char xdata enc_state;    // last (A<<1)|B
static unsigned char xdata cw_events;    // accumulated CW events
static unsigned char xdata ccw_events;   // accumulated CCW events
static unsigned int  xdata btn_cnt;      // button down sample counter
static unsigned char xdata btn_event;    // latched press event
static unsigned char xdata btn_released; // 1 when button previously seen released

void Encoder_Init(void)
{
    ENC_A   = 1;
    ENC_B   = 1;
    ENC_BTN = 1;

    enc_state    = (ENC_A ? 2 : 0) | (ENC_B ? 1 : 0);
    cw_events    = 0;
    ccw_events   = 0;
    btn_cnt      = 0;
    btn_event    = 0;
    btn_released = 1;
}

// Called at 1KHz from Timer1 ISR — accumulates events
void Encoder_Scan(void)
{
    unsigned char curr, idx;
    char delta;

    // --- Quadrature decode ---
    curr = (ENC_A ? 2 : 0) | (ENC_B ? 1 : 0);
    if (curr != enc_state) {
        idx = (enc_state << 2) | curr;
        delta = enc_trans[idx];
        enc_state = curr;
        if (delta == 1 && cw_events < 255)   cw_events++;
        if (delta == -1 && ccw_events < 255)  ccw_events++;
    }

    // --- Button debounce (50ms threshold) ---
    if (ENC_BTN == 0) {
        if (btn_cnt < 65535) btn_cnt++;
        if (btn_cnt >= 50 && btn_released) {
            btn_event    = 1;
            btn_released = 0;
        }
    } else {
        btn_cnt      = 0;
        btn_released = 1;
    }
}

unsigned char Encoder_GetCW(void)
{
    unsigned char n = cw_events >> 2;   // 4 edges = 1 detent
    cw_events &= 0x03;                  // preserve remainder
    return n;
}

unsigned char Encoder_GetCCW(void)
{
    unsigned char n = ccw_events >> 2;
    ccw_events &= 0x03;
    return n;
}

unsigned char Encoder_GetBtnEvent(void)
{
    if (btn_event) {
        btn_event = 0;
        return 1;
    }
    return 0;
}
