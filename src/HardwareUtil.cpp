#include "HardwareUtil.h"

namespace {
constexpr uintptr_t RESETS = 0x4000c000, CLOCKS = 0x40008000, XOSC = 0x40024000;
constexpr uintptr_t WATCHDOG = 0x40058000, TIMER = 0x40054000;
constexpr uintptr_t IO = 0x40014000, PADS = 0x4001c000, SIO = 0xd0000000;
constexpr uintptr_t I2C = 0x40044000, UART = 0x40034000;
constexpr uint32_t I2C_RESET = 1u << 3;
constexpr uint32_t ABORT = 1u << 6, STOP = 1u << 9;
constexpr uint32_t TIMEOUT_US = 50000;
uint32_t abort_source = 0;
uint32_t i2c_speed = 100000;
bool i2c_ready = false;
uint64_t boot_offset = 0;
inline volatile uint32_t& reg(uintptr_t a) { return *reinterpret_cast<volatile uint32_t*>(a); }
inline uint32_t micros32() { return reg(TIMER + 0x28); }
void release_reset(uint32_t mask) {
    reg(RESETS + 0x3000) = mask; // atomic CLR alias
    while ((reg(RESETS + 8) & mask) != mask) {}
}
void function(uint32_t pin, uint32_t f) {
    if (pin >= 30) return;
    reg(PADS + 4 + 4*pin) = (reg(PADS + 4 + 4*pin) | (1u << 6)) & ~(1u << 7);
    reg(IO + 4 + 8*pin) = f;
}
bool timed_out(uint32_t start) { return uint32_t(micros32() - start) >= TIMEOUT_US; }
bool enable_i2c(bool on) {
    reg(I2C + 0x6c) = on ? 1u : 0u;
    uint32_t start = micros32();
    while (bool(reg(I2C + 0x9c) & 1) != on) {
        if (timed_out(start)) return false;
    }
    return true;
}
int fail_i2c(int code) {
    abort_source = reg(I2C + 0x80);
    // Reset flushes the TX FIFO and clears any stuck internal state.
    HardwareUtil::i2c_bare_init(i2c_speed);
    return code;
}
}

void HardwareUtil::init() {
    // Conservative 12 MHz crystal clock, no PLLs and no SDK assumptions.
    reg(CLOCKS + 0x78) = 0; // disable clock resuscitation
    reg(CLOCKS + 0x3c) = 0; // clk_sys <- clk_ref
    while (!(reg(CLOCKS + 0x44) & 1)) {}
    reg(XOSC + 0x0c) = 47; // startup delay, approx. 1 ms at 12 MHz
    reg(XOSC) = 0x00fabaa0; // ENABLE=0xfab, FREQ_RANGE=0xaa0 (1-15 MHz)
    while (!(reg(XOSC + 4) & (1u << 31))) {}
    reg(CLOCKS + 0x34) = 1u << 8; // clk_ref DIV=1
    reg(CLOCKS + 0x30) = 2; // clk_ref <- XOSC
    while (!(reg(CLOCKS + 0x38) & 4)) {}
    reg(CLOCKS + 0x40) = 1u << 8; // clk_sys DIV=1
    reg(CLOCKS + 0x48) = 1u << 11; // clk_peri enable, AUXSRC=clk_sys
    release_reset((1u<<5) | (1u<<8) | (1u<<21) | (1u<<22));
    reg(WATCHDOG + 0x2c) = (1u<<9) | 12u; // one tick per microsecond
    while (!(reg(WATCHDOG + 0x2c) & (1u<<10))) {}
    boot_offset = get_current_us();
    // Optional 3.3 V UART TX on GP0, 115200 8N1. No USB runtime or CYW43 driver.
    function(0, 2);
    reg(UART + 0x30) = 0;
    reg(UART + 0x24) = 6;
    reg(UART + 0x28) = 33;
    reg(UART + 0x2c) = (3u<<5) | (1u<<4);
    reg(UART + 0x30) = (1u<<8) | 1u;
}
uint64_t HardwareUtil::get_current_us() {
    uint32_t hi, lo;
    do { hi = reg(TIMER + 0x24); lo = micros32(); } while (hi != reg(TIMER + 0x24));
    return (uint64_t(hi) << 32) | lo;
}
void HardwareUtil::my_sleep_ms(uint32_t ms) {
    while (ms--) {
        const uint32_t start = micros32();
        while (uint32_t(micros32() - start) < 1000u) {}
    }
}
uint64_t HardwareUtil::get_boot_offset_us() { return boot_offset; }
void HardwareUtil::set_pin_function_sio(uint32_t pin) { function(pin, 5); }
void HardwareUtil::set_pin_function_i2c(uint32_t pin) { function(pin, 3); }
void HardwareUtil::set_pin_as_input(uint32_t pin) {
    if (pin < 30) reg(SIO + 0x28) = 1u << pin;
}
void HardwareUtil::set_pin_pullup_enabled(uint32_t pin) {
    if (pin < 30) reg(PADS + 4 + 4*pin) = (reg(PADS + 4 + 4*pin) | 0x4au) & ~0x84u;
}
void HardwareUtil::init_input_pin_with_pullup(uint32_t pin) {
    set_pin_as_input(pin); set_pin_function_sio(pin); set_pin_pullup_enabled(pin);
}
bool HardwareUtil::i2c_bare_init(uint32_t speed_hz) {
    i2c_ready = false;
    if (speed_hz != 100000 && speed_hz != 400000) return false;
    i2c_speed = speed_hz;
    reg(RESETS + 0x2000) = I2C_RESET;
    release_reset(I2C_RESET);
    if (!enable_i2c(false)) return false;
    const bool fast = speed_hz == 400000;
    // Master only, 7-bit addressing, restart enabled, slave disabled.
    reg(I2C + 0x00) = 1u | ((fast ? 2u : 1u)<<1) | (1u<<5) | (1u<<6);
    // Counts for the known 12 MHz peripheral clock. Conservative high/low times.
    reg(I2C + 0x14) = 57; reg(I2C + 0x18) = 60; // standard mode
    reg(I2C + 0x1c) = 12; reg(I2C + 0x20) = 17; // fast mode
    reg(I2C + 0x7c) = 4; // SDA TX hold ~333 ns
    reg(I2C + 0xa0) = 1; // FS spike suppression, one clock
    reg(I2C + 0x30) = 0; // polling, no interrupts
    i2c_ready = true;
    return true; // target is set while disabled before each transfer
}
int HardwareUtil::i2c_bare_write(uint8_t addr, const uint8_t* buf, size_t len) {
    if (!len) return 0;
    if (!i2c_ready || !buf || addr > 0x7f || len > 256) return -1;
    abort_source = 0;
    if (!enable_i2c(false)) return fail_i2c(-2);
    reg(I2C + 0x04) = addr;
    (void)static_cast<uint32_t>(reg(I2C + 0x40)); // read-to-clear interrupts
    if (!enable_i2c(true)) return fail_i2c(-2);
    const uint32_t start = micros32();
    for (size_t i = 0; i < len; ++i) {
        while (!(reg(I2C + 0x70) & (1u<<1))) {
            if (reg(I2C + 0x34) & ABORT) return fail_i2c(-3);
            if (timed_out(start)) return fail_i2c(-2);
        }
        if (reg(I2C + 0x34) & ABORT) return fail_i2c(-3);
        reg(I2C + 0x10) = buf[i] | (i+1 == len ? (1u<<9) : 0u);
    }
    // STOP, not FIFO-empty, establishes that the transaction completed.
    for (;;) {
        const uint32_t status = reg(I2C + 0x34);
        if (status & ABORT) return fail_i2c(-3);
        if (status & STOP) break;
        if (timed_out(start)) return fail_i2c(-2);
    }
    (void)static_cast<uint32_t>(reg(I2C + 0x60));
    if (reg(I2C + 0x34) & ABORT) return fail_i2c(-3);
    return static_cast<int>(len);
}
uint32_t HardwareUtil::i2c_last_abort() { return abort_source; }
void HardwareUtil::debug(const char* s) {
    while (*s) {
        while (reg(UART + 0x18) & (1u<<5)) {}
        reg(UART) = static_cast<uint8_t>(*s++);
    }
}
void HardwareUtil::debug_hex(uint32_t v) {
    char buf[9];
    const char* digits = "0123456789ABCDEF";
    for (int i=7;i>=0;--i) { buf[i]=digits[v & 15u]; v >>= 4; }
    buf[8]=0; debug(buf);
}
