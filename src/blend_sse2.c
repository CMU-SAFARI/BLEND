/* BLEND library, SSE2 (the x86-64 baseline) kernel. Four vectors of 16 signed 8-bit counters. */
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__)
#include <emmintrin.h>
#include "blend_priv.h"
/* Everything below is compiled for this instruction set whatever the compiler flags are (gcc >= 4.9,
 * clang >= 5), so the file needs no special flags; -msse2 does no harm and is what other compilers need. */
#if defined(__clang__)
#pragma clang attribute push(__attribute__((target("sse2"))), apply_to = function)
#elif defined(__GNUC__)
#pragma GCC push_options
#pragma GCC target("sse2")
#endif

#define BLEND_KERNEL sse2

typedef struct { __m128i c[4]; } acc_t;

/* 16 bits -> 16 bytes: 0xff where the bit is set */
static inline __m128i blend_expand16(unsigned x)
{
	const __m128i sel = _mm_set_epi8((char)0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01, (char)0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01);
	__m128i v = _mm_cvtsi32_si128((int)(x & 0xffff));
	v = _mm_unpacklo_epi8(v, v);   // b0 b0 b1 b1
	v = _mm_unpacklo_epi16(v, v);  // b0 x4, b1 x4
	v = _mm_unpacklo_epi32(v, v);  // b0 x8, b1 x8
	return _mm_cmpeq_epi8(_mm_and_si128(v, sel), sel);
}

static inline void acc_reset(acc_t *a) { a->c[0] = a->c[1] = a->c[2] = a->c[3] = _mm_setzero_si128(); }

static inline void acc_add(acc_t *a, uint64_t h, int wide)
{
	const __m128i one = _mm_set1_epi8(1);
	a->c[0] = _mm_adds_epi8(a->c[0], _mm_or_si128(blend_expand16((unsigned)h), one));        // -1 where the bit is set, +1 elsewhere
	a->c[1] = _mm_adds_epi8(a->c[1], _mm_or_si128(blend_expand16((unsigned)(h >> 16)), one));
	if (wide) {
		a->c[2] = _mm_adds_epi8(a->c[2], _mm_or_si128(blend_expand16((unsigned)(h >> 32)), one));
		a->c[3] = _mm_adds_epi8(a->c[3], _mm_or_si128(blend_expand16((unsigned)(h >> 48)), one));
	}
}

static inline uint64_t acc_swap(acc_t *a, uint64_t h, uint64_t old, int wide)
{
	const __m128i one = _mm_set1_epi8(1), all = _mm_set1_epi8(-1);
	uint64_t v;
	int j, nv = wide? 4 : 2;
	acc_add(a, h, wide);
	v = (uint64_t)(unsigned)_mm_movemask_epi8(a->c[0]) | (uint64_t)(unsigned)_mm_movemask_epi8(a->c[1]) << 16;
	if (wide) v |= (uint64_t)(unsigned)_mm_movemask_epi8(a->c[2]) << 32 | (uint64_t)(unsigned)_mm_movemask_epi8(a->c[3]) << 48;
	for (j = 0; j < nv; ++j) // +1 where the bit of `old` is set, -1 elsewhere
		a->c[j] = _mm_adds_epi8(a->c[j], _mm_or_si128(_mm_xor_si128(blend_expand16((unsigned)(old >> (16 * j))), all), one));
	return v;
}

#include "blend_impl.h"

#if defined(__clang__)
#pragma clang attribute pop
#elif defined(__GNUC__)
#pragma GCC pop_options
#endif
#endif
