#ifndef LINEOS_CON0_H
#define LINEOS_CON0_H

#include "../irp/irp.h"

void con0_handle(char line[IRP_LINE_LEN], const Irp *irp);

#endif
