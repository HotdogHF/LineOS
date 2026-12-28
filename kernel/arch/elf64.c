#include "elf64.h"

int elf64_load_image(const uint8_t *raw, size_t raw_len, uint64_t load_base, Elf64_Image *out) {
    if (!raw || !out || raw_len < sizeof(Elf64_Ehdr)) return -1;

    const Elf64_Ehdr *eh = (const Elf64_Ehdr *)raw;
    if (eh->e_ident[0] != 0x7F || eh->e_ident[1] != 'E' ||
        eh->e_ident[2] != 'L'  || eh->e_ident[3] != 'F') {
        return -1;
    }
    if (eh->e_ident[4] != 2 || eh->e_ident[5] != 1) return -1;
    if (eh->e_machine != EM_X86_64) return -1;
    if (eh->e_type != ET_DYN && eh->e_type != ET_EXEC) return -1;
    if (eh->e_phentsize < sizeof(Elf64_Phdr)) return -1;

    uint64_t ph_end = eh->e_phoff + (uint64_t)eh->e_phnum * eh->e_phentsize;
    if (ph_end < eh->e_phoff || ph_end > raw_len) return -1;

    uint64_t base = (eh->e_type == ET_DYN) ? load_base : 0;
    uint64_t min_va = ~0ULL;
    uint64_t max_va = 0;
    uint64_t dyn_va = 0;

    for (uint16_t i = 0; i < eh->e_phnum; i++) {
        const Elf64_Phdr *ph = (const Elf64_Phdr *)(raw + eh->e_phoff + (uint64_t)i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC) {
            dyn_va = base + ph->p_vaddr;
            continue;
        }
        if (ph->p_type != PT_LOAD || ph->p_memsz == 0) continue;
        if (ph->p_offset + ph->p_filesz < ph->p_offset ||
            ph->p_offset + ph->p_filesz > raw_len) {
            return -1;
        }

        uint64_t dst_addr = base + ph->p_vaddr;
        uint8_t *dst = (uint8_t *)dst_addr;
        for (uint64_t j = 0; j < ph->p_filesz; j++) {
            dst[j] = raw[ph->p_offset + j];
        }
        for (uint64_t j = ph->p_filesz; j < ph->p_memsz; j++) {
            dst[j] = 0;
        }

        if (dst_addr < min_va) min_va = dst_addr;
        if (dst_addr + ph->p_memsz > max_va) max_va = dst_addr + ph->p_memsz;
    }

    if (min_va == ~0ULL) return -1;

    out->base = base;
    out->entry = base + eh->e_entry;
    out->dyn_vaddr = dyn_va;
    out->min_vaddr = min_va;
    out->max_vaddr = max_va;
    return 0;
}
