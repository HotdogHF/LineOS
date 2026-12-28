#ifndef LINEOS_SYS_H
#define LINEOS_SYS_H

#include <stdint.h>
#include <stddef.h>
#include "irp.h"

void sys_submit(char line[IRP_LINE_LEN]);
void sys_buf_write(uint32_t buf_idx, const uint8_t *src, size_t n);
void sys_buf_read(uint32_t buf_idx, uint8_t *dst, size_t n);

#endif
