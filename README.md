# STM8S103F3-OLED-70x40-Cyrillic-Graphics

# Mundus digitalis infinito maior est

## 🎯 Project Goal

**STM8S103F3-OLED-70x40-Cyrillic-Graphics** demonstrates how to render crisp geometric primitives (lines, frames, filled rectangles), custom **Ukrainian Cyrillic characters**, and real-time **10-bit ADC sensor telemetry** on one of the smallest commercially available **0.42" 70×40 pixel SSD1306 OLED** displays using an ultra-low-cost **STM8S103F3P6** microcontroller (`8 KB Flash`, `1 KB RAM`).

---

## 📸 Hardware & Display Photos

### Microcontroller Board (`STM8S103F3P6` Nano)

| Board Top & Wiring | Board Connections |
| :---: | :---: |
| ![Board Photo 1](docs/board1.jpg) | ![Board Photo 2](docs/board2.jpg) |

### Miniature 0.42" OLED Display (`70×40` SSD1306)

| Ukrainian Text & Border Test | Live Graphics & ADC Readout |
| :---: | :---: |
| ![Display Screen 1](docs/screen1.jpg) | ![Display Screen 2](docs/screen2.jpg) |

---

## 🔌 Hardware Pinout & Wiring

| Peripheral / Module | Module Pin | STM8S103F3P6 Pin | Peripheral / GPIO Mode | Function |
| :--- | :--- | :--- | :--- | :--- |
| **OLED SSD1306 (70×40)** | `SCL` | **`PB4`** | `I2C_SCL` (`Open-Drain High-Z Fast`) | Hardware I2C Clock (`100 kHz`) |
| **OLED SSD1306 (70×40)** | `SDA` | **`PB5`** | `I2C_SDA` (`Open-Drain High-Z Fast`) | Hardware I2C Data (`0x78` / `0x3C`) |
| **Analog Sensor / Pot** | `OUT` | **`PC4`** (`AIN2`) | `ADC1_CHANNEL_2` (Schmitt Disabled) | 10-bit Analog Voltage Input (`0..1023`) |
| **Keypad / Control** | `KEY1..3` | **`PC5`, `PC7`, `PD2`** | `Input Pull-Up` (`No Interrupt`) | User input buttons |
| **Debug / Programming** | `SWIM` | **`PD1`** | `SWIM` | ST-LINK/V2 Programming & Debug |
| **Power Rails** | `VCC` / `GND` | `+3.3V` / `GND` | Power Supply | Regulated `3.3 V` supply and common ground |

---

## ⚙️ STM8CubeMX Project Configuration

To reproduce the peripheral setup in **STM8CubeMX** before compiling with **ST Visual Develop (STVD) + Cosmic CXSTM8**:

1. **MCU Selection:**
   * Series: `STM8S`, Line: `STM8S103`, Package: `TSSOP20` (**`STM8S103F3P6`**).
2. **Clock Configuration:**
   * Oscillator: Internal RC **`HSI` (`16 MHz`)**, Prescaler `/1` (`f_CPU = 16 MHz`, `f_MASTER = 16 MHz`).
   * Peripheral Clock Gating (`PCKENR1` / `PCKENR2`): Enable **`I2C`** and **`ADC1`**; disable unused `SPI`, `UART1`, and `TIM1` to minimize current draw and noise.
3. **Connectivity → `I2C`:**
   * Mode: **`I2C` Master**, Standard Speed **`100 kHz`** (`100000 Hz`), `7-bit` addressing mode, `Duty Cycle = 2`, `ACK = Enable`.
   * Pins: `PB4` (`I2C_SCL`) and `PB5` (`I2C_SDA`) configured as `GPIO_MODE_OUT_OD_HIZ_FAST` with external `4.7 kΩ` pull-up resistors to `3.3 V`.
4. **Analog → `ADC1`:**
   * Channel: **`IN2` (`PC4`)**, Single Conversion Mode, Right Alignment (`10-bit`, `0..1023`).
   * Prescaler: **`f_CPU / 8`** (`2 MHz` ADC clock, safely below the `4 MHz` STM8S maximum limit).
   * Schmitt Trigger on `Channel 2`: **`Disabled`** (reduces analog input leakage and parasitic switching noise).
5. **System Core → `GPIO` & `SYS`:**
   * `PC5`, `PC7`, `PD2`: `GPIO_Input` with internal **`Pull-Up`**.
   * `SYS → Debug`: **`SWIM`** (`PD1`).

---

## 💻 Software Architecture (`main.c` & `SSD1306.c`)

### Top-Down Execution Diagram (Mermaid)

```mermaid
flowchart TD
    START(["Power-On / Reset<br/>STM8S103F3P6 @ 16 MHz HSI"]) --> INIT_OLED["1. OLED_init()<br/>Configure I2C (100 kHz) & SSD1306<br/>Mux Ratio 0x1F | COM Pins 0x02 | Page Mode 0x02"]
    INIT_OLED --> INIT_GPIO["2. setup_GPIOs()<br/>Configure PC5, PC7, PD2 (Input Pull-Up)"]
    INIT_GPIO --> SPLASH["3. Power-On Splash & Boundary Test<br/>OLED_print_ua_indices(): 'Олексій' (7 Cyrillic glyphs)<br/>Draw_Fast_Line() + Draw_Line() 70×40 Frame"]
    SPLASH --> DELAY_SPLASH["delay_ms(200) & OLED_fill(0x00)"]

    DELAY_SPLASH --> LOOP_START["4. Main Infinite Loop: while(1)"]
    LOOP_START --> DRAW_UI["Clear Screen & Draw UI Frame<br/>Top/Bottom Lines (Y=1, Y=28)<br/>Left Filled Block: Draw_Rectangle(0, 2, 20, 28)"]
    DRAW_UI --> READ_ADC["5. Read_ADC()<br/>ADC1_StartConversion() on AIN2 (PC4)<br/>Timeout-Protected EOC Poll → 10-bit Value"]
    READ_ADC --> FORMAT["6. itoa_simple(adc_val, adc_str)<br/>Convert 0..1023 to ASCII with Leading Space Suppression"]
    FORMAT --> RENDER["7. Render Telemetry & Right Bar<br/>OLED_print_string(45, 1, adc_str)<br/>Draw_Rectangle(50, 2, 68, 28)"]
    RENDER --> DELAY_LOOP["delay_ms(200) (~5 FPS Stable Refresh)"]
    DELAY_LOOP --> LOOP_START
```

---

## 🔍 Detailed Technical Analysis

1. **Overcoming the 70×40 Miniature OLED Geometry (`SSD1306.c`):**
   * Standard SSD1306 libraries assume a `128×64` matrix (`Multiplex Ratio = 0x3F`, `COM Pins = 0x12`), which causes severe vertical line skipping and garbled memory mapping on `0.42"` `70×40` displays.
   * `OLED_init()` explicitly configures **`Set_Multiplex_Ratio_CMD (0xA8) → 0x1F`** (`32` active rows) and **`Set_Common_HW_Config_CMD (0xDA) → 0x02`** (sequential COM pin configuration) alongside **Page Addressing Mode (`0x02`)**, producing sharp, distortion-free pixels across the `70×40` active window.
2. **Custom Indexed Ukrainian Cyrillic Engine (`OLED_print_ua_indices`):**
   * Because the STM8S103F3P6 has only `8 KB` of Flash, storing a full UTF-8/CP1251 font table is wasteful. Instead, `font_compact[][5]` stores compact 5×8 bitmaps in Flash (`const`), and `OLED_print_ua_indices()` renders Ukrainian words via direct glyph index arrays (e.g., `name_oleksiy[] = {24, 46, 14, 20, 12, 18, 44}` → **`"Олексій"`**) directly over I2C without needing a full-screen RAM framebuffer.
3. **Hybrid Direct-I2C Graphics Primitives:**
   * **`Draw_Fast_Line()`** writes full vertical 8-pixel page columns (`0xFF`) directly to SSD1306 GDDRAM in a single byte transfer per page, drawing vertical borders `8×` faster than pixel-by-pixel plotting.
   * **`Draw_Line()`** implements integer Bresenham line drawing via `Draw_Pixel_Direct()`, and **`Draw_Rectangle()`** accelerates filled UI blocks by issuing horizontal scanlines (`for (i = ymin; i <= ymax; i++) Draw_Line(...)`).
4. **Safe, Non-Blocking 10-Bit ADC Acquisition (`ADC_Config` & `Read_ADC`):**
   * `ADC_Config()` sets the ADC prescaler to `ADC1_PRESSEL_FCPU_D8` (`16 MHz / 8 = 2 MHz`), ensuring accurate 10-bit SAR conversion within STM8S electrical specifications.
   * `Read_ADC()` guards the `ADC1_FLAG_EOC` polling loop with a decrementing `timeout` counter so a hardware fault can never hang the main display loop, and `itoa_simple()` converts the result into a clean, right-aligned ASCII string without pulling heavy `printf` libraries into Flash.

---

## 👨‍💻 Author & Platform

* **Author:** AVKrobotics 
* **Location:** Kyiv, Ukraine
* **Microcontroller:** STMicroelectronics **STM8S103F3P6** (`8 KB Flash`, `1 KB RAM`, `16 MHz HSI`)
* **Display:** **0.42" 70×40 Monochrome OLED** (`SSD1306` Controller, Hardware I2C `100 kHz`)
* **IDE & Toolchain:** ST Visual Develop (**STVD**) + **Cosmic CXSTM8** Compiler + **STM8CubeMX**
* **Release Date:** December 20, 2026
