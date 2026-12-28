#ifndef LINEOS_DYNLINK_H
#define LINEOS_DYNLINK_H

#include "elf64.h"

typedef struct {
    const char *name;
    uint64_t addr;
} DynExport;

int elf64_relocate(const Elf64_Image *img, const DynExport *exports, size_t n_exports);

#endif
