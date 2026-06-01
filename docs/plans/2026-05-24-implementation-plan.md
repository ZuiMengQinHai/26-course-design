# Signal Generator DDS Implementation Plan

**Goal:** Rebuild signal generator with STC8H + AD7801 + DDS, 1Hz-10KHz, step <1Hz, accuracy <0.01%

**Architecture:** Timer2-driven DDS engine at 200KHz sample rate with 32-bit phase accumulator. AD7801 on P1 parallel bus. LCD1602 + rotary encoder UI. Dual-mode: generator / frequency counter.

**Tech Stack:** Keil C51, STC8H series, 48MHz external crystal

## File Structure

```
D:\keilproject\课设_test\
├── STC8H.H              # Create: SFR definitions
├── ad7801.h             # Create: AD7801 driver header
├── ad7801.c             # Create: AD7801 driver
├── wavetable.h           # Create: 256-point wave tables
├── dds.h                # Create: DDS engine header
├── dds.c                # Create: DDS engine
├── encoder.h            # Create: Encoder driver header
├── encoder.c            # Create: Encoder driver
├── lcd1602.h            # Adapt: LCD1602 header
├── lcd1602.c            # Adapt: LCD1602 driver
├── freq_counter.h       # Create: Frequency counter header
├── freq_counter.c       # Create: Frequency counter
├── main.c               # Create: Main program
```

## Implementation Order

1. STC8H.H — SFR header (foundation for all modules)
2. ad7801.h/c — DAC driver (simplest hardware module)
3. wavetable.h — Wave lookup tables (pure data)
4. dds.h/c — DDS engine (depends on ad7801 + wavetable)
5. encoder.h/c — Encoder driver (independent peripheral)
6. lcd1602.h/c — LCD driver (adapt from original)
7. freq_counter.h/c — Frequency counter (depends on STC8H timers)
8. main.c — Ties everything together
