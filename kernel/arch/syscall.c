#include "syscall.h"
#include "gdt.h"
#include "../irp/sys.h"

#define MSR_EFER   0xC0000080U
#define MSR_STAR   0xC0000081U
#define MSR_LSTAR  0xC0000082U
#define MSR_SFMASK 0xC0000084U

static uint8_t kstack[16384] __attribute__((aligned(16)));
uint64_t kstack_top = 0;
uint64_t saved_user_rsp = 0;

static inline void wrmsr(uint32_t msr, uint64_t val) {
    uint32_t lo = (uint32_t)val;
    uint32_t hi = (uint32_t)(val >> 32);
    __asm__ volatile ("wrmsr" : : "c"(msr), "a"(lo), "d"(hi));
}

static inline uint64_t rdmsr(uint32_t msr) {
    uint32_t lo, hi;
    __asm__ volatile ("rdmsr" : "=a"(lo), "=d"(hi) : "c"(msr));
    return ((uint64_t)hi << 32) | lo;
}

void syscall_dispatch(uint64_t num, uint64_t a1, uint64_t a2, uint64_t a3) {
    if (num == 0) {
        sys_submit((char *)a1);
    } else if (num == 1) {
        sys_buf_write((uint32_t)a1, (const uint8_t *)a2, (size_t)a3);
    } else if (num == 2) {
        sys_buf_read((uint32_t)a1, (uint8_t *)a2, (size_t)a3);
    }
}

__attribute__((naked))
static void syscall_entry(void) {
    __asm__ volatile (
        "movq %rsp, saved_user_rsp(%rip)\n"
        "movq kstack_top(%rip), %rsp\n"
        "pushq saved_user_rsp(%rip)\n"
        "pushq %rcx\n"
        "pushq %r11\n"
        "movq %r10, %rcx\n"
        "call syscall_dispatch\n"
        "popq %r11\n"
        "popq %rcx\n"
        "popq %rsp\n"
        "sysretq\n"
    );
}

void syscall_init(void) {
    kstack_top = (uint64_t)(kstack + sizeof(kstack));
    gdt_set_kernel_stack(kstack_top);

    wrmsr(MSR_EFER, rdmsr(MSR_EFER) | 1ULL);
    /* STAR[47:32] = 0x08 (kcode), STAR[63:48] = 0x10 (sysret: ss=0x18|3, cs=0x20|3) */
    wrmsr(MSR_STAR, ((uint64_t)0x10 << 48) | ((uint64_t)0x08 << 32));
    wrmsr(MSR_LSTAR, (uint64_t)syscall_entry);
    wrmsr(MSR_SFMASK, 1ULL << 9);
}

__attribute__((noreturn))
void enter_ring3(uint64_t rip, uint64_t rsp, uint64_t arg0, uint64_t arg1, uint64_t arg2, uint64_t arg3) {
    register uint64_t r_rdi __asm__("rdi") = arg0;
    register uint64_t r_rsi __asm__("rsi") = arg1;
    register uint64_t r_rdx __asm__("rdx") = arg2;
    register uint64_t r_rcx __asm__("rcx") = arg3;
    __asm__ volatile (
        "movw $0x1B, %%ax\n"
        "movw %%ax, %%ds\n"
        "movw %%ax, %%es\n"
        "pushq $0x1B\n"
        "pushq %0\n"
        "pushfq\n"
        "popq %%rax\n"
        "andq $~(1ULL << 9), %%rax\n"
        "pushq %%rax\n"
        "pushq $0x23\n"
        "pushq %1\n"
        "iretq\n"
        :
        : "r"(rsp), "r"(rip), "r"(r_rdi), "r"(r_rsi), "r"(r_rdx), "r"(r_rcx)
        : "rax", "memory"
    );
    __builtin_unreachable();
}
