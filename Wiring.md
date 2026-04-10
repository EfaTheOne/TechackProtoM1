# Wiring is shown below, mostly for me to make sure I know the pinout while coding

### 2inch LCD Display Module IPS Screen 240×320
- VCC -> VCC
- GND -> GND
- DIN -> IO 23
- CLK -> IO 18
- CS -> IO 5
- DC -> IO 2
- RST -> IO 4
- BL -> IO 33

### Joystick (⚡ Optimized)
- GND -> GND
- +5V -> 3.3V (⚡ Optimized: Matches ESP32 ADC range, prevents clipping)
- VRx -> IO 34 (⚡ Optimized: With 0.1µF capacitor to GND for hardware noise filtering)
- VRy -> IO 35 (⚡ Optimized: With 0.1µF capacitor to GND for hardware noise filtering)
- SW -> IO 32
