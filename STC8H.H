#ifndef __STC8H_H__
#define __STC8H_H__

// ===================================================
// STC8H Series SFR Definitions for Keil C51
// Target: STC8H8K64U or compatible @ 40MHz (external crystal)
// ===================================================

// ===================================================
// System clock — CHANGE THIS when crystal changes
// ===================================================
#define FCLK 40000000UL    // Hz (external 40MHz crystal)

// Derived constants (all depend on FCLK)
// DDS sample rate = 200KHz, Timer2 1T mode
//   T2 reload = 65536 - FCLK/200000
//   40MHz: 65536 - 200 = 65336
#define DDS_SAMPLE_RATE 200000UL
#define DDS_TIMER_RELOAD 65336   // 65536 - FCLK/200000

// Timer1 encoder scan rate = 1KHz, 1T mode
//   T1 reload = 65536 - FCLK/1000
//   40MHz: 65536 - 40000 = 25536 → TH1=0x63, TL1=0xC0
#define T1_ENC_RELOAD  25536    // 65536 - FCLK/1000

// Frequency counter: Timer0/Timer1 1T mode
//   T0 counter: 1T sampling → max measurable freq ~ FCLK/2
//   T1 timer: 1T → FCLK = 40MHz
//   T1 overflow period = 65536 / 40MHz ≈ 1.638ms
//   Gate time = gate_ovf * overflow_period
//   Three-tier auto-ranging:
//     Short:  ~0.1s   (GATE_SHORT  = 61),  nx ≥ 1000 → >10KHz
//     Normal: ~1.0s   (GATE_NORMAL = 610), nx ≥ 100  → 100Hz~10KHz
//     Long:   ~10s    (GATE_LONG   = 6100),any nx    → 0.1~100Hz
#define F_STD        40000000.0   // FCLK (1T timer)
#define GATE_SHORT   61           // ~0.1s gate
#define GATE_NORMAL  610          // ~1.0s gate
#define GATE_LONG    6100         // ~10s  gate
#define TIMEOUT_OVF  200          // closing edge timeout (~328ms)

// --- Standard 8051 Registers ---
sfr P0    = 0x80;
sfr P1    = 0x90;
sfr P2    = 0xA0;
sfr P3    = 0xB0;
sfr PSW   = 0xD0;
sfr ACC   = 0xE0;
sfr B     = 0xF0;
sfr SP    = 0x81;
sfr DPL   = 0x82;
sfr DPH   = 0x83;
sfr PCON  = 0x87;
sfr TCON  = 0x88;
sfr TMOD  = 0x89;
sfr TL0   = 0x8A;
sfr TL1   = 0x8B;
sfr TH0   = 0x8C;
sfr TH1   = 0x8D;
sfr AUXR  = 0x8E;
sfr SCON  = 0x98;
sfr SBUF  = 0x99;
sfr IE    = 0xA8;
sfr IP    = 0xB8;
sfr T2CON = 0xC8;
sfr T2MOD = 0xC9;
sfr RCAP2L = 0xCA;
sfr RCAP2H = 0xCB;
sfr TL2   = 0xCC;
sfr TH2   = 0xCD;

// Port mode registers
sfr P0M0  = 0x94;
sfr P0M1  = 0x93;
sfr P1M0  = 0x92;
sfr P1M1  = 0x91;
sfr P2M0  = 0x96;
sfr P2M1  = 0x95;
sfr P3M0  = 0xB2;
sfr P3M1  = 0xB1;

// System & clock registers
sfr P_SW2 = 0xBA;

// --- Bit definitions ---
// IE
sbit EA   = IE^7;
sbit ET2  = IE^5;
sbit ES   = IE^4;
sbit ET1  = IE^3;
sbit EX1  = IE^2;
sbit ET0  = IE^1;
sbit EX0  = IE^0;

// IP
sbit PT2  = IP^5;
sbit PS   = IP^4;
sbit PT1  = IP^3;
sbit PX1  = IP^2;
sbit PT0  = IP^1;
sbit PX0  = IP^0;

// TCON
sbit TF1  = TCON^7;
sbit TR1  = TCON^6;
sbit TF0  = TCON^5;
sbit TR0  = TCON^4;
sbit IE1  = TCON^3;
sbit IT1  = TCON^2;
sbit IE0  = TCON^1;
sbit IT0  = TCON^0;

// T2CON
sbit TF2  = T2CON^7;
sbit EXF2 = T2CON^6;
sbit RCLK = T2CON^5;
sbit TCLK = T2CON^4;
sbit EXEN2 = T2CON^3;
sbit TR2  = T2CON^2;
sbit C_T2 = T2CON^1;
sbit CP_RL2 = T2CON^0;

// AUXR bits
#define T0x12 0x80
#define T1x12 0x40
#define T2x12 0x04
#define T2_C_T 0x08
#define EXTRAM 0x02

// T2H / T2L aliases (STC8H uses these names)
sfr T2H = 0xD6;
sfr T2L = 0xD7;

// SCON
sbit SM0  = SCON^7;
sbit SM1  = SCON^6;
sbit SM2  = SCON^5;
sbit REN  = SCON^4;
sbit TB8  = SCON^3;
sbit RB8  = SCON^2;
sbit TI   = SCON^1;
sbit RI   = SCON^0;

// --- XFR Registers — accessed via xdata after P_SW2 |= 0x80 ---
#define CLKSEL    (*(unsigned char volatile xdata *)0xFE00)  // Clock source select
#define CLKDIV    (*(unsigned char volatile xdata *)0xFE01)  // Clock divider (SYSCLK = MCLK/n)
#define HIRCCR    (*(unsigned char volatile xdata *)0xFE02)  // Internal 24MHz IRC control
#define XOSCCR    (*(unsigned char volatile xdata *)0xFE03)  // External oscillator control
#define IRC32KCR  (*(unsigned char volatile xdata *)0xFE04)  // Internal 32K IRC control
#define X32KCR    (*(unsigned char volatile xdata *)0xFE08)  // External 32K crystal control

// XOSCCR bits
#define ENXOSC    0x80
#define XITYPE    0x40
#define GAIN      0x20
#define XCFILTER0 0x04
#define XOSCST    0x01

// --- Hardware I2C registers — XFR area (P_SW2 |= 0x80 required) ---
#define I2CCFG    (*(unsigned char volatile xdata *)0xFE80)  // I2C configuration
#define I2CMSCR   (*(unsigned char volatile xdata *)0xFE81)  // I2C master control
#define I2CMSST   (*(unsigned char volatile xdata *)0xFE82)  // I2C master status
#define I2CMSAUX  (*(unsigned char volatile xdata *)0xFE83)  // I2C master auxiliary
#define I2CTXD    (*(unsigned char volatile xdata *)0xFE84)  // I2C transmit data
#define I2CRXD    (*(unsigned char volatile xdata *)0xFE85)  // I2C receive data

// I2C configuration bits
#define ENI2C     0x80
#define MSSL      0x40
#define MSIF      0x40
#define MCMD_START_SEND 0x09
#define MCMD_SEND       0x0A
#define MCMD_STOP       0x06

// I2C pin group selection via P_SW2[5:4]
#define I2C_PIN_GRP1  0x10   // SCL=P2.5, SDA=P2.4

#endif
