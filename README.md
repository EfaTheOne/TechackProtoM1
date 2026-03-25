# TechackProtoM1 ⚡

ESP32-based handheld prototype with 2-inch LCD and Joystick.

## ⚡ Performance Optimizations

This project uses `include/esp32_fast_io.h` for high-performance hardware access.

### LCD Throughput
- **`LCD_SWAP16(v)`**: Hardware-accelerated byte swapping for 16-bit colors.
- **`LCD_SWAP32(v)`**: Dual-pixel swapping in a single 32-bit operation.
- **Atomic Batching**: Use `LCD_START_COMMAND()` and `LCD_START_DATA()` to toggle CS and DC pins in a single register write.

### GPIO Performance
- **Sub-microsecond Toggling**: Use `FAST_IO_SET(pin)` and `FAST_IO_CLR(pin)` for register-level access.
- **Bank Operations**: Use `FAST_IO_GET_BANK0()` or `FAST_IO_SET_BATCH(0, mask)` to read or write all 32 pins of a bank simultaneously.

### Hardware Efficiency
- **Full Resolution**: Joystick powered by 3.3V to match ESP32 ADC reference.
- **Zero-Latency Filtering**: 0.1µF capacitors recommended for hardware noise suppression.