#ifndef LINEOS_GDT_H
#define LINEOS_GDT_H

#include <stdint.h>

#define SEL_KCODE 0x08
#define SEL_KDATA 0x10
#define SEL_UDATA 0x1B
#define SEL_UCODE 0x23
#define SEL_TSS   0x28

void gdt_init(void);
void gdt_set_kernel_stack(uint64_t rsp0);

#endif
