#include <stdint.h>
#include <stddef.h>
#include "../irp/irp.h"

#define MEM0_SIZE 65536
#define BUF_COUNT 8
#define BUF_SIZE  4096

static uint8_t mem0_data[MEM0_SIZE];
uint8_t io_bufs[BUF_COUNT][BUF_SIZE];

static int str_eq(IrpStr s, const char *lit) {
    size_t i = 0;
    while (lit[i] != '\0') {
        if (i >= s.len || s.ptr[i] != lit[i]) return 0;
        i++;
    }
    return i == s.len;
}

void mem0_handle(char line[IRP_LINE_LEN], const Irp *irp) {
    if (!str_eq(irp->target, "mem0")) return;
    if (irp->buf >= BUF_COUNT || irp->off >= MEM0_SIZE) {
        irp_reply(line, irp, "err", 0);
        return;
    }

    uint32_t n = irp->len;
    if (n > BUF_SIZE) n = BUF_SIZE;
    if (irp->off + n > MEM0_SIZE) n = (uint32_t)(MEM0_SIZE - irp->off);

    if (str_eq(irp->op, "write")) {
        for (uint32_t i = 0; i < n; i++) mem0_data[irp->off + i] = io_bufs[irp->buf][i];
        irp_reply(line, irp, "ok", n);
    } else if (str_eq(irp->op, "read")) {
        for (uint32_t i = 0; i < n; i++) io_bufs[irp->buf][i] = mem0_data[irp->off + i];
        irp_reply(line, irp, "ok", n);
    } else {
        irp_reply(line, irp, "err", 0);
    }
}
