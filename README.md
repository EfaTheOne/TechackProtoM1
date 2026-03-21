# TechackProtoM1

## ⚡ Performance Guidelines

To ensure the best possible performance on the ESP32 hardware, follow these guidelines:

### 1. High-Speed SPI (80MHz)
The LCD is wired to the **VSPI IOMUX** pins (IO 18, 23, 5). This allows the SPI clock to reach **80MHz** (the maximum for ESP32), compared to 26.6MHz on non-IOMUX pins. Always initialize your SPI bus using these pins to maximize frame rates.

### 2. Optimized GPIO (Fast I/O & Batching)
Standard high-level functions like `digitalWrite()` introduce significant overhead (up to 2µs per call). For high-frequency signals, use the optimized macros in `include/esp32_fast_io.h`. These macros support both ESP32 GPIO banks (0-31 and 32-39).

#### Batch Operations
For LCD command sequences, you can reduce register writes by 50% using batch operations:

```cpp
#include "include/esp32_fast_io.h"

// Start a Command: Sets CS LOW and DC LOW in a SINGLE register write
LCD_START_COMMAND();
SPI.transfer(0x21); // Inversion On
LCD_END_TRANSACTION();

// Start Data: Sets CS LOW and DC HIGH
LCD_START_DATA();
SPI.transfer(0xFF);
LCD_END_TRANSACTION();
```

### 3. Hardware Filtering
To offload the CPU from performing software-based signal smoothing (e.g., moving average) on the Joystick inputs, **0.1µF decoupling capacitors** are recommended on the VRx and VRy analog lines. This hardware-level filtering provides a cleaner signal with zero CPU cost.

### 4. ADC Full-Scale Resolution
Always power analog sensors (like the Joystick) with **3.3V** to match the ESP32 ADC reference. Powering with 5V will result in signal clipping at ~66% of the joystick's range, wasting a significant portion of the sensor's resolution.

## Hardware Performance Optimization

This project utilizes the ESP32's internal IOMUX for critical high-speed peripherals to ensure maximum hardware performance.

### 🚀 SPI Performance
The LCD is wired to the standard **VSPI** pins (IO 18, 23, 5). This bypasses the GPIO matrix and allows the SPI bus to reach its maximum physical speed of **80MHz**, compared to the **26.6MHz** limit of remapped pins.

- **Speed:** 80MHz (Max Hardware SPI clock)
- **Efficiency:** Recommend using DMA (Direct Memory Access) for frame buffer transfers to offload CPU work during display updates.

### 🎮 Input Resolution & Efficiency
- **Joystick Power:** Connected to 3.3V (VCC) to match the native ESP32 ADC reference. This prevents signal clipping and utilizes the full 12-bit dynamic range of the ADCs.
- **Hardware Filtering:** 0.1µF capacitors recommended on analog lines to minimize high-frequency noise, reducing the need for CPU-intensive software moving-average filters.
