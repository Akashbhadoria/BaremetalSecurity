#pragma once
#include <stdint.h>
#include <stddef.h>

#define IMG_MAGIC        0x96F3B83DUL
#define IMG_HDR_SIZE     0x400UL        /* keeps VTOR 1 KB aligned */
#define IMG_PREFIX_LEN   16UL           /* magic..security_counter */
#define APP_PAYLOAD      (APP_BASE + IMG_HDR_SIZE)   /* 0x08008400 */
#define NV_COUNTER_ADDR  0x080F8000UL   /* Bank 1 page 124; erased = 0 */

struct __attribute__((packed)) img_hdr {
    uint32_t magic;
    uint32_t hdr_size;
    uint32_t img_size;
    uint32_t security_counter;
    uint8_t  sha256[32];   /* SHA-256(header[0..15] || payload) */
    uint8_t  sig[64];      /* Ed25519(header[0..15] || sha256) */
};

_Static_assert(offsetof(struct img_hdr, sha256) == 16, "hdr sha256");
_Static_assert(offsetof(struct img_hdr, sig) == 48, "hdr sig");
_Static_assert(sizeof(struct img_hdr) == 112, "hdr size");
