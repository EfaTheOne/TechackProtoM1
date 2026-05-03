## 2026-05-03 - Register-Level Pipelining and Literal Pool Optimization
**Learning:**
- Accessing ESP32 peripheral registers via absolute address macros (e.g., `REG_WRITE(SPI_CMD_REG, ...)`) forces the compiler to generate multiple `L32R` (Load 32-bit Literal) instructions to load each unique address into a register.
- **Optimization**: By defining a single local `volatile uint32_t * const spi` and `gpio` base pointer, subsequent accesses can be performed using "pointer + immediate offset" addressing modes (e.g., `spi[0] = ...`, `gpio[3] = ...`). This reduces literal pool size, decreases instruction count, and improves register allocation in tight loops.
- **Branch Prediction**: Using `__builtin_expect` for common paths (like aligned buffers or Bank 0 pins) allows the compiler to reorganize the code to keep the hot path "straight," reducing branch penalties on Xtensa.
- **Overlapping I/O with Stores**: In high-frequency SPI drivers, moving global state updates (like `current_mosi_dlen = dlen_cache`) just before the final hardware wait allows the CPU to perform the memory store while the SPI hardware is busy transmitting, effectively hiding the store latency.

**Action:**
- Use local constant base pointers for all peripheral register clusters in high-frequency functions.
- Use `__builtin_expect` for performance-critical conditional checks.
- Overlap CPU-side state synchronization with active hardware transfers.
