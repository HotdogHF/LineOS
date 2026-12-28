#include "dynlink.h"

#define DT_PLTRELSZ 2
#define DT_JMPREL   23

static int cstr_eq(const char *a, const char *b) {
    size_t i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) return 0;
        i++;
    }
    return a[i] == b[i];
}

static uint64_t dyn_ptr(uint64_t base, uint64_t val) {
    return val < base ? base + val : val;
}

static uint64_t find_export(const char *name, const DynExport *exports, size_t n_exports) {
    for (size_t i = 0; i < n_exports; i++) {
        if (cstr_eq(name, exports[i].name)) return exports[i].addr;
    }
    return 0;
}

static int apply_rela_table(const Elf64_Image *img, uint64_t strtab, uint64_t symtab,
                            uint64_t table, uint64_t sz, uint64_t ent,
                            const DynExport *exports, size_t n_exports) {
    if (table == 0 || sz == 0) return 0;
    for (uint64_t off = 0; off + sizeof(Elf64_Rela) <= sz; off += ent) {
        const Elf64_Rela *r = (const Elf64_Rela *)(table + off);
        uint32_t type = (uint32_t)(r->r_info & 0xFFFFFFFFULL);
        uint32_t sym_idx = (uint32_t)(r->r_info >> 32);
        uint64_t *slot = (uint64_t *)(img->base + r->r_offset);

        if (type == R_X86_64_RELATIVE) {
            *slot = (uint64_t)((int64_t)img->base + r->r_addend);
        } else if (type == R_X86_64_GLOB_DAT || type == R_X86_64_JUMP_SLOT) {
            if (symtab == 0 || strtab == 0) return -1;
            const Elf64_Sym *sym = (const Elf64_Sym *)symtab + sym_idx;
            uint64_t target = 0;
            if (sym->st_shndx != 0) {
                target = img->base + sym->st_value;
            } else {
                const char *name = (const char *)(strtab + sym->st_name);
                target = find_export(name, exports, n_exports);
                if (target == 0) return -1;
            }
            *slot = (uint64_t)((int64_t)target + r->r_addend);
        } else {
            return -1;
        }
    }
    return 0;
}

int elf64_relocate(const Elf64_Image *img, const DynExport *exports, size_t n_exports) {
    if (!img) return -1;
    if (img->dyn_vaddr == 0) return 0;

    const Elf64_Dyn *dyn = (const Elf64_Dyn *)img->dyn_vaddr;
    uint64_t strtab = 0, symtab = 0;
    uint64_t rela = 0, relasz = 0, relaent = sizeof(Elf64_Rela);
    uint64_t jmprel = 0, pltrelsz = 0;

    for (size_t i = 0; dyn[i].d_tag != DT_NULL; i++) {
        if (dyn[i].d_tag == DT_STRTAB) strtab = dyn_ptr(img->base, dyn[i].d_val);
        else if (dyn[i].d_tag == DT_SYMTAB) symtab = dyn_ptr(img->base, dyn[i].d_val);
        else if (dyn[i].d_tag == DT_RELA) rela = dyn_ptr(img->base, dyn[i].d_val);
        else if (dyn[i].d_tag == DT_RELASZ) relasz = dyn[i].d_val;
        else if (dyn[i].d_tag == DT_JMPREL) jmprel = dyn_ptr(img->base, dyn[i].d_val);
        else if (dyn[i].d_tag == DT_PLTRELSZ) pltrelsz = dyn[i].d_val;
        else if (dyn[i].d_tag == DT_RELAENT && dyn[i].d_val >= sizeof(Elf64_Rela)) {
            relaent = dyn[i].d_val;
        }
    }

    if (apply_rela_table(img, strtab, symtab, rela, relasz, relaent, exports, n_exports) != 0) {
        return -1;
    }
    return apply_rela_table(img, strtab, symtab, jmprel, pltrelsz, sizeof(Elf64_Rela), exports, n_exports);
}
