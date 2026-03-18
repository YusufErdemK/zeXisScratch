BITS 32

GLOBAL _start
EXTERN kmain

SECTION .multiboot
ALIGN 8
mb2_header:
    dd 0xE85250D6                ; Magic number (multiboot 2)
    dd 0                         ; Architecture 0 (protected mode i386)
    dd mb2_header_end - mb2_header ; Header length
    dd -(0xE85250D6 + 0 + (mb2_header_end - mb2_header)) ; Checksum

    ; Framebuffer tag (type 5) - request 1280x800 for Mac-like experience
    ALIGN 8
    dw 5                         ; type
    dw 0                         ; flags
    dd 20                        ; size
    dd 1280                      ; width
    dd 800                       ; height
    dd 32                        ; depth
    
    ; End tag (type 0)
    ALIGN 8
    dw 0                         ; type
    dw 0                         ; flags
    dd 8                         ; size
mb2_header_end:

SECTION .text
ALIGN 16
_start:
    cli
    ; GDT ve Stack kurulumu aynı kalsın...
    lgdt [gdt_desc]
    jmp 0x08:.cs_flush
.cs_flush:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, stack_top

    push ebx ; mb2_info_ptr
    push eax ; mb2_magic
    call kmain

.halt:
    cli
    hlt
    jmp .halt

SECTION .rodata
ALIGN 8
gdt:
    dq 0
    dq 0x00CF9A000000FFFF   ; code
    dq 0x00CF92000000FFFF   ; data
gdt_desc:
    dw gdt_end - gdt - 1
    dd gdt
gdt_end:

SECTION .bss
ALIGN 16
stack_bottom:
    resb 16384
stack_top: