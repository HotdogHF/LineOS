#include <stdint.h>
#include <stddef.h>
#include "fs0.h"
#include "mem0.h"

#define FS0_FILES 16
#define FS0_NAME  24

static char     fs0_name[FS0_FILES][FS0_NAME];
static uint8_t  fs0_data[FS0_FILES][BUF_SIZE];
static uint32_t fs0_len[FS0_FILES];
static int      fs0_ready = 0;

static int str_eq(IrpStr s, const char *lit) {
    size_t i = 0;
    while (lit[i] != '\0') {
        if (i >= s.len || s.ptr[i] != lit[i]) return 0;
        i++;
    }
    return i == s.len;
}

static void set_entry(uint32_t slot, const char *name, const uint8_t *data, uint32_t len) {
    if (slot >= FS0_FILES) return;
    size_t i = 0;
    while (name[i] && i + 1 < FS0_NAME) {
        fs0_name[slot][i] = name[i];
        i++;
    }
    fs0_name[slot][i] = '\0';
    uint32_t n = len > BUF_SIZE ? BUF_SIZE : len;
    for (uint32_t j = 0; j < n; j++) {
        fs0_data[slot][j] = data[j];
    }
    fs0_len[slot] = n;
}

static void fs0_seed(void) {
    if (fs0_ready) return;
    fs0_ready = 1;
    const uint8_t tag[] = "ring3 bin";
    set_entry(0, "bin/put",   tag, 9);
    set_entry(1, "bin/get",   tag, 9);
    set_entry(2, "bin/lc",    tag, 9);
    set_entry(3, "bin/shell", tag, 9);
}

void fs0_register(uint32_t slot, const char *name, const uint8_t *data, uint32_t len) {
    fs0_seed();
    set_entry(slot, name, data, len);
}

static uint32_t put_cstr(uint8_t *dst, uint32_t pos, const char *s) {
    while (*s && pos < BUF_SIZE) dst[pos++] = (uint8_t)*s++;
    return pos;
}

static uint32_t put_u32(uint8_t *dst, uint32_t pos, uint32_t v) {
    char tmp[10];
    uint32_t n = 0;
    do {
        tmp[n++] = (char)('0' + (v % 10));
        v /= 10;
    } while (v > 0 && n < sizeof(tmp));
    while (n > 0 && pos < BUF_SIZE) dst[pos++] = (uint8_t)tmp[--n];
    return pos;
}

void fs0_handle(char line[IRP_LINE_LEN], const Irp *irp) {
    fs0_seed();
    if (!str_eq(irp->target, "fs0")) return;
    if (irp->buf >= BUF_COUNT) {
        irp_reply(line, irp, "err", 0);
        return;
    }

    if (str_eq(irp->op, "list")) {
        uint32_t pos = 0;
        for (uint32_t s = 0; s < FS0_FILES && pos + 40 < BUF_SIZE; s++) {
            if (fs0_len[s] == 0) continue;
            io_bufs[irp->buf][pos++] = '@';
            pos = put_u32(io_bufs[irp->buf], pos, s);
            io_bufs[irp->buf][pos++] = ' ';
            pos = put_cstr(io_bufs[irp->buf], pos, fs0_name[s]);
            io_bufs[irp->buf][pos++] = ' ';
            io_bufs[irp->buf][pos++] = '+';
            pos = put_u32(io_bufs[irp->buf], pos, fs0_len[s]);
            io_bufs[irp->buf][pos++] = '\n';
        }
        irp_reply(line, irp, "ok", pos);
        return;
    }

    if (irp->off >= FS0_FILES) {
        irp_reply(line, irp, "err", 0);
        return;
    }

    uint32_t slot = (uint32_t)irp->off;
    if (str_eq(irp->op, "write")) {
        if (slot < 5) {
            irp_reply(line, irp, "err", 0);
            return;
        }
        uint32_t n = irp->len > BUF_SIZE ? BUF_SIZE : irp->len;
        for (uint32_t i = 0; i < n; i++) fs0_data[slot][i] = io_bufs[irp->buf][i];
        fs0_len[slot] = n;
        if (fs0_name[slot][0] == '\0') {
            uint32_t p = 0;
            const char *pfx = "data/";
            while (pfx[p]) {
                fs0_name[slot][p] = pfx[p];
                p++;
            }
            fs0_name[slot][p++] = (char)('0' + (slot / 10));
            fs0_name[slot][p++] = (char)('0' + (slot % 10));
            fs0_name[slot][p] = '\0';
        }
        irp_reply(line, irp, "ok", n);
    } else if (str_eq(irp->op, "read")) {
        uint32_t n = irp->len < fs0_len[slot] ? irp->len : fs0_len[slot];
        for (uint32_t i = 0; i < n; i++) io_bufs[irp->buf][i] = fs0_data[slot][i];
        irp_reply(line, irp, "ok", n);
    } else {
        irp_reply(line, irp, "err", 0);
    }
}
