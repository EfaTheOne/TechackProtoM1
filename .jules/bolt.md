## 2026-05-14 - Overlapping Configuration with Hardware Stalls
**Learning:**
- On the ESP32, APB register writes (like `SPI_MOSI_DLEN_REG`) and CPU arithmetic can be hidden behind mandatory hardware busy-wait loops. By reordering the "configuration preparation" (e.g., bit-length calculation) to occur immediately before the status poll, the CPU retires these instructions while it would otherwise be idling, effectively reducing the setup overhead of the subsequent transaction.
- Using `__builtin_expect` on the ESP32's Xtensa architecture significantly improves performance in high-frequency display drivers by reducing pipeline flush penalties for common paths (like bulk transfers) and avoiding redundant APB writes in configuration helpers.

**Action:**
- Reorder peripheral setup arithmetic to occur before hardware status polling.
- Apply branch hints to favor the "burst" and "non-redundant" paths in hot-path drivers.
