# Wiring is shown below, mostly for me to make sure I know the pinout while coding

### 2inch LCD Display Module IPS Screen 240×320
- VCC -> VCC (3.3V)
- GND -> GND
- DIN -> IO 23 (VSPI MOSI - IOMUX)
- CLK -> IO 18 (VSPI SCK - IOMUX)
- CS -> IO 5 (VSPI CS - IOMUX)
- DC -> IO 2 (Bank 0)
- RST -> IO 4 (Bank 0)
- BL -> IO 33 (Bank 1)

> **Performance Note:** LCD is wired to the standard ESP32 VSPI IOMUX pins. This configuration supports up to 80MHz SPI clock speeds and is recommended for use with DMA to offload frame buffer processing. Fast I/O is supported for all pins, including Bank 1 (BL at IO 33).

### Joystick
- GND -> GND
- VCC -> VCC (3.3V)
- VRx -> IO 34 (GPI - Input Only)
- VRy -> IO 35 (GPI - Input Only)
- SW -> IO 32 (Bank 1)

> **Performance Note:** Joystick is powered by 3.3V (VCC) instead of 5V to match the ESP32 ADC reference. This ensures full 12-bit dynamic range without signal clipping. Hardware filtering (0.1µF capacitors) is used to minimize CPU overhead by reducing the need for software signal smoothing.

