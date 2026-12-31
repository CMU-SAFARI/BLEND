/* BLEND library, NEON (AArch64) kernel. Four vectors of 16 signed 8-bit counters. */
#if defined(__aarch64__) || defined(_M_ARM64)
#include <arm_neon.h>
#include "blend_priv.h"

#define BLEND_KERNEL neon

typedef struct { int8x16_t c[4]; } acc_t;

static const uint8_t blend_neon_sel[16] = { 1, 2, 4, 8, 16, 32, 64, 128, 1, 2, 4, 8, 16, 32, 64, 128 };
static const int8_t blend_neon_shl[16] = { 0, 1, 2, 3, 4, 5, 6, 7, 0, 1, 2, 3, 4, 5, 6, 7 };

/* 16 bits -> 16 bytes: 0xff where the bit is set */
static inline uint8x16_t blend_expand16(unsigned x)
{
	uint8x16_t v = vcombine_u8(vdup_n_u8((uint8_t)x), vdup_n_u8((uint8_t)(x >> 8)));
	return vtstq_u8(v, vld1q_u8(blend_neon_sel));
}

/* sign bits of 16 counters -> 16 bits */
static inline unsigned blend_signs16(int8x16_t c)
{
	uint8x16_t s = vshlq_u8(vshrq_n_u8(vreinterpretq_u8_s8(c), 7), vld1q_s8(blend_neon_shl));
	return (unsigned)vaddv_u8(vget_low_u8(s)) | (unsigned)vaddv_u8(vget_high_u8(s)) << 8;
}

static inline void acc_reset(acc_t *a) { a->c[0] = a->c[1] = a->c[2] = a->c[3] = vdupq_n_s8(0); }

static inline void acc_add(acc_t *a, uint64_t h, int wide)
{
	const uint8x16_t one = vdupq_n_u8(1);
	int j, nv = wide? 4 : 2;
	for (j = 0; j < nv; ++j) // -1 where the bit is set, +1 elsewhere
		a->c[j] = vqaddq_s8(a->c[j], vreinterpretq_s8_u8(vorrq_u8(blend_expand16((unsigned)(h >> (16 * j))), one)));
}

static inline uint64_t acc_swap(acc_t *a, uint64_t h, uint64_t old, int wide)
{
	const uint8x16_t one = vdupq_n_u8(1);
	uint64_t v = 0;
	int j, nv = wide? 4 : 2;
	acc_add(a, h, wide);
	for (j = 0; j < nv; ++j) {
		v |= (uint64_t)blend_signs16(a->c[j]) << (16 * j);
		a->c[j] = vqaddq_s8(a->c[j], vreinterpretq_s8_u8(vorrq_u8(vmvnq_u8(blend_expand16((unsigned)(old >> (16 * j)))), one)));
	}
	return v;
}

#include "blend_impl.h"
#endif
