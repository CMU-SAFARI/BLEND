/* BLEND library, SSE4.1 (with SSSE3 byte shuffles) kernel. Four vectors of 16 signed 8-bit counters. */
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__)
#include <smmintrin.h>
#include "blend_priv.h"
/* Everything below is compiled for this instruction set whatever the compiler flags are (gcc >= 4.9,
 * clang >= 5), so the file needs no special flags; -msse4.1 does no harm and is what other compilers need. */
#if defined(__clang__)
#pragma clang attribute push(__attribute__((target("sse4.1"))), apply_to = function)
#elif defined(__GNUC__)
#pragma GCC push_options
#pragma GCC target("sse4.1")
#endif

#define BLEND_KERNEL sse41

typedef struct { __m128i c[4]; } acc_t;

static inline __m128i blend_expand16(unsigned x)
{
	const __m128i sel = _mm_set_epi8((char)0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01, (char)0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01);
	const __m128i shuf = _mm_set_epi8(1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0);
	__m128i v = _mm_shuffle_epi8(_mm_cvtsi32_si128((int)(x & 0xffff)), shuf);
	return _mm_cmpeq_epi8(_mm_and_si128(v, sel), sel);
}

static inline void acc_reset(acc_t *a) { a->c[0] = a->c[1] = a->c[2] = a->c[3] = _mm_setzero_si128(); }

static inline void acc_add(acc_t *a, uint64_t h, int wide)
{
	const __m128i one = _mm_set1_epi8(1), neg = _mm_set1_epi8(-1);
	a->c[0] = _mm_adds_epi8(a->c[0], _mm_blendv_epi8(one, neg, blend_expand16((unsigned)h)));
	a->c[1] = _mm_adds_epi8(a->c[1], _mm_blendv_epi8(one, neg, blend_expand16((unsigned)(h >> 16))));
	if (wide) {
		a->c[2] = _mm_adds_epi8(a->c[2], _mm_blendv_epi8(one, neg, blend_expand16((unsigned)(h >> 32))));
		a->c[3] = _mm_adds_epi8(a->c[3], _mm_blendv_epi8(one, neg, blend_expand16((unsigned)(h >> 48))));
	}
}

static inline uint64_t acc_swap(acc_t *a, uint64_t h, uint64_t old, int wide)
{
	const __m128i one = _mm_set1_epi8(1), neg = _mm_set1_epi8(-1);
	uint64_t v;
	int j, nv = wide? 4 : 2;
	acc_add(a, h, wide);
	v = (uint64_t)(unsigned)_mm_movemask_epi8(a->c[0]) | (uint64_t)(unsigned)_mm_movemask_epi8(a->c[1]) << 16;
	if (wide) v |= (uint64_t)(unsigned)_mm_movemask_epi8(a->c[2]) << 32 | (uint64_t)(unsigned)_mm_movemask_epi8(a->c[3]) << 48;
	for (j = 0; j < nv; ++j)
		a->c[j] = _mm_adds_epi8(a->c[j], _mm_blendv_epi8(neg, one, blend_expand16((unsigned)(old >> (16 * j)))));
	return v;
}

#include "blend_impl.h"

#if defined(__clang__)
#pragma clang attribute pop
#elif defined(__GNUC__)
#pragma GCC pop_options
#endif
#endif
