#include <stdint.h>
#include <stddef.h>
#include "../irp/irp.h"
#include "mem0.h"

struct LimineFramebuffer {
    void    *address;
    uint64_t width;
    uint64_t height;
    uint64_t pitch;
    uint16_t bpp;
    uint8_t  memory_model;
    uint8_t  red_mask_size;
    uint8_t  red_mask_shift;
    uint8_t  green_mask_size;
    uint8_t  green_mask_shift;
    uint8_t  blue_mask_size;
    uint8_t  blue_mask_shift;
    uint8_t  unused[7];
    uint64_t edid_size;
    void    *edid;
    uint64_t mode_count;
    void    *modes;
};

struct LimineFramebufferResponse {
    uint64_t revision;
    uint64_t framebuffer_count;
    struct LimineFramebuffer **framebuffers;
};

struct LimineFramebufferRequest {
    uint64_t id[4];
    uint64_t revision;
    struct LimineFramebufferResponse *response;
};

__attribute__((used, section(".limine_requests")))
static volatile struct LimineFramebufferRequest fb_request = {
    .id = { 0xc7b1dd30df4c8b88, 0x0a82e883a194f07b, 0x9d5827dcd881dd75, 0xa3148604f6fab11b },
    .revision = 0,
    .response = 0
};

static int str_eq(IrpStr s, const char *lit) {
    size_t i = 0;
    while (lit[i] != '\0') {
        if (i >= s.len || s.ptr[i] != lit[i]) return 0;
        i++;
    }
    return i == s.len;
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

void fb0_handle(char line[IRP_LINE_LEN], const Irp *irp) {
    struct LimineFramebufferResponse *resp = fb_request.response;
    if (!resp || resp->framebuffer_count == 0 || !resp->framebuffers[0] || irp->buf >= BUF_COUNT) {
        irp_reply(line, irp, "err", 0);
        return;
    }

    struct LimineFramebuffer *fb = resp->framebuffers[0];
    if (str_eq(irp->op, "list")) {
        uint8_t *dst = io_bufs[irp->buf];
        uint32_t p = put_u32(dst, 0, (uint32_t)fb->width);
        dst[p++] = ' ';
        p = put_u32(dst, p, (uint32_t)fb->height);
        dst[p++] = ' ';
        p = put_u32(dst, p, (uint32_t)fb->pitch);
        dst[p++] = ' ';
        p = put_u32(dst, p, (uint32_t)fb->bpp);
        dst[p++] = '\n';
        irp_reply(line, irp, "ok", p);
        return;
    }

    if (str_eq(irp->op, "write")) {
        uint64_t total = fb->pitch * fb->height;
        uint32_t n = irp->len > BUF_SIZE ? BUF_SIZE : irp->len;
        if (irp->off >= total) {
            irp_reply(line, irp, "err", 0);
            return;
        }
        if (irp->off + n > total) n = (uint32_t)(total - irp->off);
        uint8_t *dst = (uint8_t *)fb->address + irp->off;
        for (uint32_t i = 0; i < n; i++) dst[i] = io_bufs[irp->buf][i];
        irp_reply(line, irp, "ok", n);
        return;
    }

    irp_reply(line, irp, "err", 0);
}
