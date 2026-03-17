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

### Joystick
- GND -> GND
- VCC (3.3V) -> VCC  # Power with 3.3V to match ESP32 ADC range (avoids clipping, max resolution)
- VRx -> IO 34      # Add 0.1µF decoupling capacitor to GND for noise reduction (saves CPU filtering)
- VRy -> IO 35      # Add 0.1µF decoupling capacitor to GND for noise reduction (saves CPU filtering)
- SW -> IO 32


