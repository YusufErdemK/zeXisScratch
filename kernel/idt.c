#include "kernel/include/idt.h"
#include "kernel/include/io.h"
#include "kernel/include/serial.h"
#include "drivers/include/keyboard.h"
#include <string.h>

static idt_entry_t idt[256];

static void itoa_simple(int num, char* buf) {
  if (num == 0) { buf[0] = '0'; buf[1] = '\0'; return; }
  int neg = (num < 0);
  if (neg) num = -num;
  char tmp[32];
  int i = 0;
  while (num > 0) { tmp[i++] = '0' + (num % 10); num /= 10; }
  if (neg) buf[0] = '-', buf++;
  for (int j = i - 1; j >= 0; j--) *buf++ = tmp[j];
  *buf = '\0';
}

void idt_set_entry(int n, uint32_t handler, uint16_t selector, uint8_t type) {
  idt_entry_t* entry = &idt[n];
  entry->offset_low = (uint16_t)(handler & 0xFFFF);
  entry->offset_high = (uint16_t)((handler >> 16) & 0xFFFF);
  entry->selector = selector;
  entry->zero = 0;
  entry->type_attr = 0x80 | type;  /* Present bit + type */
}

/* PIC initialization */
void pic_init(void) {
  serial_puts("PIC:init\n");
  
  /* ICW1 - start initialization */
  outb(0x20, 0x11);  /* Master PIC */
  io_wait();
  outb(0xA0, 0x11);  /* Slave PIC */
  io_wait();
  
  /* ICW2 - set base vector */
  outb(0x21, 0x20);  /* Master: IRQ0-7 -> interrupts 32-39 */
  io_wait();
  outb(0xA1, 0x28);  /* Slave: IRQ8-15 -> interrupts 40-47 */
  io_wait();
  
  /* ICW3 - cascade mode */
  outb(0x21, 0x04);  /* Master has slave on IRQ2 */
  io_wait();
  outb(0xA1, 0x02);  /* Slave is on IRQ2 of master */
  io_wait();
  
  /* ICW4 - 8086 mode */
  outb(0x21, 0x01);
  io_wait();
  outb(0xA1, 0x01);
  io_wait();
  
  /* OCW1 - mask interrupts: only enable IRQ1 (keyboard) */
  outb(0x21, 0xFD);  /* Master: all disabled except IRQ1 */
  io_wait();
  outb(0xA1, 0xFF);  /* Slave: all disabled */
  io_wait();
  
  serial_puts("PIC:done\n");
}

void idt_init(void) {
  serial_puts("IDT:init start\n");
  memset(idt, 0, sizeof(idt));

  idt_set_entry(0, (uint32_t)isr_0, 0x08, IDT_TYPE_INTERRUPT);
  idt_set_entry(1, (uint32_t)isr_1, 0x08, IDT_TYPE_INTERRUPT);
  idt_set_entry(2, (uint32_t)isr_2, 0x08, IDT_TYPE_INTERRUPT);
  idt_set_entry(3, (uint32_t)isr_3, 0x08, IDT_TYPE_INTERRUPT);
  idt_set_entry(4, (uint32_t)isr_4, 0x08, IDT_TYPE_INTERRUPT);
  idt_set_entry(5, (uint32_t)isr_5, 0x08, IDT_TYPE_INTERRUPT);
  idt_set_entry(6, (uint32_t)isr_6, 0x08, IDT_TYPE_INTERRUPT);
  idt_set_entry(7, (uint32_t)isr_7, 0x08, IDT_TYPE_INTERRUPT);
  idt_set_entry(8, (uint32_t)isr_8, 0x08, IDT_TYPE_INTERRUPT);
  idt_set_entry(9, (uint32_t)isr_9, 0x08, IDT_TYPE_INTERRUPT);
  idt_set_entry(10, (uint32_t)isr_10, 0x08, IDT_TYPE_INTERRUPT);
  idt_set_entry(11, (uint32_t)isr_11, 0x08, IDT_TYPE_INTERRUPT);
  idt_set_entry(12, (uint32_t)isr_12, 0x08, IDT_TYPE_INTERRUPT);
  idt_set_entry(13, (uint32_t)isr_13, 0x08, IDT_TYPE_INTERRUPT);
  idt_set_entry(14, (uint32_t)isr_14, 0x08, IDT_TYPE_INTERRUPT);
  idt_set_entry(15, (uint32_t)isr_15, 0x08, IDT_TYPE_INTERRUPT);
  idt_set_entry(16, (uint32_t)isr_16, 0x08, IDT_TYPE_INTERRUPT);
  idt_set_entry(17, (uint32_t)isr_17, 0x08, IDT_TYPE_INTERRUPT);
  idt_set_entry(18, (uint32_t)isr_18, 0x08, IDT_TYPE_INTERRUPT);
  idt_set_entry(19, (uint32_t)isr_19, 0x08, IDT_TYPE_INTERRUPT);
  idt_set_entry(20, (uint32_t)isr_20, 0x08, IDT_TYPE_INTERRUPT);
  idt_set_entry(21, (uint32_t)isr_21, 0x08, IDT_TYPE_INTERRUPT);
  
  /* IRQ handlers */
  idt_set_entry(32, (uint32_t)isr_32, 0x08, IDT_TYPE_INTERRUPT);
  idt_set_entry(33, (uint32_t)isr_33, 0x08, IDT_TYPE_INTERRUPT);

  idtr_t idtr = {
    .limit = sizeof(idt) - 1,
    .base = (uint32_t)(uintptr_t)idt
  };

  serial_puts("IDT:lidt\n");
  __asm__ volatile("lidt %0" :: "m"(idtr));
  
  pic_init();
  
  serial_puts("IDT:done\n");
}

/* Exception handlers */
__attribute__((noreturn)) void exception_handler(int num, uint32_t err) {
  serial_puts("EXCEPTION ");
  char b[8];
  itoa_simple(num, b);
  serial_puts(b);
  serial_puts(" err=");
  serial_put_hex(err);
  serial_puts("\nHALT\n");
  for (;;) __asm__ volatile("hlt");
}

/* IRQ handlers */
void irq_handler(int irq_num) {
  if (irq_num == IRQ_KEYBOARD) {
    uint8_t scancode = inb(0x60);
    keyboard_handler(scancode);
  }
  
  /* Send EOI to PIC */
  outb(0x20, 0x20);
  if (irq_num >= 8) {
    outb(0xA0, 0x20);
  }
}