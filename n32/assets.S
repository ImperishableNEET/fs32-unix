    .section .rodata.rk05,"a",@progbits
    .balign 4
    .globl disk_rom
disk_rom:
    .incbin "rk0.img"
disk_end:
    .balign 4
    .globl disk_bytes
disk_bytes:
    .word disk_end - disk_rom

    .section .rodata.licenses,"a",@progbits
    .incbin "notices.txt"
    .incbin "Caldera-license.pdf"
