#ifndef LINEOS_ULIB_H
#define LINEOS_ULIB_H

#include <stdint.h>
#include <stddef.h>

#define IRP_LINE_LEN 64

static inline void u_syscall(uint64_t num, uint64_t a1, uint64_t a2, uint64_t a3) {
    register uint64_t rdi __asm__("rdi") = num;
    register uint64_t rsi __asm__("rsi") = a1;
    register uint64_t rdx __asm__("rdx") = a2;
    register uint64_t rcx_in __asm__("r10") = a3;
    __asm__ volatile (
        "syscall"
        : "+r"(rdi), "+r"(rsi), "+r"(rdx), "+r"(rcx_in)
        :
        : "rax", "rcx", "r8", "r9", "r11", "memory"
    );
}

static inline void u_submit(char line[IRP_LINE_LEN]) {
    u_syscall(0, (uint64_t)line, 0, 0);
}

static inline void u_buf_write(uint32_t buf_idx, const uint8_t *src, size_t n) {
    u_syscall(1, (uint64_t)buf_idx, (uint64_t)src, (uint64_t)n);
}

static inline void u_buf_read(uint32_t buf_idx, uint8_t *dst, size_t n) {
    u_syscall(2, (uint64_t)buf_idx, (uint64_t)dst, (uint64_t)n);
}

static inline size_t u_add_str(char *dst, size_t pos, const char *s) {
    while (*s && pos < IRP_LINE_LEN - 1) dst[pos++] = *s++;
    return pos;
}

static inline size_t u_add_u32(char *dst, size_t pos, uint32_t v) {
    char tmp[10];
    size_t n = 0;
    do {
        tmp[n++] = (char)('0' + (v % 10));
        v /= 10;
    } while (v > 0 && n < sizeof(tmp));
    while (n > 0 && pos < IRP_LINE_LEN - 1) dst[pos++] = tmp[--n];
    return pos;
}

static inline void u_make_irp(char line[IRP_LINE_LEN], uint32_t id, const char *op,
                              const char *target, uint32_t off, uint32_t buf, uint32_t len) {
    for (size_t i = 0; i < IRP_LINE_LEN - 1; i++) line[i] = ' ';
    line[IRP_LINE_LEN - 1] = '\n';

    size_t p = u_add_u32(line, 0, id);
    p = u_add_str(line, p, " ");
    p = u_add_str(line, p, op);
    p = u_add_str(line, p, " ");
    p = u_add_str(line, p, target);
    p = u_add_str(line, p, " @");
    p = u_add_u32(line, p, off);
    p = u_add_str(line, p, " buf");
    p = u_add_u32(line, p, buf);
    p = u_add_str(line, p, " +");
    p = u_add_u32(line, p, len);
    u_add_str(line, p, " -> pending");
}

static inline uint32_t u_done_len(const char line[IRP_LINE_LEN]) {
    size_t i = 0;
    while (i + 1 < IRP_LINE_LEN && !(line[i] == '-' && line[i + 1] == '>')) i++;
    while (i < IRP_LINE_LEN && line[i] != '+') i++;
    if (i >= IRP_LINE_LEN) return 0;
    uint32_t v = 0;
    for (i++; i < IRP_LINE_LEN && line[i] >= '0' && line[i] <= '9'; i++) {
        v = v * 10 + (uint32_t)(line[i] - '0');
    }
    return v;
}

#endif
