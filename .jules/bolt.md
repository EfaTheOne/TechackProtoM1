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

## 2026-07-05 - Correcting IOMUX Bitfields and SPI Byte Order
**Learning:**
- **IOMUX Bitfield Alignment**: On ESP32, the `MCU_SEL` (Function Select) bitfield in the `IO_MUX_x_REG` is at bits [4:2], and `FUN_IE` (Input Enable) is at bit 9. Incorrectly targeting these bits prevents selecting the direct hardware path (Function 1), which is essential for bypassing the GPIO matrix and achieving maximum SPI throughput.
- **SPI Byte Order Consistency**: For MSB-first SPI transmission using 32-bit registers and manual shifts (e.g., `data << 24`), the `SPI_WR_BYTE_ORDER` bit (bit 10) in `SPI_USER_REG` should be set to 1. On the Little-Endian ESP32, this ensures the hardware transmits starting from the MSB (bits 31-24) of the 32-bit registers first.

**Action:**
- Verify hardware register bitfield positions (e.g., `MCU_SEL` at [4:2]) against the Technical Reference Manual.
- Ensure `SPI_WR_BYTE_ORDER` is set to 1 when the driver logic expects MSB-first transmission from 32-bit registers to match manual bit-shifting.

## 2026-07-06 - Eliminating Redundant Global Reads on Hot Paths
**Learning:**
- **Global Variable Shadowing**: When tracking state using global variables (e.g., `current_mosi_dlen` for tracking SPI MOSI data length state), comparing the updated state against the original global variable value at the end of the transaction forces the compiler to emit a redundant global memory read. By capturing the global state once at function entry into a local variable/constant (e.g., `start_mosi_dlen`), and comparing the final state against that register-cached local variable, we completely eliminate the second global memory load from the compiled assembly. This reduces memory traffic and instruction count on hot paths.

**Action:**
- Capture global state variables into register-allocated local variables (`const uint32_t start_val = global_val;`) at the entry of performance-critical functions, and use the local copy for final state update comparisons.

## 2026-07-06 - Pipelining, Local Bitmask Caching, and Restrict Pointer Qualifiers
**Learning:**
- **Local Bitmask Caching**: Even simple pin mask generation such as `1UL << LCD_CS_PIN` introduces bit-shifting instructions or literal pool loads (`L32R`) if not cached. Caching these masks as local `const` register variables inside driver routines (like `lcd_write_cmd` and `lcd_write_data16`) completely bypasses runtime shifting.
- **Pipelined Alignment Assertions**: Pointer arithmetic can strip alignment attributes from tracked registers/pointers. In the tail-burst block of `lcd_write_pixels`, explicitly re-asserting alignment using `__builtin_assume_aligned(p32, 4)` ensures the compiler generates optimal 32-bit `L32I` instructions for the switch cases.
- **Alias Analysis with Restrict**: Local register mapping pointers (like `spi` or `gpio`) may alias with other memory accesses in complex loops. Applying `__restrict__` to these local base pointers gives the compiler full authorization to aggressively schedule registers and reorder memory stores.

**Action:**
- Cache constant pin masks locally in all high-frequency I/O toggling routines.
- Always re-assert alignment hints on pointers after performing arithmetic operations if they are subsequently used in high-performance blocks.
- Explicitly qualify local base pointers with `__restrict__` when targeting memory-mapped I/O peripherals.

## 2026-08-04 - Double Cache-Line Prefetching and Redundant Condition Elimination
**Learning:**
- **Double Cache-Line Prefetching**: Since Xtensa LX6 features 32-byte cache lines and each 32-pixel transaction transfers 64 bytes of data, prefetching only the starting pointer is insufficient as the second half of the batch remains uncached. To achieve zero-latency memory loads on hot paths, we must execute two prefetch operations (at `ptr` and `ptr + 32` char bytes) to fully warm the 64-byte cache block. Furthermore, prefetching the *next* batch immediately after advancing the pointer during loop setup (rather than only inside the loop) avoids startup cache-miss penalties.
- **Redundant Condition Elimination**: Tracking variables like `burst_active` are extremely useful for avoiding redundant APB reads during transaction setup, but can result in redundant checks on exit paths if not carefully traced. For any non-zero count, `burst_active` is mathematically guaranteed to be 1 by the end of `lcd_write_pixels`, allowing us to completely remove the conditional branch check before the final busy-wait loop.

**Action:**
- Proactively prefetch both 32-byte cache lines of a 64-byte aligned data structure when targeting high-performance loops.
- Perform rigorous trace analysis of local tracking flags to safely eliminate redundant conditional checks from final wait/exit blocks.

## 2026-07-05 - SPI Register Hardware Race Conditions and Negative Constant Shifts
**Learning:**
- **SPI Register Race Conditions**: Writing to SPI configuration registers (like `SPI_MOSI_DLEN_REG`) on ESP32 while a transaction is active will immediately alter the hardware state mid-transmission because these registers are not double-buffered. This results in data corruption or unexpected truncations. To prevent this, all configuration writes must be strictly positioned *after* verifying the SPI peripheral is idle (e.g., after the wait loop).
- **Negative Constant Shifts**: When a compile-time constant `pin < 32` is expanded in a generic macro containing `(pin - 32)`, the compiler's semantic analyzer evaluates the dead branch and warns about a negative shift count (e.g., `1UL << -30`). In strict builds with `-Werror`, this causes compile failures. Using a compile-time ternary guard `((pin) >= 32 ? (pin) - 32 : 0)` completely eliminates shift warnings and undefined behavior.

**Action:**
- Position all configuration register updates after ensuring the peripheral is idle via the busy-wait polling loop.
- Shield compile-time constant subtractions in shifting macros using ternary bounds checking.

## 2026-08-06 - Eliminating Redundant Rotations in Fast Paths
**Learning:**
- **Redundant Rotations**: For micro-drawing paths such as `count == 2`, loading pixels into individual 16-bit registers and combining them directly via `(p0 << 16) | p1` guarantees correct transmission order (MSB-first) and byte endianness. This is highly superior to combining them as `(p1 << 16) | p0` and calling `LCD_SWAP32` (which performs a redundant 16-bit rotate operation that rotates them back).
- **Instruction Reduction**: Bypassing the redundant `LCD_SWAP32` rotation on manually-shifted register pixels saves 2 shifts and 1 rotation, significantly reducing instruction footprint and pipeline cycles on the hot path.

**Action:**
- When manually merging independent 16-bit register values into 32-bit words for direct SPI transmission, always merge them directly in the target transmission order (e.g., `(p0 << 16) | p1`) instead of applying rotation-based swapping macros.
