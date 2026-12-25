#pragma once
#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint32_t h[8];
    uint64_t len;       /* total bytes */
    uint8_t  buf[64];
    uint32_t used;
} sha256_ctx_t;

static inline uint32_t sha_ror(uint32_t x, uint32_t n) {
    return (x >> n) | (x << (32U - n));
}

static void sha256_block(sha256_ctx_t *c, const uint8_t *p) {
    static const uint32_t K[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
    };
    uint32_t w[64], v[8];

    for (uint32_t i = 0; i < 16U; i++) {
        w[i] = ((uint32_t)p[4U * i] << 24) | ((uint32_t)p[4U * i + 1U] << 16) |
        ((uint32_t)p[4U * i + 2U] << 8) | (uint32_t)p[4U * i + 3U];
    }
    for (uint32_t i = 16; i < 64U; i++) {
        uint32_t s0 = sha_ror(w[i - 15U], 7) ^ sha_ror(w[i - 15U], 18) ^ (w[i - 15U] >> 3);
        uint32_t s1 = sha_ror(w[i - 2U], 17) ^ sha_ror(w[i - 2U], 19) ^ (w[i - 2U] >> 10);
        w[i] = w[i - 16U] + s0 + w[i - 7U] + s1;
    }
    for (uint32_t i = 0; i < 8U; i++) v[i] = c->h[i];

    for (uint32_t i = 0; i < 64U; i++) {
        uint32_t S1 = sha_ror(v[4], 6) ^ sha_ror(v[4], 11) ^ sha_ror(v[4], 25);
        uint32_t ch = (v[4] & v[5]) ^ (~v[4] & v[6]);
        uint32_t t1 = v[7] + S1 + ch + K[i] + w[i];
        uint32_t S0 = sha_ror(v[0], 2) ^ sha_ror(v[0], 13) ^ sha_ror(v[0], 22);
        uint32_t mj = (v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]);
        for (uint32_t j = 7; j > 0U; j--) v[j] = v[j - 1U];
        v[4] += t1;
        v[0] = t1 + S0 + mj;
    }
    for (uint32_t i = 0; i < 8U; i++) c->h[i] += v[i];
}

static void sha256_init(sha256_ctx_t *c) {
    static const uint32_t iv[8] = {
        0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
        0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19
    };
    for (uint32_t i = 0; i < 8U; i++) c->h[i] = iv[i];
    c->len = 0;
    c->used = 0;
}

static void sha256_update(sha256_ctx_t *c, const uint8_t *data, size_t len) {
    c->len += len;
    for (size_t i = 0; i < len; i++) {
        c->buf[c->used++] = data[i];
        if (c->used == 64U) {
            sha256_block(c, c->buf);
            c->used = 0;
        }
    }
}

static void sha256_final(sha256_ctx_t *c, uint8_t digest[32]) {
    uint64_t bits = c->len * 8U;
    uint8_t pad = 0x80;
    sha256_update(c, &pad, 1);
    pad = 0;
    while (c->used != 56U) sha256_update(c, &pad, 1);
    for (uint32_t i = 0; i < 8U; i++) {
        uint8_t b = (uint8_t)(bits >> (56U - 8U * i));
        sha256_update(c, &b, 1);
    }
    for (uint32_t i = 0; i < 32U; i++) {
        digest[i] = (uint8_t)(c->h[i / 4U] >> (24U - 8U * (i % 4U)));
    }
}
