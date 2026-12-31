/* BLEND library, AVX-512 (F + BW) kernel. One vector of 64 signed 8-bit counters; hash bits are used as a byte mask. */
#if defined(__x86_64__) || defined(_M_X64)
#include <immintrin.h>
#include "blend_priv.h"
/* Everything below is compiled for this instruction set whatever the compiler flags are (gcc >= 4.9,
 * clang >= 5), so the file needs no special flags; -mavx512f -mavx512bw does no harm and is what other compilers need. */
#if defined(__clang__)
#pragma clang attribute push(__attribute__((target("avx512f,avx512bw"))), apply_to = function)
#elif defined(__GNUC__)
#pragma GCC push_options
#pragma GCC target("avx512f,avx512bw")
#endif

#define BLEND_KERNEL avx512

typedef struct { __m512i c; } acc_t;

static inline void acc_reset(acc_t *a) { a->c = _mm512_setzero_si512(); }

static inline void acc_add(acc_t *a, uint64_t h, int wide)
{
	if (!wide) h &= 0xffffffffULL;
	a->c = _mm512_adds_epi8(a->c, _mm512_mask_blend_epi8((__mmask64)h, _mm512_set1_epi8(1), _mm512_set1_epi8(-1)));
}

static inline uint64_t acc_swap(acc_t *a, uint64_t h, uint64_t old, int wide)
{
	uint64_t v;
	if (!wide) h &= 0xffffffffULL, old &= 0xffffffffULL;
	a->c = _mm512_adds_epi8(a->c, _mm512_mask_blend_epi8((__mmask64)h, _mm512_set1_epi8(1), _mm512_set1_epi8(-1)));
	v = (uint64_t)_mm512_movepi8_mask(a->c);
	a->c = _mm512_adds_epi8(a->c, _mm512_mask_blend_epi8((__mmask64)old, _mm512_set1_epi8(-1), _mm512_set1_epi8(1)));
	return wide? v : v & 0xffffffffULL;
}

#include "blend_impl.h"

#if defined(__clang__)
#pragma clang attribute pop
#elif defined(__GNUC__)
#pragma GCC pop_options
#endif
#endif
