#include "HardwareUtil.h"

// Minimal freestanding runtime. These are compiler ABI helpers, implemented
// locally rather than linked from libc, libstdc++ or libgcc/compiler-rt.
extern "C" void* memset(void* dst, int c, size_t n) {
    auto* p = static_cast<unsigned char*>(dst);
    while (n--) *p++ = static_cast<unsigned char>(c);
    return dst;
}
extern "C" void* memcpy(void* dst, const void* src, size_t n) {
    auto* d = static_cast<unsigned char*>(dst);
    auto* s = static_cast<const unsigned char*>(src);
    while (n--) *d++ = *s++;
    return dst;
}
extern "C" void __aeabi_memcpy(void* d,const void* s,size_t n) { memcpy(d,s,n); }
extern "C" void __aeabi_memcpy4(void* d,const void* s,size_t n) { memcpy(d,s,n); }
extern "C" void __aeabi_memcpy8(void* d,const void* s,size_t n) { memcpy(d,s,n); }
extern "C" void __aeabi_memclr(void* d,size_t n) { memset(d,0,n); }
extern "C" void __aeabi_memclr4(void* d,size_t n) { memset(d,0,n); }
extern "C" void __aeabi_memclr8(void* d,size_t n) { memset(d,0,n); }
extern "C" void __aeabi_memset(void* d,size_t n,int c) { memset(d,c,n); }
extern "C" void __aeabi_memset4(void* d,size_t n,int c) { memset(d,c,n); }
extern "C" void __aeabi_memset8(void* d,size_t n,int c) { memset(d,c,n); }

// Division with a 32-bit remainder. No '/' or '%' (would recurse into ABI).
extern "C" uint32_t __aeabi_uidiv(uint32_t n, uint32_t d) {
    if (!d) return 0;
    uint32_t q = 0, r = 0;
    for (int i=31; i>=0; --i) {
        bool carry = (r >> 31) != 0;
        r = (r << 1) | ((n >> i) & 1u);
        if (carry || r >= d) { r -= d; q |= 1u << i; }
    }
    return q;
}
// Signed division may be emitted for ordinary int arithmetic.
extern "C" int32_t __aeabi_idiv(int32_t n, int32_t d) {
    uint32_t a = n < 0 ? 0u - uint32_t(n) : uint32_t(n);
    uint32_t b = d < 0 ? 0u - uint32_t(d) : uint32_t(d);
    uint32_t q = __aeabi_uidiv(a,b);
    return static_cast<int32_t>((n < 0) != (d < 0) ? 0u-q : q);
}
using Init = void (*)();
extern "C" Init __init_array_start[], __init_array_end[];
int main();
extern "C" [[noreturn]] void runtime_start() {
    HardwareUtil::init();
    for (auto* p = __init_array_start; p != __init_array_end; ++p) (*p)();
    main();
    for (;;) {}
}
