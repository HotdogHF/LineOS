#include "../ulib.h"

void u_lc_main(uint32_t *id) {
    char line[IRP_LINE_LEN];
    u_make_irp(line, (*id)++, "list", "fs0", 0, 0, 512);
    u_submit(line);

    uint32_t got = u_done_len(line);
    u_buf_write(1, (const uint8_t *)line, IRP_LINE_LEN);
    u_make_irp(line, (*id)++, "write", "con0", 0, 1, IRP_LINE_LEN);
    u_submit(line);

    if (got > 0) {
        u_make_irp(line, (*id)++, "write", "con0", 0, 0, got);
        u_submit(line);
    }
}
