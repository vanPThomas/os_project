#include "MenuApp.h"

namespace {
// Convert elapsed microseconds to seconds without a 64-bit division runtime.
uint32_t seconds_from_us(uint64_t us) {
    uint32_t r=0, q=0;
    for (int bit=63;bit>=0;--bit) {
        // Split halves so the compiler never needs a variable 64-bit shift.
        uint32_t half = bit >= 32 ? static_cast<uint32_t>(us >> 32) : static_cast<uint32_t>(us);
        r = (r<<1) | ((half >> (bit & 31)) & 1u);
        q <<= 1;
        if (r >= 1000000u) { r -= 1000000u; q |= 1u; }
    }
    return q;
}
char* decimal(char* dst, uint32_t value, unsigned min_digits=1) {
    char reversed[10]; unsigned n=0;
    do { uint32_t q = value / 10u; reversed[n++] = char('0'+value-q*10u); value=q; }
    while (value);
    while (n<min_digits) reversed[n++]='0';
    while (n) *dst++=reversed[--n];
    *dst=0; return dst;
}
void format_time(char* dst, uint32_t seconds) {
    uint32_t minutes = seconds/60u;
    dst=decimal(dst,minutes/60u,2); *dst++=':';
    dst=decimal(dst,minutes%60u,2); *dst++=':';
    decimal(dst,seconds%60u,2);
}
void show_contrast(Oled& display, uint8_t contrast) {
    char buf[16] = "Level: ";
    decimal(buf+7, contrast);
    Font::center_print(display,3,"                     ");
    Font::center_print(display,3,buf);
}
}


MenuApp::MenuApp()
    : display(),
      remote(15)
{
    while (!display.init()) {
        HardwareUtil::debug("OLED init failed; I2C abort=0x");
        HardwareUtil::debug_hex(HardwareUtil::i2c_last_abort());
        HardwareUtil::debug("\r\n");
        HardwareUtil::my_sleep_ms(1000);
    }
    HardwareUtil::debug("OLED ready at 0x");
    HardwareUtil::debug_hex(display.get_address());
    HardwareUtil::debug("\r\n");
    boot_offset_us = HardwareUtil::get_boot_offset_us();
    display.clear();

    bootSequence();
    display.clear();
}

// Main loop 
void MenuApp::run()
{
    drawMenu();
    previousCursor = cursorLocation;
    menuNeedsRedraw = false;
    while (true)
    {
        IrButton btn = remote.getButton();

        // Handle navigation
        bool cursorMoved = false;
        if (btn != IrButton::NONE)
        {
            if (btn == IrButton::BUTTON_DOWN)
            {
                cursorLocation++;
                cursorMoved = true;
            }
            if (btn == IrButton::BUTTON_UP)
            {
                cursorLocation--;
                cursorMoved = true;
            }

            // Wrap around (1 to 6)
            if (cursorLocation < 1) cursorLocation = 6;
            if (cursorLocation > 6) cursorLocation = 1;


            // Handle selection (OK)
            if (btn == IrButton::BUTTON_OK)
            {
                okButtonPress();
            }
        }

        // Only redraw when needed
        if (menuNeedsRedraw || cursorMoved)
        {
            if (menuNeedsRedraw)
            {
                drawMenu();
            }

            // Erase old cursor
            if (cursorMoved && !menuNeedsRedraw)
            {
                Font::print(display, 1, previousCursor, " ");  // blank
            }

            // Draw new cursor
            Font::print(display, 1, cursorLocation, ">");

            previousCursor = cursorLocation;
            menuNeedsRedraw = false;
        }

        // The decoder polls with a bounded timeout.
        // Poll without an idle gap: NEC header is only 9 ms.
    }
}

// Change the Oled contrast
void MenuApp::printContrast()
{
    display.clear();
    Font::center_print(display, 1, "Contrast");
    show_contrast(display, contrast);
    Font::center_print(display, 5, "Up/Down to adjust");
    
    while (true) {
        IrButton btn = remote.getButton();
        if (btn == IrButton::BUTTON_UP)
        {
            contrast = contrast > 250 ? 255 : contrast + 5;
            display.set_contrast(contrast);
            show_contrast(display, contrast);
        }
        if (btn == IrButton::BUTTON_DOWN)
        {
            contrast = contrast < 5 ? 0 : contrast - 5;
            display.set_contrast(contrast);
            show_contrast(display, contrast);
        }
        if (btn == IrButton::BUTTON_OK || btn == IrButton::BUTTON_BACK)
        {
            menuNeedsRedraw = true;
            break;
        }
        // Poll without an idle gap: NEC header is only 9 ms.
    }
}

// Print how long the pico has been running
void MenuApp::printUptime()
{
    display.clear();
    char buf[32];
    uint64_t now = HardwareUtil::get_current_us();
    uint64_t uptime_us = now - boot_offset_us; // subtract boot offset in microseconds
    format_time(buf, seconds_from_us(uptime_us));
    Font::center_print(display, 1, "Uptime");
    Font::center_print(display, 3, buf);
    Font::center_print(display, 5, "Any key to exit");

    uint64_t last_update = HardwareUtil::get_current_us();
    while (true)
    {
        // Update every 5 seconds
        now = HardwareUtil::get_current_us();
        
        if (now - last_update >= 5000000ULL)   // 5 seconds in µs
        {
            uptime_us = now - boot_offset_us;
            format_time(buf, seconds_from_us(uptime_us));
            display.clear();
            Font::center_print(display, 1, "Uptime");
            Font::center_print(display, 3, buf);
            Font::center_print(display, 5, "Any key to exit");

            last_update = now;
        }

        // Exit on any button press
        if (remote.getButton() != IrButton::NONE)
        {
            menuNeedsRedraw = true;
            break;
        }
        // Poll without an idle gap: NEC header is only 9 ms.
    }
}

// Draw the OS menu on screen
void MenuApp::drawMenu()
{
    display.clear();
    for (int i = 0; i < itemCount; ++i) {
        Font::print(display, 3, i, menuItems[i]);
    }
    Font::print(display, 1, cursorLocation, ">");
}

// Fake boot sequence
void MenuApp::bootSequence()
{
    for (uint8_t i = 0; i < 4; ++i)
    {
        Font::print(display, 1, 4, "Booting.");
        HardwareUtil::my_sleep_ms(200);
        Font::print(display, 1, 4, "Booting..");
        HardwareUtil::my_sleep_ms(200);
        Font::print(display, 1, 4, "Booting...");
        HardwareUtil::my_sleep_ms(200);
        display.clear();
    }

    Font::center_print(display, 1, "PICO OS");
    Font::center_print(display, 3, PROJECT_VERSION);
    Font::center_print(display, 5, "PRESS ANY KEY");

    while (remote.getButton() == IrButton::NONE) {}
}

// Menu selection
void MenuApp::okButtonPress()
{
    const char* selected = "Selected!";
    switch (cursorLocation)
    {
        case 1: selected = "Option 1 chosen"; break;
        case 2:
        {
            printUptime();
            return;
        }
        case 3:
        {
            printContrast();
            return;
        }
        
        default: break;
    }
    display.clear();
    Font::center_print(display, 3, selected);
    HardwareUtil::my_sleep_ms(1500);              // show for 1.5 sec
    menuNeedsRedraw = true;         // force redraw menu after
}
