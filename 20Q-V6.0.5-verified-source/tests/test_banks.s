.section .rodata
.globl bank_data
.p2align 4
bank_data:
.incbin "full/banks.bin"
.section .note.GNU-stack,"",@progbits
