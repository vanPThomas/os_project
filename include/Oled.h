#pragma once
#include <stdint.h>
#include <stddef.h>
#include "HardwareUtil.h"

class Oled {
public:
    Oled(uint32_t sda_pin = 4, uint32_t scl_pin = 5, uint32_t speed_hz = OLED_SPEED,
         uint8_t addr = OLED_ADDRESS, uint16_t width = 128, uint16_t height = 64,
         uint16_t ram_width = OLED_RAM_WIDTH);
    ~Oled() = default;
    bool init();
    bool clear();
    void set_contrast(uint8_t level);
    void invert(bool on);
    void display_on(bool on);
    bool cmd(uint8_t cmd);
    bool data(const uint8_t* buf, size_t len);
    // Visible coordinates: driver applies the controller's RAM column offset.
    bool set_cursor(uint8_t col, uint8_t page);
    void draw_byte(uint8_t col, uint8_t page, uint8_t byte);
    uint16_t get_width() const { return width_; }
    uint16_t get_height() const { return height_; }
    uint8_t get_address() const { return addr_; }
private:
    uint32_t sda_pin_, scl_pin_, speed_hz_;
    uint8_t addr_;
    uint16_t width_, height_, ram_width_;
    uint8_t pages_;
    bool write_blocking(const uint8_t* buf, size_t len);
    bool init_sequence();
    bool commands(const uint8_t* buf, size_t len);
    bool raw_cursor(uint8_t col, uint8_t page);
};
