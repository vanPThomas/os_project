#include "IrRemote.h"

IrRemote::IrRemote(uint32_t pin, uint32_t timeout_ms)
    : _pin(pin), _timeout_ms(timeout_ms)
{
    HardwareUtil::init_input_pin_with_pullup(_pin);
}

IrButton IrRemote::getButton()
{
    uint8_t raw = readRawButtonId();
    if (raw == 0)
    {
        return IrButton::NONE;
    }

    // Direct cast + lookup — very efficient
    switch (raw)
    {
        case static_cast<uint8_t>(IrButton::BUTTON_0):   return IrButton::BUTTON_0;
        case static_cast<uint8_t>(IrButton::BUTTON_1):   return IrButton::BUTTON_1;
        case static_cast<uint8_t>(IrButton::BUTTON_2):   return IrButton::BUTTON_2;
        case static_cast<uint8_t>(IrButton::BUTTON_3):   return IrButton::BUTTON_3;
        case static_cast<uint8_t>(IrButton::BUTTON_4):   return IrButton::BUTTON_4;
        case static_cast<uint8_t>(IrButton::BUTTON_5):   return IrButton::BUTTON_5;
        case static_cast<uint8_t>(IrButton::BUTTON_6):   return IrButton::BUTTON_6;
        case static_cast<uint8_t>(IrButton::BUTTON_7):   return IrButton::BUTTON_7;
        case static_cast<uint8_t>(IrButton::BUTTON_8):   return IrButton::BUTTON_8;
        case static_cast<uint8_t>(IrButton::BUTTON_9):   return IrButton::BUTTON_9;
        case static_cast<uint8_t>(IrButton::BUTTON_UP):    return IrButton::BUTTON_UP;
        case static_cast<uint8_t>(IrButton::BUTTON_DOWN):  return IrButton::BUTTON_DOWN;
        case static_cast<uint8_t>(IrButton::BUTTON_LEFT):  return IrButton::BUTTON_LEFT;
        case static_cast<uint8_t>(IrButton::BUTTON_RIGHT): return IrButton::BUTTON_RIGHT;
        case static_cast<uint8_t>(IrButton::BUTTON_OK):    return IrButton::BUTTON_OK;
        case static_cast<uint8_t>(IrButton::BUTTON_LIST):  return IrButton::BUTTON_LIST;
        case static_cast<uint8_t>(IrButton::BUTTON_BACK):  return IrButton::BUTTON_BACK;
        default:                                           return IrButton::UNKNOWN;
    }
}

uint8_t IrRemote::readRawButtonId()
{
    // Measure bounded pulses, rejecting truncated frames or a stuck IR pin.
    auto pulse = [this](bool level, uint32_t max_us, uint32_t& width) {
        const uint64_t start = HardwareUtil::get_current_us();
        while (HardwareUtil::read_gpio(_pin) == level) {
            if (HardwareUtil::get_current_us() - start > max_us) return false;
        }
        width = static_cast<uint32_t>(HardwareUtil::get_current_us() - start);
        return true;
    };
    uint32_t width;
    if (!pulse(true, _timeout_ms * 1000u, width)) return 0;
    if (!pulse(false, 11000, width) || width < 7500) return 0;
    if (!pulse(true, 5500, width) || width < 3500) return 0;
    uint32_t code = 0;
    for (unsigned i=0;i<32;++i) {
        if (!pulse(false, 850, width) || width < 350) return 0;
        if (!pulse(true, 2100, width)) return 0;
        if (width >= 1200 && width <= 2100) code |= 1u << i;
        else if (width < 300 || width > 900) return 0;
    }
    // NEC transmits address, inverse address, command, inverse command, LSB first.
    const uint8_t addr = code, inv_addr = code >> 8;
    const uint8_t cmd = code >> 16, inv_cmd = code >> 24;
    if (uint8_t(addr ^ inv_addr) == 0xff && uint8_t(cmd ^ inv_cmd) == 0xff) return cmd;
    return 0;
}
