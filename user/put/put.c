#include "../ulib.h"

void u_put_main(uint32_t *id, uint32_t slot, const uint8_t *data, uint32_t len) {
    char line[IRP_LINE_LEN];
    u_buf_write(0, data, len);
    u_make_irp(line, (*id)++, "write", "fs0", slot, 0, len);
    u_submit(line);

    u_buf_write(1, (const uint8_t *)line, IRP_LINE_LEN);
    u_make_irp(line, (*id)++, "write", "con0", 0, 1, IRP_LINE_LEN);
    u_submit(line);
}
