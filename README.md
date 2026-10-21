# Embedded Thermal Camera — PIC32MZ + MLX90640

Embedded thermal camera firmware prototype built with **C, FreeRTOS, MPLAB X, Harmony 3, PIC32MZ2048EFH144**, a **Melexis MLX90640** IR array, and an **ILI9341** 320×240 RGB565 display.

## Features represented in the uploaded project archive
- I²C integration with the MLX90640 thermal array
- Thermal calibration and temperature-frame processing
- Dynamic temperature-to-colour mapping and scaling from 32×24 to 320×240
- Parallel ILI9341 display routines, FreeRTOS tasks and board pin mapping
- MPLAB X project configuration and Microchip Harmony / XC32 setup

## Current repository status
**The original C source files are not yet uploaded to this repository.** The prepared clean source archive is available in the associated ChatGPT conversation and needs to be pushed separately. This README is a description of the archived project, not proof of a reproducible build.

The supplied archive is incomplete for standalone compilation: its MPLAB project points to an external `src/config/default` and FreeRTOS/Harmony-generated files that are not present in the RAR. Restore/generate the matching Harmony configuration in MPLAB X, then check toolchain and board pin assignments. Hardware execution has not been independently verified.

## Source archive to repository
Extract the cleaned `ThermalCamera_clean_source.zip` into the root of the repository, then:

```bash
git add Camera.X
git commit -m "feat: add thermal camera firmware source"
git push origin main
```

Generated build output, IDE private files and machine-specific paths are intentionally excluded by `.gitignore`.

## Third-party notice
The `MLX90640_API.c` vendor code supplied in the archive declares Copyright © 2017 Melexis N.V., licensed under Apache License 2.0. Preserve this licensing information and include a copy of Apache 2.0 when distributing it.

## Hardware
- MCU: Microchip PIC32MZ2048EFH144
- Thermal sensor: Melexis MLX90640, 32×24 infrared array
- Display: ILI9341, 320×240 TFT
- RTOS: FreeRTOS

**Portfolio / experimental embedded firmware.**
