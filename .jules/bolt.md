## 2026-03-16 - ESP32 Hardware Performance Optimization (ADC & SPI)
**Learning:**
- Powering an analog joystick with 5V on an ESP32 (3.3V ADC) clips the signal above ~66% of its range, wasting 1/3rd of the potential resolution. Matching sensor power to the ADC reference (3.3V) restores full 12-bit dynamic range.
- Hardware-based noise filtering (0.1µF capacitors) on analog inputs significantly reduces the need for CPU-intensive software filters (e.g., moving averages), saving cycles during main loop execution.
- Using the ESP32's IOMUX-routed VSPI pins (IO 18, 23, 5) allows for 80MHz SPI clock speeds, whereas non-IOMUX (GPIO matrix) pins are limited to 26.6MHz.

**Action:**
- Always ensure analog input peripherals are powered from the MCU's ADC reference rail (3.3V for ESP32) for maximum resolution and to avoid clipping.
- Prioritize IOMUX-routed pins for high-speed peripherals like LCD displays to enable maximum hardware performance.
- Recommend DMA for display updates to offload CPU during large data transfers.
