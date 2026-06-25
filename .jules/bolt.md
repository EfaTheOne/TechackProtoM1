## 2026-05-24 - Hardware Polling Inlining and APB Store Overlapping
**Learning:**
- **Polling Inlining**: Simple hardware status polling functions (e.g., `is_joystick_pressed`) that consist of a single `EXTUI`-optimized register read should be defined as `static inline` in headers. This eliminates the 10-15 cycle function call overhead, which is significant when polling at high frequencies in the application's main loop.
- **Clock/Reset Initialization Optimization**: When configuring peripheral clocks and reset bits via the `DPORT` registers, using a local base pointer and small immediate offsets allows the compiler to use narrow `S32I.N` instructions. This reduces the initialization footprint and instruction cache pressure.
- **APB Store Overlapping**: Synchronizing global driver state variables (like `current_mosi_dlen`) immediately after starting an SPI transaction allows the slow APB bus store to be completed while the CPU is otherwise waiting for the SPI hardware. This effectively "hides" the memory latency of the global synchronization behind the hardware I/O time.

**Action:**
- Define simple, single-register hardware polling helpers as `static inline` in driver headers.
- Use local base pointers and immediate indexing for peripheral initialization to enable instruction narrowing.
- Explicitly reorder global state updates to occur between SPI transaction start and the final hardware busy-wait loop.

## 2026-06-20 - SPI Transaction Tracking and IOMUX Signal Integrity
**Learning:**
- **Redundant Polling**: Using a `burst_active` flag to track whether an SPI transaction is currently in progress allows the driver to skip expensive APB bus reads of peripheral status registers (e.g., `SPI_CMD_REG`) when no transaction has been started.
- **CPU/IO Overlap**: Moving CPU-side calculations (like SPI bit-length `tail_bits`) and global state synchronization (`current_mosi_dlen`) to occur after starting an SPI transaction but before the final busy-wait loop effectively hides the instruction and memory latency behind the hardware transmission time.
- **Signal Integrity**: For high-frequency SPI (40MHz+), boosting the IOMUX drive strength to 40mA (bits 11:10 = 3) and enabling the bypass clock bit (31) is critical for reliable communication and maximum throughput.

**Action:**
- Implement state flags to track peripheral activity and avoid redundant hardware status polling.
- Proactively move non-dependent CPU logic into the "shadow" of active hardware transactions.
- Always configure IOMUX drive strength and clock bypass for high-performance SPI peripherals.

## 2026-06-25 - IOMUX Function Selection and CS Conflict
**Learning:**
- **IOMUX vs. GPIO Matrix**: When routing SPI via IOMUX (Function 1) for performance, the peripheral hardware takes exclusive control of the pins. If manual transaction wrapping (toggling CS via GPIO registers) is required, the CS pin MUST be configured as Function 3 (GPIO) in the IOMUX. Otherwise, the VSPI hardware's internal CS logic will override any manual `GPIO_OUT_W1TS/C` operations.
- **VSPI Base Address Accuracy**: The VSPI (SPI3) peripheral on ESP32 is mapped to `0x3FF65000`, not `0x3FF43000` (which is HSPI/SPI2). Using the correct base is essential for high-performance direct register access.

**Action:**
- Ensure control pins like CS are set to Function 3 (GPIO) when bypassing the GPIO Matrix for SPI CLK/MOSI signals.
- Double-check peripheral base addresses against technical documentation when implementing direct register access.
