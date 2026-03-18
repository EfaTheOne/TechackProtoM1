# TechackProtoM1

## Hardware Performance Optimization

This project utilizes the ESP32's internal IOMUX for critical high-speed peripherals to ensure maximum hardware performance.

### 🚀 SPI Performance
The LCD is wired to the standard **VSPI** pins (IO 18, 23, 5). This bypasses the GPIO matrix and allows the SPI bus to reach its maximum physical speed of **80MHz**, compared to the **26.6MHz** limit of remapped pins.

- **Speed:** 80MHz (Max Hardware SPI clock)
- **Efficiency:** Recommend using DMA (Direct Memory Access) for frame buffer transfers to offload CPU work during display updates.

### 🎮 Input Resolution & Efficiency
- **Joystick Power:** Connected to 3.3V (VCC) to match the native ESP32 ADC reference. This prevents signal clipping and utilizes the full 12-bit dynamic range of the ADCs.
- **Hardware Filtering:** 0.1µF capacitors recommended on analog lines to minimize high-frequency noise, reducing the need for CPU-intensive software moving-average filters.
