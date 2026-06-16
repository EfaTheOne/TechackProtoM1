## 2026-05-24 - Hardware Polling Inlining and APB Store Overlapping
**Learning:**
- **Polling Inlining**: Simple hardware status polling functions (e.g., `is_joystick_pressed`) that consist of a single `EXTUI`-optimized register read should be defined as `static inline` in headers. This eliminates the 10-15 cycle function call overhead, which is significant when polling at high frequencies in the application's main loop.
- **Clock/Reset Initialization Optimization**: When configuring peripheral clocks and reset bits via the `DPORT` registers, using a local base pointer and small immediate offsets allows the compiler to use narrow `S32I.N` instructions. This reduces the initialization footprint and instruction cache pressure.
- **APB Store Overlapping**: Synchronizing global driver state variables (like `current_mosi_dlen`) immediately after starting an SPI transaction allows the slow APB bus store to be completed while the CPU is otherwise waiting for the SPI hardware. This effectively "hides" the memory latency of the global synchronization behind the hardware I/O time.

**Action:**
- Define simple, single-register hardware polling helpers as `static inline` in driver headers.
- Use local base pointers and immediate indexing for peripheral initialization to enable instruction narrowing.
- Explicitly reorder global state updates to occur between SPI transaction start and the final hardware busy-wait loop.

## 2026-06-08 - VSPI Initialization and IOMUX Drive Strength
**Learning:**
- **Peripheral Bit Correction**: On ESP32, bit 3 in `DPORT_PERI_CLK_EN_REG` and `DPORT_PERI_RST_EN_REG` corresponds to VSPI (SPI3), while bit 2 is for HSPI (SPI2). Using the wrong bit prevents peripheral access.
- **IOMUX Drive Strength**: Setting bits 11:10 of the IOMUX register to `3` (40mA) provides maximum drive strength, which is critical for maintaining signal integrity at high SPI frequencies (40MHz+).
- **Narrow Instruction Constraints**: The Xtensa `S32I.N` instruction requires offsets <= 60 bytes. To use it for SPI FIFO writes (offset 0x80), a base pointer must be established at the start of the FIFO buffer.

**Action:**
- Verify peripheral-to-bit mapping against the ESP32 Technical Reference Manual (Bit 3 for VSPI).
- Increase IOMUX drive strength for high-frequency clock and data signals to improve rise/fall times.
- Offset local FIFO pointers to keep register access within the 60-byte limit for narrow instruction selection.
