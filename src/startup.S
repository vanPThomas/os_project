.syntax unified
.cpu cortex-m0plus
.thumb
.section .vectors,"a",%progbits
.word __stack_top
.word Reset_Handler
.rept 46
.word Default_Handler
.endr
.section .text.Reset_Handler,"ax",%progbits
.global Reset_Handler
.thumb_func
Reset_Handler:
    cpsid i
    ldr r0, =__data_load
    ldr r1, =__data_start
    ldr r2, =__data_end
1:  cmp r1, r2
    bhs 2f
    ldmia r0!, {r3}
    stmia r1!, {r3}
    b 1b
2:  ldr r1, =__bss_start
    ldr r2, =__bss_end
    movs r3, #0
3:  cmp r1, r2
    bhs 4f
    stmia r1!, {r3}
    b 3b
4:  bl runtime_start
    b Default_Handler
.global Default_Handler
.thumb_func
Default_Handler:
    b Default_Handler
.ltorg

/* AAPCS divmod returns quotient in r0, remainder in r1. */
.section .text.__aeabi_uidivmod,"ax",%progbits
.global __aeabi_uidivmod
.thumb_func
__aeabi_uidivmod:
    push {r4,r5,r6,lr}
    mov r4,r0
    mov r5,r1
    bl __aeabi_uidiv
    mov r1,r0
    muls r1,r5,r1
    subs r1,r4,r1
    pop {r4,r5,r6,pc}
.section .text.__aeabi_idivmod,"ax",%progbits
.global __aeabi_idivmod
.thumb_func
__aeabi_idivmod:
    push {r4,r5,r6,lr}
    mov r4,r0
    mov r5,r1
    bl __aeabi_idiv
    mov r1,r0
    muls r1,r5,r1
    subs r1,r4,r1
    pop {r4,r5,r6,pc}
