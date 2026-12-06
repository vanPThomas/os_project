/* Executed from SRAM by the RP2040 mask ROM after it reads and checks boot2.
 * ROM has already connected the flash, exited continuous-read mode, and
 * flushed XIP cache. Use its documented CX routine to enable standard 03h
 * serial XIP; no linked bootloader/library, no vendor SDK source required.
 */
.syntax unified
.cpu cortex-m0plus
.thumb
.section .boot2,"ax",%progbits
.global boot2
.thumb_func
boot2:
    cpsid i
    movs r2, #0x18
    ldrh r2, [r2]        /* ROM table lookup function pointer */
    movs r0, #0x14
    ldrh r0, [r0]        /* ROM function table pointer */
    ldr r1, =0x5843      /* 'C', 'X': flash_enter_cmd_xip */
    blx r2
    cmp r0, #0
    beq 1f
    blx r0
    ldr r0, =0x10000100  /* vector table immediately after boot2 */
    ldr r1, =0xe000ed08  /* SCB VTOR */
    str r0, [r1]
    dsb
    isb
    ldmia r0!, {r1, r2}
    msr msp, r1
    bx r2
1:  b 1b
.ltorg
