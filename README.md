# TechackProtoM1

This repository contains optimized driver and wiring configurations for the Techack Proto M1 (ESP32-based).

## Performance Optimizations
- **Hardware Noise Filtering**: Joystick analog lines utilize 0.1µF decoupling capacitors to minimize ADC jitter, allowing for low-latency, filter-free software polling.
- **ADC Dynamic Range**: Joystick is powered via 3.3V to match the ESP32's native ADC reference, ensuring 100% signal resolution without clipping.
