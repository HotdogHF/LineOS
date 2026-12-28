#include "sys.h"
#include "../dev/con0.h"
#include "../dev/mem0.h"
#include "../dev/fs0.h"
#include "../dev/fb0.h"
#include "../dev/kbd0.h"

extern char __user_start[];
extern char __user_end[];
extern uint8_t ustack[16384];
extern uint8_t dyn_arena[65536];
extern uint8_t app_arena[32 * 1024 * 1024];

static int in_user_mem(const void *ptr, size_t len) {
    uint64_t addr = (uint64_t)ptr;
    if (len == 0 || addr + len < addr) return 0;
    uint64_t end = addr + len;

    uint64_t u_s = (uint64_t)__user_start;
    uint64_t u_e = (uint64_t)__user_end;
    if (addr >= u_s && end <= u_e) return 1;

    uint64_t s_s = (uint64_t)ustack;
    uint64_t s_e = s_s + sizeof(ustack);
    if (addr >= s_s && end <= s_e) return 1;

    uint64_t d_s = (uint64_t)dyn_arena;
    uint64_t d_e = d_s + sizeof(dyn_arena);
    if (addr >= d_s && end <= d_e) return 1;

    uint64_t m_s = (uint64_t)app_arena;
    uint64_t m_e = m_s + sizeof(app_arena);
    if (addr >= m_s && end <= m_e) return 1;

    return 0;
}

static int target_eq(IrpStr s, const char *lit) {
    size_t i = 0;
    while (lit[i] != '\0') {
        if (i >= s.len || s.ptr[i] != lit[i]) return 0;
        i++;
    }
    return i == s.len;
}

void sys_buf_write(uint32_t buf_idx, const uint8_t *src, size_t n) {
    if (buf_idx >= BUF_COUNT) return;
    if (n > BUF_SIZE) n = BUF_SIZE;
    if (!in_user_mem(src, n)) return;
    for (size_t i = 0; i < n; i++) io_bufs[buf_idx][i] = src[i];
}

void sys_buf_read(uint32_t buf_idx, uint8_t *dst, size_t n) {
    if (buf_idx >= BUF_COUNT) return;
    if (n > BUF_SIZE) n = BUF_SIZE;
    if (!in_user_mem(dst, n)) return;
    for (size_t i = 0; i < n; i++) dst[i] = io_bufs[buf_idx][i];
}

void sys_submit(char line[IRP_LINE_LEN]) {
    if (!in_user_mem(line, IRP_LINE_LEN)) return;
    line[IRP_LINE_LEN - 1] = '\n';
    Irp irp;
    irp_parse(line, &irp);

    if (target_eq(irp.target, "mem0")) {
        mem0_handle(line, &irp);
    } else if (target_eq(irp.target, "fs0")) {
        fs0_handle(line, &irp);
    } else if (target_eq(irp.target, "con0")) {
        con0_handle(line, &irp);
    } else if (target_eq(irp.target, "fb0")) {
        fb0_handle(line, &irp);
    } else if (target_eq(irp.target, "kbd0")) {
        kbd0_handle(line, &irp);
    } else {
        irp_reply(line, &irp, "err", 0);
    }
}
