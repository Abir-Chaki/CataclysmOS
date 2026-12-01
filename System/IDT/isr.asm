[BITS 32]
section .text

extern isr_handler

; Macro for exceptions WITHOUT an automatic error code pushed by the CPU
%macro ISR_NOERRCODE 1
global isr%1
isr%1:
    cli
    push dword 0            ; Push random error code for uniform stack structure
    push dword %1            ; Push interrupt vector number
    jmp isr_common_stub
%endmacro

; Macro for exceptions WITH an automatic error code pushed by the CPU
%macro ISR_ERRCODE 1
global isr%1
isr%1:
    cli
    ; CPU already pushed error code onto stack
    push dword %1            ; Push interrupt vector number
    jmp isr_common_stub
%endmacro

; Define CPU Exception Vectors 0 to 31
ISR_NOERRCODE 0
ISR_NOERRCODE 1
ISR_NOERRCODE 2
ISR_NOERRCODE 3
ISR_NOERRCODE 4
ISR_NOERRCODE 5
ISR_NOERRCODE 6
ISR_NOERRCODE 7
ISR_ERRCODE   8
ISR_NOERRCODE 9
ISR_ERRCODE   10
ISR_ERRCODE   11
ISR_ERRCODE   12
ISR_ERRCODE   13
ISR_ERRCODE   14
ISR_NOERRCODE 15
ISR_NOERRCODE 16
ISR_ERRCODE   17
ISR_NOERRCODE 18
ISR_NOERRCODE 19
ISR_NOERRCODE 20
ISR_NOERRCODE 21
ISR_NOERRCODE 22
ISR_NOERRCODE 23
ISR_NOERRCODE 24
ISR_NOERRCODE 25
ISR_NOERRCODE 26
ISR_NOERRCODE 27
ISR_NOERRCODE 28
ISR_NOERRCODE 29
ISR_ERRCODE   30
ISR_NOERRCODE 31

; Define Hardware IRQ Vectors 32 to 47
%macro IRQ 2
global irq%1
irq%1:
    cli
    push dword 0            ; Hardware IRQs dont push an error code — random for uniform frame
    push dword %2            ; Interrupt vector number (32 + IRQ number)
    jmp isr_common_stub
%endmacro

IRQ 0,  32
IRQ 1,  33
IRQ 2,  34
IRQ 3,  35
IRQ 4,  36
IRQ 5,  37
IRQ 6,  38
IRQ 7,  39
IRQ 8,  40
IRQ 9,  41
IRQ 10, 42
IRQ 11, 43
IRQ 12, 44
IRQ 13, 45
IRQ 14, 46
IRQ 15, 47

; Common assembly bridge to save CPU state and jump into C++
isr_common_stub:
    pusha                   ; Save EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI

    mov ax, ds              ; Save original Data Segment
    push eax

    mov ax, 0x10            ; Switch to Kernel Data Segment Descriptor (0x10)
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    push esp                ; <--- PUSH POINTER TO REGISTERS STRUCT (1st argument)
    call isr_handler        ; Call high-level C++ panic/handler function
    add esp, 4               ; <--- CLEAN UP ARGUMENT

    pop eax                 ; Restore original Data Segment
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    popa                    ; Restore general registers
    add esp, 8               ; Clean up vector number and error code off stack
    iretd                   ; Return from interrupt