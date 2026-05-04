# digital-clock-lpc2148

Digital clock(with time setting) + stopwatch for the LPC2148 kit.

Contents
- `src.c` — main C source
- `Startup.s` — ARM startup assembly
- `digital_clock.uvproj` — Keil µVision project file
- `digital_clock.sct` — linker scatter file

Build & flash
1. Open `digital_clock.uvproj` in Keil µVision (uVision4).
2. Build the project (Project -> Build target).
3. Generate the `.hex` and flash it to the LPC2148 board using Flash Magic
4. The `.hex` file will be provided under releases