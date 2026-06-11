## 2026-05-24 - Hardware Polling Inlining and APB Store Overlapping
**Learning:**
- **Polling Inlining**: Simple hardware status polling functions (e.g., `is_joystick_pressed`) that consist of a single `EXTUI`-optimized register read should be defined as `static inline` in headers. This eliminates the 10-15 cycle function call overhead, which is significant when polling at high frequencies in the application's main loop.
- **Clock/Reset Initialization Optimization**: When configuring peripheral clocks and reset bits via the `DPORT` registers, using a local base pointer and small immediate offsets allows the compiler to use narrow `S32I.N` instructions. This reduces the initialization footprint and instruction cache pressure.
- **APB Store Overlapping**: Synchronizing global driver state variables (like `current_mosi_dlen`) immediately after starting an SPI transaction allows the slow APB bus store to be completed while the CPU is otherwise waiting for the SPI hardware. This effectively "hides" the memory latency of the global synchronization behind the hardware I/O time.

**Action:**
- Define simple, single-register hardware polling helpers as `static inline` in driver headers.
- Use local base pointers and immediate indexing for peripheral initialization to enable instruction narrowing.
- Explicitly reorder global state updates to occur between SPI transaction start and the final hardware busy-wait loop.

## 2026-06-05 - Driver State Tracking and Symbolic Offsets
**Learning:**
- **Driver State Tracking**: In complex I/O drivers with multiple exit paths (like unaligned starts or variable tail bursts), using a local `burst_active` flag to track the hardware's busy state is more efficient than polling the hardware status register. It eliminates redundant APB bus reads when the peripheral is guaranteed to be idle.
- **Symbolic Offsets**: Using named constants for register offsets (e.g., `SPI_CMD_OFF`) within array-indexed access (e.g., `spi[SPI_CMD_OFF]`) maintains the performance benefit of Xtensa's 16-bit narrow instructions (`S32I.N`) while significantly improving code readability and maintainability compared to magic numbers.

**Action:**
- Use a `burst_active` flag to guard hardware status polling in pipelined drivers.
- Replace magic number register indices with symbolic offsets in high-performance drivers to balance speed with maintainability.
