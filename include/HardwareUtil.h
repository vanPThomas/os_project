#pragma once
#include <stdint.h>
#include <stddef.h>

namespace HardwareUtil {
    void init();
    uint64_t get_current_us();
    void my_sleep_ms(uint32_t millisec);
    uint64_t get_boot_offset_us();
    void set_pin_function_sio(uint32_t pin);
    void set_pin_function_i2c(uint32_t pin);
    void set_pin_as_input(uint32_t pin);
    void set_pin_pullup_enabled(uint32_t pin);
    void init_input_pin_with_pullup(uint32_t pin);
    inline bool read_gpio(uint32_t pin) {
        return pin < 30 && (*reinterpret_cast<volatile uint32_t*>(0xd0000004u) & (1u << pin));
    }
    bool i2c_bare_init(uint32_t speed_hz);
    // Complete STOP-terminated write; returns byte count or a negative error.
    int i2c_bare_write(uint8_t addr, const uint8_t* buf, size_t len);
    uint32_t i2c_last_abort();
    void debug(const char* text);
    void debug_hex(uint32_t value);
}
