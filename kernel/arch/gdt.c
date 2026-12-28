#include "gdt.h"

struct __attribute__((packed)) Gdtr {
    uint16_t limit;
    uint64_t base;
};

struct __attribute__((packed)) Tss64 {
    uint32_t reserved0;
    uint64_t rsp[3];
    uint64_t reserved1;
    uint64_t ist[7];
    uint64_t reserved2;
    uint16_t reserved3;
    uint16_t iopb;
};

static uint64_t gdt[7];
static struct Tss64 tss;

void gdt_set_kernel_stack(uint64_t rsp0) {
    tss.rsp[0] = rsp0;
}

void gdt_init(void) {
    uint64_t tss_base = (uint64_t)&tss;
    uint64_t tss_limit = sizeof(tss) - 1;
    tss.iopb = sizeof(tss);

    gdt[0] = 0;
    gdt[1] = 0x00AF9A000000FFFFULL; /* SEL_KCODE = 0x08 */
    gdt[2] = 0x00CF92000000FFFFULL; /* SEL_KDATA = 0x10 */
    gdt[3] = 0x00CFF2000000FFFFULL; /* SEL_UDATA = 0x18 (RPL 3 -> 0x1B) */
    gdt[4] = 0x00AFFA000000FFFFULL; /* SEL_UCODE = 0x20 (RPL 3 -> 0x23) */
    gdt[5] = (tss_limit & 0xFFFFULL)
           | ((tss_base & 0xFFFFFFULL) << 16)
           | (0x89ULL << 40)
           | (((tss_limit >> 16) & 0xFULL) << 48)
           | (((tss_base >> 24) & 0xFFULL) << 56);
    gdt[6] = tss_base >> 32;

    struct Gdtr gdtr = { sizeof(gdt) - 1, (uint64_t)gdt };
    __asm__ volatile (
        "lgdt %0\n"
        "pushq $0x08\n"
        "leaq 1f(%%rip), %%rax\n"
        "pushq %%rax\n"
        "lretq\n"
        "1:\n"
        "movw $0x10, %%ax\n"
        "movw %%ax, %%ds\n"
        "movw %%ax, %%es\n"
        "movw %%ax, %%ss\n"
        "movw $0x28, %%ax\n"
        "ltr %%ax\n"
        :
        : "m"(gdtr)
        : "rax", "memory"
    );
}
