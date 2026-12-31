/* BLEND library, AVX2 kernel. Two vectors of 32 signed 8-bit counters. */
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__)
#include <immintrin.h>
#include "blend_priv.h"
/* Everything below is compiled for this instruction set whatever the compiler flags are (gcc >= 4.9,
 * clang >= 5), so the file needs no special flags; -mavx2 does no harm and is what other compilers need. */
#if defined(__clang__)
#pragma clang attribute push(__attribute__((target("avx2"))), apply_to = function)
#elif defined(__GNUC__)
#pragma GCC push_options
#pragma GCC target("avx2")
#endif

#define BLEND_KERNEL avx2

typedef struct { __m256i lsb, msb; } acc_t;

/* 32 bits -> 32 bytes: 0xff where the bit is set (https://stackoverflow.com/a/21673221) */
static inline __m256i blend_expand32(uint32_t x)
{
	const __m256i shuffle = _mm256_setr_epi64x(0x0000000000000000LL, 0x0101010101010101LL, 0x0202020202020202LL, 0x0303030303030303LL);
	const __m256i bit_mask = _mm256_set1_epi64x(0x7fbfdfeff7fbfdfeLL);
	__m256i v = _mm256_shuffle_epi8(_mm256_set1_epi32((int)x), shuffle);
	return _mm256_cmpeq_epi8(_mm256_or_si256(v, bit_mask), _mm256_set1_epi64x(-1));
}

static inline void acc_reset(acc_t *a) { a->lsb = a->msb = _mm256_setzero_si256(); }

static inline void acc_add(acc_t *a, uint64_t h, int wide)
{
	const __m256i one = _mm256_set1_epi8(1), neg = _mm256_set1_epi8(-1);
	a->lsb = _mm256_adds_epi8(a->lsb, _mm256_blendv_epi8(one, neg, blend_expand32((uint32_t)h)));
	if (wide) a->msb = _mm256_adds_epi8(a->msb, _mm256_blendv_epi8(one, neg, blend_expand32((uint32_t)(h >> 32))));
}

static inline uint64_t acc_swap(acc_t *a, uint64_t h, uint64_t old, int wide)
{
	const __m256i one = _mm256_set1_epi8(1), neg = _mm256_set1_epi8(-1);
	uint64_t v;
	a->lsb = _mm256_adds_epi8(a->lsb, _mm256_blendv_epi8(one, neg, blend_expand32((uint32_t)h)));
	v = (uint64_t)(uint32_t)_mm256_movemask_epi8(a->lsb);
	a->lsb = _mm256_adds_epi8(a->lsb, _mm256_blendv_epi8(neg, one, blend_expand32((uint32_t)old)));
	if (wide) {
		a->msb = _mm256_adds_epi8(a->msb, _mm256_blendv_epi8(one, neg, blend_expand32((uint32_t)(h >> 32))));
		v |= (uint64_t)(uint32_t)_mm256_movemask_epi8(a->msb) << 32;
		a->msb = _mm256_adds_epi8(a->msb, _mm256_blendv_epi8(neg, one, blend_expand32((uint32_t)(old >> 32))));
	}
	return v;
}

#include "blend_impl.h"

#if defined(__clang__)
#pragma clang attribute pop
#elif defined(__GNUC__)
#pragma GCC pop_options
#endif
#endif
