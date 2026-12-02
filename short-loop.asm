section .rodata
    msg db "Hello, World", 10
    msglen equ $ - msg
section .text
    global _start
_start:
    mov rbx, 5
print_loop:
    mov rax, 1
    mov rdi, 1
    mov rsi, msg
    mov rdx, msglen
    syscall
    dec rbx
    jnz print_loop
    mov rax, 60
    xor rdi, rdi
    syscall
