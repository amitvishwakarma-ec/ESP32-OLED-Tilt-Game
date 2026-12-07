# ESP32 OLED Tilt Game

A motion-controlled mini arcade game built on a 30-pin ESP32 using an MPU-6050 accelerometer/gyroscope and a 0.96" I2C OLED display, driven with raw `Wire.h` I2C register reads and a tactile button for state control.

## Demo
| Home Screen | Game Over Screen |
| :---: | :---: |
| ![ESP32 OLED Tilt Game Home Screen](./assets/tilt-game-home.jpg) | ![ESP32 OLED Tilt Game Game Over Screen](./assets/tilt-game-gameover.jpg) |

## Features
- **Home, Pause & Game Over States:** Clean state flow (`HOME` → `PLAYING` / `PAUSED` → `GAMEOVER`) with a physical button and shake-to-start/restart support.
- **Auto-Calibration on Boot:** Samples resting accelerometer readings at startup to set a baseline center offset.
- **Arcade Physics & Polish:** Smooth velocity/friction movement, soft wall bounce, a 5-point motion trail, 3 lives (hearts) with temporary invincibility blink, and progressive enemy speed as score increases.
- **Raw `Wire.h` MPU-6050 Access:** Reads MPU-6050 (`0x68`) directly via `Wire.h` (`0x6B` power management wake-up and `0x3B` burst register read) alongside the SSD1306 OLED (`0x3C`), avoiding third-party MPU-6050 library ID mismatches on clone modules.

## Hardware Required
- 30-pin ESP32 Development Board
- MPU-6050 Accelerometer & Gyroscope Module (`0x68`)
- 0.96" I2C OLED Display (`128x64`, `0x3C`)
- 1x Tactile Push Button
- Breadboard & Jumper Wires

## Pinout / Connections
| Component | Pin | ESP32 Pin | Notes |
| :--- | :--- | :--- | :--- |
| **MPU-6050** | `VCC` | `3.3V` | Shared power rail |
| **MPU-6050** | `GND` | `GND` | Shared ground |
| **MPU-6050** | `SDA` | `GPIO 21` | Shared I2C SDA |
| **MPU-6050** | `SCL` | `GPIO 22` | Shared I2C SCL |
| **0.96" OLED** | `VCC` | `3.3V` | Shared power rail |
| **0.96" OLED** | `GND` | `GND` | Shared ground |
| **0.96" OLED** | `SDA` | `GPIO 21` | Shared I2C SDA |
| **0.96" OLED** | `SCL` | `GPIO 22` | Shared I2C SCL |
| **Push Button** | `Pin 1` | `GPIO 4` | Uses internal `INPUT_PULLUP` |
| **Push Button** | `Pin 2` | `GND` | Active LOW when pressed |

## Arduino IDE Libraries
- `Wire` (built-in)
- `Adafruit GFX Library`
- `Adafruit SSD1306`

## Controls & Axis Tuning
- **Start / Pause / Resume / Restart:** Press the button on `GPIO 4` (or tilt/shake the board on `HOME` / `GAMEOVER` after a short cooldown).
- **Axis Alignment:** If tilt directions do not match your physical breadboard orientation, adjust `SWAP_XY`, `INVERT_X`, and `INVERT_Y` at the top of the sketch.
