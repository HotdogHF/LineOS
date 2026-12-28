#ifndef LINEOS_COM1_H
#define LINEOS_COM1_H

#include <stdint.h>
#include <stddef.h>

void com1_init(void);
void com1_write(const char *s, size_t n);
uint8_t com1_read_byte(void);

#endif
