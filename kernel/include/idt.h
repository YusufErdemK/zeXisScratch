#pragma once

#include <stdint.h>

/* IDT Gate Types */
#define IDT_TYPE_INTERRUPT 0x0E
#define IDT_TYPE_TRAP      0x0F

/* IDT Descriptor (32-bit) */
typedef struct {
  uint16_t offset_low;
  uint16_t selector;
  uint8_t  zero;
  uint8_t  type_attr;
  uint16_t offset_high;
} __attribute__((packed)) idt_entry_t;

/* IDTR */
typedef struct {
  uint16_t limit;
  uint32_t base;
} __attribute__((packed)) idtr_t;

/* ISR stubs */
void isr_0(void);
void isr_1(void);
void isr_2(void);
void isr_3(void);
void isr_4(void);
void isr_5(void);
void isr_6(void);
void isr_7(void);
void isr_8(void);
void isr_9(void);
void isr_10(void);
void isr_11(void);
void isr_12(void);
void isr_13(void);
void isr_14(void);
void isr_15(void);
void isr_16(void);
void isr_17(void);
void isr_18(void);
void isr_19(void);
void isr_20(void);
void isr_21(void);
void isr_32(void);
void isr_33(void);

/* IRQ handlers */
#define IRQ_KEYBOARD 1
#define IRQ_MOUSE    12

void idt_init(void);
void idt_set_entry(int n, uint32_t handler, uint16_t selector, uint8_t type);
void pic_init(void);