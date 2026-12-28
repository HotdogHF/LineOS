#ifndef LINEOS_SYSCALL_H
#define LINEOS_SYSCALL_H

#include <stdint.h>

void syscall_init(void);
__attribute__((noreturn)) void enter_ring3(uint64_t rip, uint64_t rsp, uint64_t arg0, uint64_t arg1, uint64_t arg2, uint64_t arg3);

#endif
