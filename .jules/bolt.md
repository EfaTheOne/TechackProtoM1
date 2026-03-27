## 2026-03-27 - Single-Cycle Bit Extraction and Macro Safety
**Learning:**
- On the ESP32's Xtensa architecture, extracting a bit using a mask (e.g., `reg & (1 << pin)`) requires multiple instructions if the result needs normalization to a boolean 0 or 1. Using a bit-shift followed by an AND with 1 (e.g., `(reg >> pin) & 1`) is optimized by the compiler into a single `EXTUI` (Extract Unsigned Immediate) instruction, providing "free" normalization.
- Macros that evaluate arguments multiple times (e.g., `pin < 32 ? ... pin ... : ... pin ...`) are unsafe when passed expressions with side effects (like `p++`). Statement expressions (`__extension__ ({ ... })`) allow creating safe macros by capturing the argument in a local variable exactly once.

**Action:**
- Use `(reg >> pin) & 1` for single-bit GPIO input polling to leverage hardware bit extraction and automatic normalization.
- Wrap complex macros in statement expressions to ensure argument safety and prevent side-effect bugs in performance-critical code.
