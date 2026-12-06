#include "MenuApp.h"

int main() {
    HardwareUtil::debug("Pico OS bare-metal startup\r\n");
#if OLED_TEST
    Oled display;
    while (!display.init()) {
        HardwareUtil::debug("OLED init failed; I2C abort=0x");
        HardwareUtil::debug_hex(HardwareUtil::i2c_last_abort());
        HardwareUtil::debug("\r\n");
        HardwareUtil::my_sleep_ms(1000);
    }
    HardwareUtil::debug("OLED ready at 0x");
    HardwareUtil::debug_hex(display.get_address());
    HardwareUtil::debug("\r\n");
    // All pixels on then a striped pattern, then text. No IR receiver required.
    display.cmd(0xa5);
    HardwareUtil::my_sleep_ms(500);
    display.cmd(0xa4);
    uint8_t stripe[128];
    for (unsigned i=0;i<128;++i) stripe[i]=(i & 8) ? 0xff : 0;
    for (unsigned page=0;page<8;++page) {
        if (display.set_cursor(0,page)) display.data(stripe,sizeof(stripe));
    }
    HardwareUtil::my_sleep_ms(1000);
    display.clear();
    Font::center_print(display,1,"PICO OS");
    Font::center_print(display,3,"OLED TEST OK");
    Font::center_print(display,5,"NO PICO SDK");
    for (;;) {}
#else
    MenuApp menuApp;
    menuApp.run();
#endif
}
