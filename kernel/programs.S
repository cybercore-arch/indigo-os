.section .rodata
.macro program name
.balign 16
\name:
    .incbin "build/user/\name\().elf"
.endm

program mines
program paint
program notes
program about
program files
program settings

.global PROGRAMS
.balign 8
PROGRAMS:
    .quad mines, paint, notes, about, files, settings

.section .note.GNU-stack, "", @progbits
