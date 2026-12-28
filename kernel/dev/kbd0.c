#include <stdint.h>
#include <stddef.h>
#include "../irp/irp.h"
#include "mem0.h"

static inline uint8_t inb(uint16_t port) {
    uint8_t r;
    __asm__ volatile ("inb %1, %0" : "=a"(r) : "Nd"(port));
    return r;
}

static int op_eq(IrpStr s, const char *lit) {
    size_t i = 0;
    while (lit[i] != '\0') {
        if (i >= s.len || s.ptr[i] != lit[i]) return 0;
        i++;
    }
    return i == s.len;
}

void kbd0_handle(char line[IRP_LINE_LEN], const Irp *irp) {
    if (irp->buf >= BUF_COUNT || !op_eq(irp->op, "read")) {
        irp_reply(line, irp, "err", 0);
        return;
    }

    uint32_t cap = irp->len > BUF_SIZE ? BUF_SIZE : irp->len;
    uint32_t got = 0;
    while (got < cap) {
        uint8_t st = inb(0x64);
        if (!(st & 0x01)) break;
        uint8_t sc = inb(0x60);
        if (st & 0x20) continue;
        io_bufs[irp->buf][got++] = sc;
    }
    irp_reply(line, irp, "ok", got);
}
