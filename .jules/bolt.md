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

## 2025-03-24 - Hardware-Accelerated Byte Swapping for LCD Performance
**Learning:**
- Most LCD controllers (like the ST7789) expect 16-bit color data in big-endian format (MSB first), while the ESP32 is little-endian.
- Manual bit-shifting (e.g., `(v >> 8) | (v << 8)`) to swap bytes is inefficient in high-frequency loops and can become a bottleneck when pushing large frame buffers.
- The `__builtin_bswap16()` intrinsic is recognized by the compiler and maps to a single, highly efficient assembly instruction on the ESP32 (Xtensa or RISC-V), significantly reducing CPU cycles per pixel.

**Action:**
- Use `LCD_SWAP16(v)` for all 16-bit color conversions to maximize display throughput.
- Document hardware wiring changes (e.g., matching ADC power to VCC) to prevent signal clipping and maintain data integrity without software-side compensation.

## 2025-03-25 - 32-bit Batching for Pixel and GPIO Operations
**Learning:**
- Processing display data in 32-bit chunks (`LCD_SWAP32`) instead of 16-bit chunks halves the number of bitwise operations and memory accesses when preparing large frame buffers for DMA.
- Reading/Writing entire GPIO banks via a single register access (`FAST_IO_GET_BANK0`, `FAST_IO_SET_BATCH`) is the theoretical maximum performance for I/O, as it updates or polls 32 pins in the same amount of time a standard API takes for one.

**Action:**
- Use `LCD_SWAP32(v)` when preparing DMA buffers to process two pixels at a time.
- Prefer bank-level register access when state needs to be synchronized across multiple pins simultaneously.

## 2025-03-26 - Optimized Byte Swapping via Compiler Builtins
**Learning:**
- Manual 32-bit byte swapping using bitwise masks and shifts (e.g., `((v & 0xFF00FF00UL) >> 8) | ((v & 0x00FF00FFUL) << 8)`) is less efficient than using compiler builtins like `__builtin_bswap32`.
- By combining `__builtin_bswap32` with a 16-bit rotation (`>> 16 | << 16`), we can achieve the same "swap bytes within halves" effect with significantly fewer instructions (from ~6 instructions to ~2 on many architectures).
- Normalizing GPIO input macros to return 0 or 1 using the double-bang (`!!`) operator improves the reliability of boolean logic in high-frequency polling loops.

**Action:**
- Prefer compiler builtins for endianness conversion and other low-level bit manipulations to leverage hardware-specific optimizations.
- Always normalize boolean outputs from register-level macros to prevent unexpected behavior when values are used in conditional expressions.
