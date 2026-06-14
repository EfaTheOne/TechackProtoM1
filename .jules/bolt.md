## 2026-05-24 - Hardware Polling Inlining and APB Store Overlapping
**Learning:**
- **Polling Inlining**: Simple hardware status polling functions (e.g., `is_joystick_pressed`) that consist of a single `EXTUI`-optimized register read should be defined as `static inline` in headers. This eliminates the 10-15 cycle function call overhead, which is significant when polling at high frequencies in the application's main loop.
- **Clock/Reset Initialization Optimization**: When configuring peripheral clocks and reset bits via the `DPORT` registers, using a local base pointer and small immediate offsets allows the compiler to use narrow `S32I.N` instructions. This reduces the initialization footprint and instruction cache pressure.
- **APB Store Overlapping**: Synchronizing global driver state variables (like `current_mosi_dlen`) immediately after starting an SPI transaction allows the slow APB bus store to be completed while the CPU is otherwise waiting for the SPI hardware. This effectively "hides" the memory latency of the global synchronization behind the hardware I/O time.

**Action:**
- Define simple, single-register hardware polling helpers as `static inline` in driver headers.
- Use local base pointers and immediate indexing for peripheral initialization to enable instruction narrowing.
- Explicitly reorder global state updates to occur between SPI transaction start and the final hardware busy-wait loop.

## 2026-06-07 - IOMUX Routing and Register Maintainability
**Learning:**
- **IOMUX vs. GPIO Matrix**: Routing high-speed SPI signals (CLK, MOSI) via the ESP32 IOMUX instead of the GPIO Matrix reduces signal propagation delay and saves CPU cycles by bypassing the matrix synchronization logic.
- **Symbolic Register Offsets**: To satisfy maintainability requirements while keeping the performance gains of pointer-relative addressing, use named macros for array indices (e.g., `spi[SPI_W0_OFF]`). This preserves the compiler's ability to use narrow `S32I.N` instructions while improving readability.
- **Atomic Enablement**: Using `GPIO_ENABLE_W1TS_REG` instead of ORing `GPIO_ENABLE_REG` ensures atomic configuration and avoids potential race conditions or slow read-modify-write cycles.

**Action:**
- Route high-speed peripherals via IOMUX Function 1 when possible.
- Use named symbolic offsets for all pointer-relative register accesses.
- Prefer atomic "Write-1-To-Set/Clear" registers for all GPIO configuration and state changes.
