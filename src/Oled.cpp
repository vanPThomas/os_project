#include "Oled.h"

Oled::Oled(uint32_t sda_pin, uint32_t scl_pin, uint32_t speed_hz, uint8_t addr,
           uint16_t width, uint16_t height, uint16_t ram_width)
    : sda_pin_(sda_pin), scl_pin_(scl_pin), speed_hz_(speed_hz), addr_(addr),
      width_(width), height_(height), ram_width_(ram_width), pages_(height/8) {}

bool Oled::init() {
    // GP4/5 etc. are I2C0; GP0 is reserved for UART diagnostics.
    if (sda_pin_ == 0 || sda_pin_ > 28 || scl_pin_ != sda_pin_ + 1 || sda_pin_ % 4 != 0 ||
        width_ != 128 || height_ != 64 || (ram_width_ != 128 && ram_width_ != 132)) return false;
    if (!HardwareUtil::i2c_bare_init(speed_hz_)) return false;
    HardwareUtil::set_pin_function_i2c(sda_pin_);
    HardwareUtil::set_pin_function_i2c(scl_pin_);
    HardwareUtil::set_pin_pullup_enabled(sda_pin_);
    HardwareUtil::set_pin_pullup_enabled(scl_pin_);
    HardwareUtil::my_sleep_ms(200);
    // Probe with display-off, a safe command on both controllers. Try other common address.
    if (!cmd(0xae)) {
        addr_ = addr_ == 0x3c ? 0x3d : 0x3c;
        if (!cmd(0xae)) return false;
    }
    return init_sequence() && clear() && cmd(0xaf);
}
bool Oled::init_sequence() {
    // Command + parameter are sent in the same I2C transaction.
    const uint8_t common[] = {0xae,0xd5,0x80,0xa8,static_cast<uint8_t>(height_-1),
                              0xd3,0x00,0x40,0xa1,0xc8,0xda,0x12,0x81,0xcf};
    const uint8_t sh1106[] = {0xad,0x8b,0x32,0xd9,0x22,0xdb,0x40,0xa4,0xa6};
    const uint8_t ssd1306[] = {0x8d,0x14,0x20,0x02,0xd9,0xf1,0xdb,0x40,0xa4,0xa6};
    if (!commands(common,sizeof(common))) return false;
    if (!(ram_width_ == 132 ? commands(sh1106,sizeof(sh1106)) : commands(ssd1306,sizeof(ssd1306)))) return false;
    HardwareUtil::my_sleep_ms(100);
    return true;
}
bool Oled::write_blocking(const uint8_t* buf,size_t len) {
    return HardwareUtil::i2c_bare_write(addr_,buf,len) == static_cast<int>(len);
}
bool Oled::commands(const uint8_t* buf,size_t len) {
    if (len > 32) return false;
    uint8_t packet[33]; packet[0] = 0x00;
    for (size_t i=0;i<len;++i) packet[i+1]=buf[i];
    return write_blocking(packet,len+1);
}
bool Oled::cmd(uint8_t c) { return commands(&c,1); }
bool Oled::data(const uint8_t* buf,size_t len) {
    if (len > 132) return false;
    uint8_t packet[133]; packet[0]=0x40;
    for (size_t i=0;i<len;++i) packet[i+1]=buf[i];
    return write_blocking(packet,len+1);
}
bool Oled::raw_cursor(uint8_t col,uint8_t page) {
    if (col >= ram_width_ || page >= pages_) return false;
    const uint8_t c[] = {static_cast<uint8_t>(0xb0 | page),static_cast<uint8_t>(col & 15),
                         static_cast<uint8_t>(0x10 | (col >> 4))};
    return commands(c,sizeof(c));
}
bool Oled::set_cursor(uint8_t col,uint8_t page) {
    if (col >= width_) return false;
    return raw_cursor(static_cast<uint8_t>(col+(ram_width_-width_)/2),page);
}
bool Oled::clear() {
    uint8_t zeros[132] = {};
    for (uint8_t page=0;page<pages_;++page) {
        if (!raw_cursor(0,page) || !data(zeros,ram_width_)) return false;
    }
    return true;
}
void Oled::set_contrast(uint8_t level) { const uint8_t c[]={0x81,level}; commands(c,2); }
void Oled::invert(bool on) { cmd(on ? 0xa7 : 0xa6); }
void Oled::display_on(bool on) { cmd(on ? 0xaf : 0xae); }
void Oled::draw_byte(uint8_t col,uint8_t page,uint8_t byte) { if (set_cursor(col,page)) data(&byte,1); }
