## 2026-07-05 - IOMUX Direct Path and SPI Pipelining
**Learning:**
- **IOMUX Configuration**: Correct bitmasks for `IO_MUX_x_REG` on ESP32 are `FUN_IE` (bit 9), `FUN_DRV` (bits 11:10), and `MCU_SEL` (bits 4:2). Bypassing the GPIO Matrix (Function 1 for SPI) reduces signal latency and improves high-frequency stability.
- **Endianness Consistency**: Disabling `SPI_WR_BYTE_ORDER` in `SPI_USER_REG` is necessary when using 32-bit MSB-shifting logic (`data << 24`) for Big-Endian transmission.
- **Tail-Burst Pipelining**: Moving bit-length configuration (`SPI_MOSI_DLEN_REG`) before the hardware wait loop in tail-burst processing overlaps the APB store latency with the ongoing SPI transaction, further reducing total frame time.
- **Symbolic Register Offsets**: Using symbolic offsets instead of magic indices for peripheral array access improves maintainability while preserving the performance benefits of local base pointers and narrow `S32I.N` instructions.

**Action:**
- Always route high-speed SPI signals (CLK, MOSI) via IOMUX Function 1.
- Ensure SPI byte-order configuration matches CPU-side data alignment logic.
- Pipelining APB register writes behind hardware I/O transactions wherever possible.
- Avoid magic indices in hot-path register access by using symbolic offsets in headers.

## 2026-05-24 - Hardware Polling Inlining and APB Store Overlapping
**Learning:**
- **Polling Inlining**: Simple hardware status polling functions (e.g., `is_joystick_pressed`) that consist of a single `EXTUI`-optimized register read should be defined as `static inline` in headers. This eliminates the 10-15 cycle function call overhead, which is significant when polling at high frequencies in the application's main loop.
- **Clock/Reset Initialization Optimization**: When configuring peripheral clocks and reset bits via the `DPORT` registers, using a local base pointer and small immediate offsets allows the compiler to use narrow `S32I.N` instructions. This reduces the initialization footprint and instruction cache pressure.
- **APB Store Overlapping**: Synchronizing global driver state variables (like `current_mosi_dlen`) immediately after starting an SPI transaction allows the slow APB bus store to be completed while the CPU is otherwise waiting for the SPI hardware. This effectively "hides" the memory latency of the global synchronization behind the hardware I/O time.

**Action:**
- Define simple, single-register hardware polling helpers as `static inline` in driver headers.
- Use local base pointers and immediate indexing for peripheral initialization to enable instruction narrowing.
- Explicitly reorder global state updates to occur between SPI transaction start and the final hardware busy-wait loop.
