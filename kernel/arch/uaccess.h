#ifndef LINEOS_UACCESS_H
#define LINEOS_UACCESS_H

#include <stdint.h>
#include <stddef.h>

void mark_user_range(uint64_t hhdm_offset, uint64_t start, size_t len);

#endif
