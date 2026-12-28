#include "irp.h"

static uint64_t parse_u64(const char *s, size_t n) {
    uint64_t v = 0;
    for (size_t i = 0; i < n && s[i] >= '0' && s[i] <= '9'; i++) {
        v = v * 10 + (uint64_t)(s[i] - '0');
    }
    return v;
}

static IrpStr next_tok(const char **p, const char *end) {
    while (*p < end && (**p == ' ' || **p == '\n')) (*p)++;
    const char *start = *p;
    while (*p < end && **p != ' ' && **p != '\n') (*p)++;
    return (IrpStr){ start, (size_t)(*p - start) };
}

void irp_parse(const char line[IRP_LINE_LEN], Irp *out) {
    const char *p = line;
    const char *end = line + IRP_LINE_LEN;
    *out = (Irp){0};

    IrpStr t = next_tok(&p, end);
    out->id = (uint32_t)parse_u64(t.ptr, t.len);
    out->op = next_tok(&p, end);
    out->target = next_tok(&p, end);

    while ((t = next_tok(&p, end)).len > 0) {
        if (t.ptr[0] == '@') {
            out->off = parse_u64(t.ptr + 1, t.len - 1);
        } else if (t.ptr[0] == '+') {
            out->len = (uint32_t)parse_u64(t.ptr + 1, t.len - 1);
        } else if (t.len > 3 && t.ptr[0] == 'b' && t.ptr[1] == 'u' && t.ptr[2] == 'f') {
            out->buf = (uint32_t)parse_u64(t.ptr + 3, t.len - 3);
        } else if (t.len == 2 && t.ptr[0] == '-' && t.ptr[1] == '>') {
            size_t pos = (size_t)((t.ptr + 2) - line);
            if (pos < IRP_LINE_LEN && line[pos] == ' ') pos++;
            out->reply_pos = pos;
            break;
        }
    }
}

void irp_reply(char line[IRP_LINE_LEN], const Irp *irp, const char *status, uint32_t done_len) {
    size_t i = irp->reply_pos;
    if (i == 0 || i >= IRP_LINE_LEN - 1) return;

    while (*status && i < IRP_LINE_LEN - 1) line[i++] = *status++;
    if (i < IRP_LINE_LEN - 2) {
        line[i++] = ' ';
        line[i++] = '+';
        char tmp[10];
        size_t n = 0;
        do {
            tmp[n++] = (char)('0' + (done_len % 10));
            done_len /= 10;
        } while (done_len > 0 && n < sizeof(tmp));
        while (n > 0 && i < IRP_LINE_LEN - 1) line[i++] = tmp[--n];
    }
    while (i < IRP_LINE_LEN - 1) line[i++] = ' ';
    line[IRP_LINE_LEN - 1] = '\n';
}
