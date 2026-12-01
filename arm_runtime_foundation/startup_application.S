.syntax unified
.cpu cortex-m3
.thumb

.section .isr_vector, "a", %progbits
.global vector_table

vector_table:
    .word __StackTop
    .word Reset_Handler
    .rept 14
    .word Default_Handler
    .endr

.section .text.Reset_Handler, "ax", %progbits
.thumb_func
.global Reset_Handler

Reset_Handler:

    /* Copy initialized data from code memory into RAM. */
    ldr r0, =_sidata
    ldr r1, =_sdata
    ldr r2, =_edata

copy_data:
    cmp r1, r2
    bcs clear_bss_start
    ldrb r3, [r0]
    strb r3, [r1]
    adds r0, r0, #1
    adds r1, r1, #1
    b copy_data

    /* Clear zero-initialized global/static variables. */
clear_bss_start:
    ldr r1, =_sbss
    ldr r2, =_ebss
    movs r3, #0

clear_bss:
    cmp r1, r2
    bcs call_main
    strb r3, [r1]
    adds r1, r1, #1
    b clear_bss

    /* Start the C application. */
call_main:
    bl main

halt:
    b halt

.thumb_func
Default_Handler:
    b Default_Handler
