#include "con0.h"
#include "com1.h"
#include "mem0.h"

static int op_eq(IrpStr s, const char *lit) {
    size_t i = 0;
    while (lit[i] != '\0') {
        if (i >= s.len || s.ptr[i] != lit[i]) return 0;
        i++;
    }
    return i == s.len;
}

void con0_handle(char line[IRP_LINE_LEN], const Irp *irp) {
    if (irp->buf >= BUF_COUNT) {
        irp_reply(line, irp, "err", 0);
        return;
    }

    uint32_t n = irp->len > BUF_SIZE ? BUF_SIZE : irp->len;
    if (op_eq(irp->op, "write")) {
        com1_write((const char *)io_bufs[irp->buf], n);
        irp_reply(line, irp, "ok", n);
    } else if (op_eq(irp->op, "read")) {
        uint32_t got = 0;
        while (got < n) {
            uint8_t c = com1_read_byte();
            if (c == '\r' || c == '\n') {
                com1_write("\n", 1);
                break;
            }
            if (c == 0x7F || c == '\b') {
                if (got > 0) {
                    got--;
                    com1_write("\b \b", 3);
                }
                continue;
            }
            io_bufs[irp->buf][got++] = c;
            com1_write((const char *)&c, 1);
        }
        irp_reply(line, irp, "ok", got);
    } else {
        irp_reply(line, irp, "err", 0);
    }
}
