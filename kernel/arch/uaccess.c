#include "uaccess.h"

#define PTE_PRESENT (1ULL << 0)
#define PTE_USER    (1ULL << 2)
#define PTE_HUGE    (1ULL << 7)
#define PTE_NX      (1ULL << 63)
#define PTE_ADDR    0x000FFFFFFFFFF000ULL

static void mark_user_page(uint64_t hhdm, uint64_t cr3, uint64_t vaddr) {
    uint64_t *pml4 = (uint64_t *)(hhdm + (cr3 & PTE_ADDR));
    uint64_t i4 = (vaddr >> 39) & 0x1FFULL;
    if (!(pml4[i4] & PTE_PRESENT)) return;
    pml4[i4] = (pml4[i4] | PTE_USER) & ~PTE_NX;

    uint64_t *pdpt = (uint64_t *)(hhdm + (pml4[i4] & PTE_ADDR));
    uint64_t i3 = (vaddr >> 30) & 0x1FFULL;
    if (!(pdpt[i3] & PTE_PRESENT)) return;
    pdpt[i3] = (pdpt[i3] | PTE_USER) & ~PTE_NX;
    if (pdpt[i3] & PTE_HUGE) return;

    uint64_t *pd = (uint64_t *)(hhdm + (pdpt[i3] & PTE_ADDR));
    uint64_t i2 = (vaddr >> 21) & 0x1FFULL;
    if (!(pd[i2] & PTE_PRESENT)) return;
    pd[i2] = (pd[i2] | PTE_USER) & ~PTE_NX;
    if (pd[i2] & PTE_HUGE) return;

    uint64_t *pt = (uint64_t *)(hhdm + (pd[i2] & PTE_ADDR));
    uint64_t i1 = (vaddr >> 12) & 0x1FFULL;
    if (pt[i1] & PTE_PRESENT) pt[i1] = (pt[i1] | PTE_USER) & ~PTE_NX;
}

void mark_user_range(uint64_t hhdm_offset, uint64_t start, size_t len) {
    uint64_t cr3;
    __asm__ volatile ("movq %%cr3, %0" : "=r"(cr3));
    uint64_t p = start & ~0xFFFULL;
    uint64_t end = start + len;
    while (p < end) {
        mark_user_page(hhdm_offset, cr3, p);
        p += 0x1000ULL;
    }
    __asm__ volatile ("movq %0, %%cr3" : : "r"(cr3) : "memory");
}
