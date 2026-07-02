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

## 2026-06-28 - Instruction Narrowing and SPI Base Addresses
**Learning:**
- **Instruction Narrowing**: Using local base pointers to hardware registers (e.g., `volatile uint32_t * const fifo = &spi[SPI_W0_OFF]`) allows the compiler to use 16-bit narrow store instructions (`S32I.N`) on Xtensa, reducing code size and instruction cache pressure.
- **SPI Base Addresses**: On ESP32, HSPI (SPI2) is at `0x3FF42000` (or `0x3FF43000` for some variants) and VSPI (SPI3) is at `0x3FF60000`. Correct peripheral mapping is critical for driver functionality.
- **Redundant Store Elimination**: Wrapping global state updates in a conditional check (e.g., `if (current != local)`) prevents expensive APB bus writes when parameters remain constant between high-frequency calls.

**Action:**
- Use local pointers for hardware buffers to enable instruction density optimizations.
- Verify peripheral base addresses against the Technical Reference Manual during driver development.
- Cache global driver state locally and use conditional stores to minimize APB bus traffic.

## 2026-06-29 - IOMUX MCU_SEL and Pipelined Register Updates
**Learning:**
- **MCU_SEL Bitfield**: In ESP32 `IO_MUX_x_REG`, the `MCU_SEL` field is located at bits [4:2]. Writing `1` to the LSB of the register (bit 0) does NOT select Function 1; it must be `(1 << 2)`. Correct selection is vital for bypassing the GPIO matrix to achieve 40MHz+ signal integrity.
- **Pipelined Register Updates**: In high-throughput SPI loops, moving register updates (like `SPI_MOSI_DLEN_REG`) from the "busy-wait" phase to the "preparation" phase (before the wait) allows the APB bus transaction to overlap with the ongoing hardware transmission. This hides the ~1-2µs store latency.

**Action:**
- Always use `(func << 2)` when configuring `MCU_SEL` in ESP32 IOMUX registers.
- Move bit-length and other non-critical register updates to the start of the preparation block to overlap with hardware I/O.
