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
    bl main

halt:
    b halt

.thumb_func
Default_Handler:
    b Default_Handler
