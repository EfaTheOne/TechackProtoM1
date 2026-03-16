## 2026-03-16 - Optimized Joystick Voltage for ESP32 ADC
**Learning:** Powering an analog joystick with 5V on an ESP32 (which has a 3.3V ADC) results in signal clipping when the joystick is moved past ~66% of its range. This reduces the effective resolution and accuracy of input sensing.
**Action:** Always ensure analog input peripherals are powered by the same voltage rail as the MCU ADC reference (typically 3.3V for ESP32) to utilize the full dynamic range of the sensor.
