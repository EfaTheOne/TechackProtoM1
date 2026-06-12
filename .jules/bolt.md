## 2026-05-24 - Hardware Polling Inlining and APB Store Overlapping
**Learning:**
- **Polling Inlining**: Simple hardware status polling functions (e.g., `is_joystick_pressed`) that consist of a single `EXTUI`-optimized register read should be defined as `static inline` in headers. This eliminates the 10-15 cycle function call overhead, which is significant when polling at high frequencies in the application's main loop.
- **Clock/Reset Initialization Optimization**: When configuring peripheral clocks and reset bits via the `DPORT` registers, using a local base pointer and small immediate offsets allows the compiler to use narrow `S32I.N` instructions. This reduces the initialization footprint and instruction cache pressure.
- **APB Store Overlapping**: Synchronizing global driver state variables (like `current_mosi_dlen`) immediately after starting an SPI transaction allows the slow APB bus store to be completed while the CPU is otherwise waiting for the SPI hardware. This effectively "hides" the memory latency of the global synchronization behind the hardware I/O time.

**Action:**
- Define simple, single-register hardware polling helpers as `static inline` in driver headers.
- Use local base pointers and immediate indexing for peripheral initialization to enable instruction narrowing.
- Explicitly reorder global state updates to occur between SPI transaction start and the final hardware busy-wait loop.

## 2026-06-06 - LCD Throughput and APB Overhead Optimization
**Learning:**
- **Burst Active Tracking**: Using a local `burst_active` flag to track whether an SPI transaction is currently in flight allows the driver to skip redundant APB status register reads. This is especially effective before tail-bursts and in the final exit path, as it avoids unnecessary bus stalls when no hardware transaction was actually initiated (e.g., for small, aligned pixel updates that fit in a previous burst).
- **Redundant Polling Elimination**: Conditionalizing hardware status polling loops based on the `burst_active` state ensures the CPU only enters the expensive polling block when necessary, improving overall throughput for variable-length I/O operations.

**Action:**
- Implement a `burst_active` or similar state tracker in pipelined I/O drivers to minimize APB status register polling.
- Wrap all hardware busy-wait loops in conditional checks that verify if a transaction was actually started.
