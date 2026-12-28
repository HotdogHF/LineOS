#ifndef LINEOS_MODRUN_H
#define LINEOS_MODRUN_H

#include <stdint.h>

uint64_t mod_prepare(uint64_t hhdm, uint64_t emit_addr);
int      mod_get(uint64_t hhdm, uint64_t idx, const uint8_t **out_ptr, uint64_t *out_len);
uint64_t mod_prepare_doom(uint64_t hhdm, uint64_t emit_addr);

#endif
