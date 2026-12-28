#ifndef LINEOS_MEM0_H
#define LINEOS_MEM0_H

#include <stdint.h>
#include "../irp/irp.h"

#define MEM0_SIZE 65536
#define BUF_COUNT 8
#define BUF_SIZE  4096

extern uint8_t io_bufs[BUF_COUNT][BUF_SIZE];

void mem0_handle(char line[IRP_LINE_LEN], const Irp *irp);

#endif
