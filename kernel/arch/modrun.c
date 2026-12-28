#include <stdint.h>
#include <stddef.h>
#include "../dev/com1.h"
#include "../dev/fs0.h"
#include "dynlink.h"
#include "uaccess.h"

struct LimineFile {
    uint64_t revision;
    void    *address;
    uint64_t size;
    char    *path;
    char    *cmdline;
    uint32_t media_type;
    uint32_t unused;
    uint32_t tftp_ip;
    uint32_t tftp_port;
    uint32_t partition_index;
    uint32_t mbr_disk_id;
    uint64_t gpt_disk_uuid[2];
    uint64_t gpt_part_uuid[2];
    uint64_t part_uuid[2];
};

struct LimineModuleResponse {
    uint64_t revision;
    uint64_t module_count;
    struct LimineFile **modules;
};

struct LimineModuleRequest {
    uint64_t id[4];
    uint64_t revision;
    struct LimineModuleResponse *response;
    uint64_t internal_module_count;
    void    *internal_modules;
};

__attribute__((used, section(".limine_requests")))
static volatile struct LimineModuleRequest mod_request = {
    .id = { 0xc7b1dd30df4c8b88, 0x0a82e883a194f07b, 0x3e7e279702be32af, 0xca1c4f3bd1280cee },
    .revision = 0,
    .response = 0
};

uint8_t dyn_arena[65536] __attribute__((aligned(4096)));

uint64_t mod_prepare(uint64_t hhdm, uint64_t emit_addr) {
    struct LimineModuleResponse *resp = mod_request.response;
    if (!resp || resp->module_count == 0 || !resp->modules[0]) {
        com1_write("mod: none\n", 10);
        return 0;
    }

    struct LimineFile *f = resp->modules[0];
    fs0_register(4, "mod/hello.so", (const uint8_t *)f->address, (uint32_t)f->size);

    Elf64_Image img;
    if (elf64_load_image((const uint8_t *)f->address, (size_t)f->size, (uint64_t)dyn_arena, &img) != 0) {
        com1_write("mod: load err\n", 14);
        return 0;
    }

    DynExport exp[1] = { { "lineos_emit", emit_addr } };
    if (elf64_relocate(&img, exp, 1) != 0) {
        com1_write("mod: rel err\n", 13);
        return 0;
    }

    mark_user_range(hhdm, (uint64_t)dyn_arena, sizeof(dyn_arena));
    return img.entry;
}

int mod_get(uint64_t hhdm, uint64_t idx, const uint8_t **out_ptr, uint64_t *out_len) {
    struct LimineModuleResponse *resp = mod_request.response;
    if (!resp || idx >= resp->module_count || !resp->modules[idx]) return -1;
    struct LimineFile *f = resp->modules[idx];
    mark_user_range(hhdm, (uint64_t)f->address, (size_t)f->size);
    *out_ptr = (const uint8_t *)f->address;
    *out_len = f->size;
    return 0;
}

uint8_t app_arena[32 * 1024 * 1024] __attribute__((aligned(4096)));

uint64_t mod_prepare_doom(uint64_t hhdm, uint64_t emit_addr) {
    struct LimineModuleResponse *resp = mod_request.response;
    if (!resp || resp->module_count <= 2 || !resp->modules[2]) {
        com1_write("doom mod: none\n", 15);
        return 0;
    }
    struct LimineFile *f = resp->modules[2];
    Elf64_Image img;
    if (elf64_load_image((const uint8_t *)f->address, (size_t)f->size, (uint64_t)app_arena, &img) != 0) {
        com1_write("doom mod: load err\n", 19);
        return 0;
    }
    DynExport exp[1] = { { "lineos_emit", emit_addr } };
    if (elf64_relocate(&img, exp, 1) != 0) {
        com1_write("doom mod: rel err\n", 18);
        return 0;
    }
    mark_user_range(hhdm, (uint64_t)app_arena, sizeof(app_arena));
    com1_write("doom mod: ready\n", 16);
    return img.entry;
}
