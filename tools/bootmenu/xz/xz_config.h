#ifndef XZ_CONFIG_H
#define XZ_CONFIG_H

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "xz.h"

#define XZ_DEC_DYNALLOC
#define XZ_DEC_ARM64
#define XZ_DEC_BCJ

#define kmalloc(size, flags) malloc(size)
#define kfree(ptr) free(ptr)
#define vmalloc(size) malloc(size)
#define vfree(ptr) free(ptr)

#define memeq(a, b, size) (memcmp(a, b, size) == 0)
#define memzero(buf, size) memset(buf, 0, size)

#ifndef min
#define min(x, y) ((x) < (y) ? (x) : (y))
#endif
#define min_t(type, x, y) min((type)(x), (type)(y))

#ifndef always_inline
#define always_inline __attribute__((__always_inline__)) inline
#endif
#ifndef __always_inline
#define __always_inline __attribute__((__always_inline__)) inline
#endif
#ifndef fallthrough
#define fallthrough __attribute__((__fallthrough__))
#endif

static inline uint32_t get_unaligned_le32(const void *p) {
    uint32_t v;
    memcpy(&v, p, sizeof(v));
    return v;
}

static inline void put_unaligned_le32(uint32_t v, void *p) {
    memcpy(p, &v, sizeof(v));
}

#define get_le32(p) get_unaligned_le32(p)

#endif
