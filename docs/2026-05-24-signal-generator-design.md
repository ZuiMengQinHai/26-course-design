# Signal Generator Redesign Spec

Date: 2026-05-24
Target: Migrate STC89C52RC → STC8H, DAC0832LCN → AD7801, table-lookup → DDS

## Overview

Rebuild existing signal generator with modern MCU (STC8H), new DAC chip (AD7801),
and DDS (Direct Digital Synthesis) algorithm. Retain frequency counter mode.
Output: 1Hz–10KHz, step <1Hz, accuracy better than 0.01%.

## Hardware

### MCU: STC8H @ 48MHz

System clock: 48MHz external crystal. 1T 8051 core. 48MHz = ~21ns per instruction.

### Pin Mapping

| Peripheral | Signal | GPIO | Notes |
|------------|--------|------|-------|
| AD7801     | DB0-DB7 | P1.0-P1.7 | 8-bit data bus |
| AD7801     | CS | P3.5 | Chip select, active low |
| AD7801     | WR | P3.6 | Write strobe, active low |
| AD7801     | A0 | GND | Hardwire → DAC A selected |
| AD7801     | LDAC | GND | Hardwire → auto-update |
| AD7801     | CLR, PD | VCC | Hardwire → normal operation |
| LCD1602    | D0-D7 | P0.0-P0.7 | 8-bit data, 10K pull-up to 5V |
| LCD1602    | RS | P2.5 | Register select |
| LCD1602    | RW | P2.6 | Read/Write |
| LCD1602    | EN | P2.7 | Enable |
| Encoder    | A | P2.2 | Rotary encoder phase A |
| Encoder    | B | P2.3 | Rotary encoder phase B |
| Encoder    | BTN | P3.7 | Encoder push button → waveform switch |
| MODE       | BTN | P2.4 | Mode switch: Generator ⇄ Frequency Counter |
| Freq Counter | INT0 | P3.2 | External interrupt 0, gate control |
| Freq Counter | T0 | P3.4 | Timer0 counter input |

### Pin Changes from Original

| Change | From | To | Reason |
|--------|------|----|--------|
| DAC CS | P3.7 | P3.5 | P3.7 reassigned to encoder button |
| Encoder A | P2.2 (KEY_ADD) | P2.2 | Same pin, function changed |
| Encoder B | P2.3 (KEY_SUB) | P2.3 | Same pin, function changed |
| Encoder BTN | — | P3.7 | New, reused from old DAC CS |

## Software Architecture

### Modules

```
main.c              — Init, main loop, mode orchestration
dds.c / dds.h       — 32-bit DDS engine, FTW computation, Timer2 ISR
wavetable.h         — 256-point sine/square/triangle lookup tables
ad7801.c / ad7801.h — AD7801 parallel write driver
lcd1602.c / lcd1602.h — HD44780 LCD driver (8-bit mode, STC8H timing)
encoder.c / encoder.h — Rotary encoder A/B quadrature decode + push button
freq_counter.c / freq_counter.h — Equal-precision frequency measurement
STC8H.H             — SFR definitions for STC8H series
```

### DDS Engine

- Sample rate: Fs = 200KHz (Timer2 16-bit auto-reload)
- Phase accumulator: 32-bit unsigned
- FTW = f_out * 2^32 / Fs (computed as `uint32_t` from `float` in main loop)
- ISR: `phase += ftw; idx = phase >> 24; AD7801_Write(wavetable[idx]);`
- ISR budget: ~30 instructions → ~30 cycles, fits in 240-cycle window

### Waveform Tables

- 256 entries each, 8-bit (0–255): sine, square, triangle
- Sine: `128 + 127*sin(2π*i/256)`
- Square: `(i < 128) ? 255 : 0`
- Triangle: `(i < 128) ? 2*i : 510 - 2*i`

### Frequency Counter

- Equal-precision gated method (like original)
- Timer0: counts external pulses on P3.4
- Timer1: gate timer with 50ms overflow
- INT0 (P3.2): gate open/close edges
- Result: f = Nx / Ns * Fclk (calibrated)

### Timer Allocation

| Timer | Generator Mode | Counter Mode |
|-------|---------------|--------------|
| Timer0 | idle | pulse counter |
| Timer1 | 1KHz encoder scan | gate timer |
| Timer2 | 200KHz DDS | stopped |
| INT0 | idle | gate control |

### UI

- Rotary encoder: turn CW = freq+1Hz, turn CCW = freq-1Hz (fast turn = 10Hz step)
- Encoder button: short press → cycle waveform (Sine/Squ/Tri)
- MODE button (P2.4): long press → toggle Generator ⇄ Counter
- LCD row0: mode/wave type, row1: frequency value

## Performance Verification

- Frequency resolution: 200000 / 2^32 ≈ 0.000047 Hz < 1Hz ✓
- Accuracy: ±20ppm crystal → ±0.002% < 0.01% ✓
- Max output: 10KHz with 20 samples/cycle at 200KHz Fs ✓
- ISR budget: ~30 cycles in 240-cycle window (12.5% CPU) ✓
