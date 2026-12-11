# Embedded Thermal Camera – PIC32MZ + MLX90640

Firmware for a thermal camera prototype: a **Melexis MLX90640** 32×24 infrared sensor read over I²C by a **PIC32MZ2048EFH144** running **FreeRTOS**, with the temperature image shown on an **ILI9341** 320×240 TFT driven over an 8-bit parallel bus.

C · FreeRTOS · MPLAB X · XC32 · Microchip Harmony 3 · I²C · 8-bit parallel display bus

## What the firmware does

```mermaid
flowchart LR
    S["MLX90640<br/>32×24 IR array"] -- "I²C1, address 0x33" --> P["mlx_port.c<br/>I²C port layer<br/>(Harmony PLIB)"]
    P --> M["Melexis API<br/>EEPROM calibration,<br/>Ta and To per pixel"]
    M --> T["FreeRTOS task<br/>mlx_live_1fps.c"]
    T --> C["Auto range + palette<br/>32×24 → 320×240 RGB565"]
    C --> D["ili9341_parallel.c<br/>8-bit bus on PORTE"]
    D --> L["ILI9341 TFT"]
```

1. `app_main.c` initialises the system (Harmony `SYS_Initialize`), creates the camera task and starts the FreeRTOS scheduler.
2. The task reads the sensor's EEPROM once and extracts its calibration parameters, sets chess-pattern mode and a 1 Hz refresh rate.
3. Every second it reads a frame, computes the ambient temperature and the object temperature of all 768 pixels (emissivity 0.95).
4. It finds the minimum and maximum temperature in the frame (with at least a 5 °C span), maps each pixel through a 7-colour palette (dark blue → blue → cyan → green → yellow → red → white) with linear interpolation in RGB565, and scales every pixel to a 10×10 block, giving a 320×240 frame buffer.
5. The frame buffer is pushed to the display over the parallel bus.

### Own code

| File | Purpose |
|---|---|
| `aplikacija/app_main.c` | Entry point: system init, task creation, scheduler start |
| `aplikacija/mlx_live_1fps.c` | Camera task: acquisition, auto range, palette, 32×24 → 320×240 scaling |
| `aplikacija/mlx_port.c` | `MLX90640_I2CRead` / `MLX90640_I2CWrite` for the Melexis driver on top of the Harmony I²C1 library; reads in 64-byte chunks and assembles big-endian words |
| `aplikacija/ili9341_parallel.c` | ILI9341 initialisation (RGB565, landscape), backlight control and full-frame transfer |
| `aplikacija/tft_pins.h` | Pin map and inline bus write, command and data functions |
| `aplikacija/thermal_colormap.c` | Earlier fixed-range (20–40 °C) colour map and scaler |

`app_main.c` and `ili9341_parallel.c` also keep earlier experiments as commented-out code: a two-task version with double buffering and task notifications at about 8 Hz, a PWM backlight on OC3, and display smoke tests.

### Pin map

| Signal | PIC32MZ pin |
|---|---|
| Display data D0–D7 | RE0–RE7 |
| WR / RD | RD4 / RD5 |
| D/C / CS / RST | RD9 / RD10 / RD7 |
| Backlight (active low) | RD2 |
| MLX90640 | I²C1 |

## Building

Tools recorded in the project: **MPLAB X v6.20**, **XC32 v4.60**, MPLAB Code Configurator 5.5 with **Harmony 3** (csp v3.23.0, core v3.15.5, FreeRTOS-Kernel V11.2.0) and the PIC32MZ-EF device pack.

The Harmony-generated code (`src/config/default`, FreeRTOS sources and the linker script) is **not stored in this repository**. The project expects it in a `src/` folder next to `Camera.X`. To build:

1. Open `Camera.X` in MPLAB X.
2. Open MPLAB Code Configurator; it reads the saved configuration from `Camera.X/Camera.mc3`. Generate the code.
3. Check the clock and pin settings against your board, then build.

A build from a fresh clone with regenerated Harmony code has not been re-checked yet.

## Repository layout

```
Camera.X/
  aplikacija/      application code (see above)
  drajveri/        Melexis MLX90640 driver (Apache 2.0)
  nbproject/       MPLAB X project configuration
  Camera.mc3       MPLAB Code Configurator / Harmony configuration
  Makefile
```

## Third-party code

`drajveri/MLX90640_API.c`, `MLX90640_API.h` and `MLX90640_I2C_Driver.h` are © 2017 Melexis N.V., licensed under the [Apache License 2.0](https://www.apache.org/licenses/LICENSE-2.0). Their licence headers are kept unchanged.

---

Author: Stefan Petrović · [github.com/petroviner-web](https://github.com/petroviner-web)
