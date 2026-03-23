## 2025-03-19 - ESP32 Hardware Performance Optimization (ADC & SPI)
**Learning:**
- Powering an analog joystick with 5V on an ESP32 (3.3V ADC) clips the signal above ~66% of its range, wasting 1/3rd of the potential resolution. Matching sensor power to the ADC reference (3.3V) restores full 12-bit dynamic range.
- Hardware-based noise filtering (0.1µF capacitors) on analog inputs significantly reduces the need for CPU-intensive software filters (e.g., moving averages), saving cycles during main loop execution.
- Using the ESP32's IOMUX-routed VSPI pins (IO 18, 23, 5) allows for 80MHz SPI clock speeds, whereas non-IOMUX (GPIO matrix) pins are limited to 26.6MHz.

**Action:**
- Always ensure analog input peripherals are powered from the MCU's ADC reference rail (3.3V for ESP32) for maximum resolution and to avoid clipping.
- Prioritize IOMUX-routed pins for high-speed peripherals like LCD displays to enable maximum hardware performance.
- Recommend DMA for display updates to offload CPU during large data transfers.

## 2025-03-21 - Multi-bank GPIO & Atomic Batching
**Learning:**
- ESP32 GPIOs are split into two banks: Bank 0 (0-31) and Bank 1 (32-39). Standard register-level access (W1TS/W1TC) requires selecting the correct register (e.g., `GPIO_OUT1_W1TS_REG` for pins >= 32).
- Atomic batching: When multiple pins share the same action (e.g., setting both CS and DC low) and are in the same bank, they can be updated in a single register write. This reduces overhead by 50% for that operation.

**Action:**
- Use constant-optimized macros to handle GPIO bank selection automatically at compile time.
- Implement batch operations for common signal combinations (like starting an LCD command) to minimize I/O cycles.

## 2025-03-22 - Sub-microsecond Pin Polling
**Learning:**
- Register-level GPIO input reading (via `GPIO_IN_REG` and `GPIO_IN1_REG`) bypasses the overhead of high-level API functions like `digitalRead()`.
- Polling inputs in tight loops (e.g., checking joystick switch state) is significantly faster (sub-microsecond) when using direct register access, as it eliminates function call overhead and safety checks that are redundant for known pin configurations.

**Action:**
- Use `FAST_IO_GET(pin)` or specific helpers like `JOY_SW_GET()` for polling time-critical inputs.
- Always implement bank selection for GPIO reading to support pins 32-39.

## 2025-03-23 - Minimizing Redundant I/O in State Machines
**Learning:**
- In high-frequency peripherals like LCDs, state changes (e.g., Command Mode to Data Mode) often involve multiple pins, but some (like Chip Select) may already be in the desired state.
- Standard "start transaction" macros often redundantly write to pins like CS, which consumes unnecessary CPU cycles and bus bandwidth.
- Providing granular, single-pin toggle macros (`LCD_SET_DATA_MODE`) alongside batch macros (`LCD_START_DATA`) allows the developer to choose the most efficient path based on the current peripheral state.

**Action:**
- Identify redundant I/O writes in high-frequency loops by tracking peripheral state.
- Offer lightweight, single-write alternatives to multi-pin batch operations for state transitions within an active transaction.
