// The file made by pack.py, inside the program.
    .data
    .balign 4
    .globl filePack
filePack:
    .incbin "files.pack"
#ifdef __ELF__
    .section .note.GNU-stack, "", %progbits
#endif
