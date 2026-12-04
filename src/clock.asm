bits 64

section .data
align 8

global apic_debug_frame

apic_debug_frame:
    resq 5
	
section .text

global apic_timer_isr_stub
extern redux_clock_c_handler 

apic_timer_isr_stub:
    push rbp
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15

mov rbx, rsp
and rsp, -16
call redux_clock_c_handler
mov rsp, rbx

    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax
    pop rbp



push rax
mov rax, [rsp + 8]
mov [rel apic_debug_frame + 0], rax
mov rax, [rsp + 16]
mov [rel apic_debug_frame + 8], rax
mov rax, [rsp + 24]
mov [rel apic_debug_frame + 16], rax
mov rax, [rsp + 32]
mov [rel apic_debug_frame + 24], rax
mov rax, [rsp + 40]
mov [rel apic_debug_frame + 32], rax
pop rax

; so theres this weird thing where for some reason redux breaks under WHPX and this fixes it soooooooo
; TODO later fix this
cmp qword [rsp + 8], 0x23
jne .return
or qword [rsp + 32], 3
.return:
iretq