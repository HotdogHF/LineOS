#include "../ulib.h"

void u_put_main(uint32_t *id, uint32_t slot, const uint8_t *data, uint32_t len);
void u_get_main(uint32_t *id, uint32_t slot, uint32_t max_len);
void u_lc_main(uint32_t *id);

static uint32_t g_id = 1;

void lineos_emit(const uint8_t *msg, uint32_t len) {
    char line[IRP_LINE_LEN];
    u_buf_write(1, msg, len);
    u_make_irp(line, g_id++, "write", "con0", 0, 1, len);
    u_submit(line);
}

static uint32_t parse_slot(const uint8_t *s, uint32_t n) {
    uint32_t v = 0;
    for (uint32_t i = 0; i < n && s[i] >= '0' && s[i] <= '9'; i++) {
        v = v * 10 + (uint32_t)(s[i] - '0');
    }
    return v;
}

__attribute__((noreturn))
void shell_run(uint64_t mod_entry_addr, const uint8_t *data_ptr, uint64_t data_len, uint64_t doom_entry_addr) {
    if (mod_entry_addr != 0) {
        ((void (*)(void))mod_entry_addr)();
    }

    uint32_t slot = 5;
    char line[IRP_LINE_LEN];
    uint8_t in[256];
    const uint8_t prompt[2] = { '>', ' ' };

    for (;;) {
        u_buf_write(1, prompt, 2);
        u_make_irp(line, g_id++, "write", "con0", 0, 1, 2);
        u_submit(line);

        u_make_irp(line, g_id++, "read", "con0", 0, 0, sizeof(in));
        u_submit(line);
        uint32_t got = u_done_len(line);
        if (got > sizeof(in)) got = sizeof(in);
        u_buf_read(0, in, got);

        uint32_t trimmed = got;
        while (trimmed > 0 && in[trimmed - 1] == ' ') trimmed--;

        if (trimmed == 2 && in[0] == 'l' && in[1] == 'c') {
            u_lc_main(&g_id);
        } else if (trimmed == 3 && in[0] == 'r' && in[1] == 'u' && in[2] == 'n' && mod_entry_addr != 0) {
            ((void (*)(void))mod_entry_addr)();
        } else if (trimmed == 4 && in[0] == 'd' && in[1] == 'o' && in[2] == 'o' && in[3] == 'm' && data_ptr != 0 && doom_entry_addr != 0) {
            ((void (*)(const uint8_t *, size_t))doom_entry_addr)(data_ptr, (size_t)data_len);
        } else if (trimmed >= 5 && in[0] == 'g' && in[1] == 'e' && in[2] == 't' && in[3] == ' ') {
            uint32_t s = parse_slot(in + 4, trimmed - 4);
            u_get_main(&g_id, s, sizeof(in));
        } else if (trimmed > 0) {
            u_put_main(&g_id, slot, in, got);
            slot = 5 + ((slot - 5 + 1) % 11);
        }
    }
}
