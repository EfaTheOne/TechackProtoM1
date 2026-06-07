## 2026-05-24 - Hardware Polling Inlining and APB Store Overlapping
**Learning:**
- **Polling Inlining**: Simple hardware status polling functions (e.g., `is_joystick_pressed`) that consist of a single `EXTUI`-optimized register read should be defined as `static inline` in headers. This eliminates the 10-15 cycle function call overhead, which is significant when polling at high frequencies in the application's main loop.
- **Clock/Reset Initialization Optimization**: When configuring peripheral clocks and reset bits via the `DPORT` registers, using a local base pointer and small immediate offsets allows the compiler to use narrow `S32I.N` instructions. This reduces the initialization footprint and instruction cache pressure.
- **APB Store Overlapping**: Synchronizing global driver state variables (like `current_mosi_dlen`) immediately after starting an SPI transaction allows the slow APB bus store to be completed while the CPU is otherwise waiting for the SPI hardware. This effectively "hides" the memory latency of the global synchronization behind the hardware I/O time.

**Action:**
- Define simple, single-register hardware polling helpers as `static inline` in driver headers.
- Use local base pointers and immediate indexing for peripheral initialization to enable instruction narrowing.
- Explicitly reorder global state updates to occur between SPI transaction start and the final hardware busy-wait loop.

## 2026-06-12 - SPI Burst State Tracking and IOMUX Performance
**Learning:**
- **Local State Tracking**: Using a local `burst_active` flag instead of an `unaligned_active` flag allows for more comprehensive tracking of the hardware's busy state. This enables skipping redundant APB status reads (`spi[0]`) in the tail-burst and finalization paths when no transaction was actually started.
- **IOMUX Routing**: For high-speed peripherals like VSPI, routing signals via the IOMUX (Function 1) instead of the GPIO Matrix is critical for performance. It bypasses several cycles of internal synchronization logic, reducing signal jitter and improving timing margins at high clock frequencies.

**Action:**
- Implement a single `burst_active` flag to manage SPI hardware lifecycle and avoid unnecessary APB reads.
- Always configure IOMUX registers (`0x3FF49000`) for performance-critical SPI pins in `lcd_init`.
