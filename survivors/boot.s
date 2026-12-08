.syntax unified
.cpu arm7tdmi
.arm
.section .text.boot,"ax"
.global _start
_start:
    ldr r0, =0x04000130
    ldrh r1, [r0]
    tst r1, #0x300
    ldreq pc, =0x08000204
    msr cpsr_c, #0xDF
    ldr sp, =0x03007F00
    ldr r0, =0x04000208
    mov r1, #0
    strh r1, [r0]
    ldr r0, =0x04000204
    ldr r1, =0x4317
    strh r1, [r0]
    ldr r0, =__bss_start
    ldr r1, =__bss_end
    mov r2, #0
1:  cmp r0,r1
    strlo r2,[r0],#4
    blo 1b
    ldr r0, =game_main
    bx r0
.thumb
.thumb_func
.global __aeabi_idivmod
.global __aeabi_idiv
.global __aeabi_uidiv
.global __aeabi_uidivmod
.thumb_set __aeabi_uidivmod,__aeabi_idivmod
.thumb_set __aeabi_idiv,__aeabi_idivmod
.thumb_set __aeabi_uidiv,__aeabi_idivmod
__aeabi_idivmod:
    @ All callers in this prototype use nonnegative operands.
    movs r2,#0
    movs r3,#1
    cmp r1,#0
    beq 4f
2:  cmp r1,r0
    bhi 3f
    lsls r1,r1,#1
    lsls r3,r3,#1
    bne 2b
3:  lsrs r1,r1,#1
    lsrs r3,r3,#1
    beq 4f
    cmp r0,r1
    blo 3b
    subs r0,r0,r1
    orrs r2,r3
    b 3b
4:  movs r1,r0
    movs r0,r2
    bx lr
