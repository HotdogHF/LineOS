#ifndef LINEOS_FS0_H
#define LINEOS_FS0_H

#include <stdint.h>
#include "../irp/irp.h"

void fs0_handle(char line[IRP_LINE_LEN], const Irp *irp);
void fs0_register(uint32_t slot, const char *name, const uint8_t *data, uint32_t len);

#endif
