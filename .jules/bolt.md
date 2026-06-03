## 2026-05-24 - Hardware Polling Inlining and APB Store Overlapping
**Learning:**
- **Polling Inlining**: Simple hardware status polling functions (e.g., `is_joystick_pressed`) that consist of a single `EXTUI`-optimized register read should be defined as `static inline` in headers. This eliminates the 10-15 cycle function call overhead, which is significant when polling at high frequencies in the application's main loop.
- **Clock/Reset Initialization Optimization**: When configuring peripheral clocks and reset bits via the `DPORT` registers, using a local base pointer and small immediate offsets allows the compiler to use narrow `S32I.N` instructions. This reduces the initialization footprint and instruction cache pressure.
- **APB Store Overlapping**: Synchronizing global driver state variables (like `current_mosi_dlen`) immediately after starting an SPI transaction allows the slow APB bus store to be completed while the CPU is otherwise waiting for the SPI hardware. This effectively "hides" the memory latency of the global synchronization behind the hardware I/O time.

**Action:**
- Define simple, single-register hardware polling helpers as `static inline` in driver headers.
- Use local base pointers and immediate indexing for peripheral initialization to enable instruction narrowing.
- Explicitly reorder global state updates to occur between SPI transaction start and the final hardware busy-wait loop.

## 2026-05-24 - Hardware State Tracking to Reduce APB Read Overhead
**Learning:**
- **Hardware State Tracking**: In high-throughput drivers like `lcd_write_pixels`, using a local CPU flag (e.g., `burst_active`) to track the hardware's busy state is significantly more efficient than repeatedly polling hardware registers (e.g., `spi[0] & spi_usr`). An APB bus read can take dozens of cycles, whereas a local flag check is near-instant. By only polling the hardware when the flag confirms a transaction was actually started, we eliminate redundant bus transactions on idle paths (like skipping the wait for the tail-burst if no burst was ever started).

**Action:**
- Implement local boolean flags in pipelined I/O loops to track hardware transaction status.
- Use these flags to gate expensive hardware status register reads, ensuring the CPU only stalls on the APB bus when necessary.
