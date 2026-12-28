#ifndef LINEOS_IRP_H
#define LINEOS_IRP_H

#include <stdint.h>
#include <stddef.h>

#define IRP_LINE_LEN 64

typedef struct {
    const char *ptr;
    size_t len;
} IrpStr;

typedef struct {
    uint32_t id;
    IrpStr op;
    IrpStr target;
    uint64_t off;
    uint32_t buf;
    uint32_t len;
    size_t reply_pos;
} Irp;

void irp_parse(const char line[IRP_LINE_LEN], Irp *out);
void irp_reply(char line[IRP_LINE_LEN], const Irp *irp, const char *status, uint32_t done_len);

#endif
