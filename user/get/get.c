#include "../ulib.h"

void u_get_main(uint32_t *id, uint32_t slot, uint32_t max_len) {
    char line[IRP_LINE_LEN];
    u_make_irp(line, (*id)++, "read", "fs0", slot, 0, max_len);
    u_submit(line);

    uint32_t got = u_done_len(line);
    u_buf_write(1, (const uint8_t *)line, IRP_LINE_LEN);
    u_make_irp(line, (*id)++, "write", "con0", 0, 1, IRP_LINE_LEN);
    u_submit(line);

    if (got > 0) {
        u_make_irp(line, (*id)++, "write", "con0", 0, 0, got);
        u_submit(line);
        const uint8_t nl = '\n';
        u_buf_write(1, &nl, 1);
        u_make_irp(line, (*id)++, "write", "con0", 0, 1, 1);
        u_submit(line);
    }
}
