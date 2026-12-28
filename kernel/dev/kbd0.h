#ifndef LINEOS_KBD0_H
#define LINEOS_KBD0_H

#include "../irp/irp.h"

void kbd0_handle(char line[IRP_LINE_LEN], const Irp *irp);

#endif
