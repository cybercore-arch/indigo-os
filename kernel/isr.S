// Входы в прерывания: сохраняем регистры и зовём interrupt_dispatch
.text
.altmacro

// для части исключений процессор сам кладёт код ошибки, для остальных кладём 0
.macro isr number
isr\number:
    .if !((\number == 8) || ((\number >= 10) && (\number <= 14)) || (\number == 17) || (\number == 21) || (\number == 29) || (\number == 30))
    pushq $0
    .endif
    pushq $\number
    jmp common
.endm

.set i, 0
.rept 48
    isr %i
    .set i, i + 1
.endr
isr 128
isr 129

common:
    pushq %rax
    pushq %rbx
    pushq %rcx
    pushq %rdx
    pushq %rsi
    pushq %rdi
    pushq %rbp
    pushq %r8
    pushq %r9
    pushq %r10
    pushq %r11
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    cld
    movq %rsp, %rdi
    call interrupt_dispatch
    movq %rax, %rsp             // здесь и происходит переключение задач
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %r11
    popq %r10
    popq %r9
    popq %r8
    popq %rbp
    popq %rdi
    popq %rsi
    popq %rdx
    popq %rcx
    popq %rbx
    popq %rax
    addq $16, %rsp
    iretq

.section .rodata
.global isr_table
.balign 8
isr_table:
.macro entry number
    .quad isr\number
.endm
.set i, 0
.rept 48
    entry %i
    .set i, i + 1
.endr
    entry 128
    entry 129

.section .note.GNU-stack, "", @progbits
