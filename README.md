# digital-clock-lpc2148

Digital clock(with time setting) + stopwatch for the LPC2148 kit.

Features
- `F` changes mode in this order: Clock -> Set Hour -> Set Minute -> Stopwatch -> Clock
- `A` starts/stops the stopwatch
- `B` sets hours in Set Hour mode
- `C` resets the stopwatch in Stopwatch mode and sets minutes in Set Minute mode
- `D` increases minutes in Set Minute mode

Display format
- Clock: `HH.MM`
- Stopwatch: `MM.SS`

Keypad labels on the physical kit
- `A` = `0`
- `B` = `4`
- `C` = `8`
- `D` = `C`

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