// Host-only protocol test. No host libraries are linked into the firmware.
#include "Oled.h"
#include <cassert>
#include <vector>
#include <initializer_list>
struct Write { uint8_t address; std::vector<uint8_t> bytes; };
static std::vector<Write> writes;
static int fail_after = -1;
static uint8_t responding = 0x3c;
namespace HardwareUtil {
    bool i2c_bare_init(uint32_t s) { return s == 100000; }
    void set_pin_function_i2c(uint32_t) {}
    void set_pin_pullup_enabled(uint32_t) {}
    void my_sleep_ms(uint32_t) {}
    int i2c_bare_write(uint8_t a,const uint8_t* p,size_t n) {
        writes.push_back({a, {p,p+n}});
        if (a != responding || (fail_after >= 0 && int(writes.size()) > fail_after)) return -3;
        return int(n);
    }
}
static bool contains(std::initializer_list<uint8_t> sequence) {
    for (const auto& w:writes) {
        for (size_t i=0;i+sequence.size()<=w.bytes.size();++i) {
            size_t j=i; bool match=true;
            for (auto v:sequence) if (w.bytes[j++]!=v) match=false;
            if (match) return true;
        }
    }
    return false;
}
int main() {
    for (uint16_t ram: {128,132}) {
        writes.clear(); responding=0x3d;
        Oled d(4,5,100000,0x3c,128,64,ram);
        assert(d.init()); assert(d.get_address()==0x3d);
        assert(writes[0].address==0x3c && writes[1].address==0x3d);
        assert(contains({0xad,0x8b}) == (ram==132));
        assert(contains({0x8d,0x14}) == (ram==128));
        assert(contains({0x20,0x02}) == (ram==128));
        assert(writes.back().bytes == std::vector<uint8_t>({0,0xaf}));
        unsigned pages=0;
        for (const auto& w:writes) if (w.bytes[0]==0x40) {
            assert(w.bytes.size()==size_t(ram+1));
            for (size_t i=1;i<w.bytes.size();++i) assert(!w.bytes[i]);
            ++pages;
        }
        assert(pages==8);
        assert(d.set_cursor(0,7));
        assert(writes.back().bytes == std::vector<uint8_t>({0,0xb7,uint8_t(ram==132?2:0),0x10}));
        assert(!d.set_cursor(128,0)); assert(!d.set_cursor(0,8));
    }
    responding=0xff; writes.clear(); Oled absent; assert(!absent.init()); assert(writes.size()==2);
    responding=0x3c; writes.clear(); fail_after=2; Oled broken; assert(!broken.init());
}
