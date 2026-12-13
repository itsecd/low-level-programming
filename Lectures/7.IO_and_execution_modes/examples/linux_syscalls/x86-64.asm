; https://www.chromium.org/chromium-os/developer-library/reference/linux-constants/syscalls/#x86_64-64-bit

section .rodata
str: db "Hello world!",13,10, 0
str_end: db 0 ; use to compute string length

section .text
global main

main:
    xor edi,edi ; fd=0 - write to stdout
    lea rsi, [str] ; what to write
    mov rdx, (str_end - str) ; size of string (you can substract labels, bc. they are just constants)
    mov eax, 1     ; system call 1 - write
    syscall
    ret