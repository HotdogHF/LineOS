#include "../ulib.h"

extern void lineos_emit(const uint8_t *msg, uint32_t len);

void mod_entry(void) {
    static const uint8_t msg[] = "dyn elf64 alive\n";
    lineos_emit(msg, (uint32_t)(sizeof(msg) - 1));
}
