#include <stdint.h>
#include "../dev/com1.h"
#include "gdt.h"
#include "syscall.h"
#include "uaccess.h"

extern char __user_start[];
extern char __user_end[];
__attribute__((noreturn)) void shell_run(uint64_t mod_entry_addr, const uint8_t *data_ptr, uint64_t data_len, uint64_t doom_entry_addr);
void lineos_emit(const uint8_t *msg, uint32_t len);
#include "modrun.h"
int mod_get(uint64_t hhdm, uint64_t idx, const uint8_t **out_ptr, uint64_t *out_len);

struct LimineHhdmResponse {
    uint64_t revision;
    uint64_t offset;
};

struct LimineHhdmRequest {
    uint64_t id[4];
    uint64_t revision;
    struct LimineHhdmResponse *response;
};

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t limine_start_marker[4] = {
    0xf6b8f4b39de7d1ae, 0xfab91a6940fcb9cf,
    0x785c6ed015d3e316, 0x181e920a7852b9d9
};

__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[3] = {
    0xf9562b2d5c95a6c8, 0x6a7b384944536bdc, 3
};

__attribute__((used, section(".limine_requests")))
static volatile struct LimineHhdmRequest hhdm_request = {
    .id = { 0xc7b1dd30df4c8b88, 0x0a82e883a194f07b, 0x48dcf1cb8ad2b852, 0x63984e959a98244b },
    .revision = 0,
    .response = 0
};

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t limine_end_marker[2] = {
    0xadc0e0531bb10d03, 0x9572709f31764c62
};

__attribute__((aligned(4096)))
uint8_t ustack[16384];

void _start(void) {
    __asm__ volatile (
        "movq %%cr0, %%rax\n"
        "andq $~(1ULL << 2), %%rax\n"
        "orq  $(1ULL << 1), %%rax\n"
        "movq %%rax, %%cr0\n"
        "movq %%cr4, %%rax\n"
        "orq  $(3ULL << 9), %%rax\n"
        "movq %%rax, %%cr4\n"
        : : : "rax"
    );
    com1_init();
    gdt_init();
    syscall_init();

    uint64_t hhdm = hhdm_request.response ? hhdm_request.response->offset : 0;
    mark_user_range(hhdm, (uint64_t)__user_start, (size_t)(__user_end - __user_start));
    mark_user_range(hhdm, (uint64_t)ustack, sizeof(ustack));

    uint64_t mod_entry = mod_prepare(hhdm, (uint64_t)lineos_emit);
    const uint8_t *data_ptr = 0;
    uint64_t data_len = 0;
    mod_get(hhdm, 1, &data_ptr, &data_len);

    uint64_t doom_entry = mod_prepare_doom(hhdm, (uint64_t)lineos_emit);
    enter_ring3((uint64_t)shell_run, (uint64_t)(ustack + sizeof(ustack)),
                mod_entry, (uint64_t)data_ptr, data_len, doom_entry);
}
