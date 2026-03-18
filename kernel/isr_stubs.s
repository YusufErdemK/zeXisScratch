.extern exception_handler
.extern irq_handler

.code32

.macro isr_stub_no_error num
.global isr_\num
isr_\num:
  pushl $0
  pushl $\num
  jmp isr_common_stub
.endm

.macro isr_stub_with_error num
.global isr_\num
isr_\num:
  pushl $\num
  jmp isr_common_stub
.endm

/* Exceptions 0-21 */
isr_stub_no_error 0
isr_stub_no_error 1
isr_stub_no_error 2
isr_stub_no_error 3
isr_stub_no_error 4
isr_stub_no_error 5
isr_stub_no_error 6
isr_stub_no_error 7
isr_stub_with_error 8
isr_stub_no_error 9
isr_stub_with_error 10
isr_stub_with_error 11
isr_stub_with_error 12
isr_stub_with_error 13
isr_stub_with_error 14
isr_stub_no_error 15
isr_stub_no_error 16
isr_stub_with_error 17
isr_stub_no_error 18
isr_stub_no_error 19
isr_stub_no_error 20
isr_stub_no_error 21

/* IRQ handlers (32+) */
.global isr_32
isr_32:
  pushl $0
  pushl $0
  jmp irq_common_stub

.global isr_33
isr_33:
  pushl $0
  pushl $1
  jmp irq_common_stub

isr_common_stub:
  pushl %eax
  pushl %ebx
  pushl %ecx
  pushl %edx
  pushl %esi
  pushl %edi
  pushl %ebp

  pushl 28(%esp)
  pushl 32(%esp)
  call exception_handler
  addl $8, %esp

  popl %ebp
  popl %edi
  popl %esi
  popl %edx
  popl %ecx
  popl %ebx
  popl %eax
  addl $8, %esp
  iret

irq_common_stub:
  pushl %eax
  pushl %ebx
  pushl %ecx
  pushl %edx
  pushl %esi
  pushl %edi
  pushl %ebp

  pushl 28(%esp)
  call irq_handler
  addl $4, %esp

  popl %ebp
  popl %edi
  popl %esi
  popl %edx
  popl %ecx
  popl %ebx
  popl %eax
  addl $8, %esp
  iret