/* BLEND library: definitions shared by blend.c and the kernels. A tool that uses the library only needs blend.h. */
#ifndef BLEND_PRIV_H
#define BLEND_PRIV_H

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "blend.h"

extern const unsigned char blend_nt4_table[256];

/* one kernel = the two sketching routines compiled for one instruction set */
typedef int64_t (*blend_sketch_f)(const blend_opt_t *opt, const char *seq, int len, blend_emit_f emit, void *data);

#define BLEND_DECL_KERNEL(name) \
	int64_t blend_sketch_i_##name(const blend_opt_t *opt, const char *seq, int len, blend_emit_f emit, void *data); \
	int64_t blend_sketch_s_##name(const blend_opt_t *opt, const char *seq, int len, blend_emit_f emit, void *data);

BLEND_DECL_KERNEL(scalar)
BLEND_DECL_KERNEL(sse2)
BLEND_DECL_KERNEL(sse41)
BLEND_DECL_KERNEL(avx2)
BLEND_DECL_KERNEL(avx512)
BLEND_DECL_KERNEL(neon)

/* invertible integer hash of minimap2 (Thomas Wang), on the low bits selected by mask */
static inline uint64_t blend_hash64(uint64_t key, uint64_t mask)
{
	key = (~key + (key << 21)) & mask; // key = (key << 21) - key - 1;
	key = key ^ key >> 24;
	key = ((key + (key << 3)) + (key << 8)) & mask; // key * 265
	key = key ^ key >> 14;
	key = ((key + (key << 2)) + (key << 4)) & mask; // key * 21
	key = key ^ key >> 28;
	key = (key + (key << 31)) & mask;
	return key;
}

/* Hash of one k-mer in `bits` bits. With bits >= 2k this is hash64 on `bits` bits. With bits < 2k all 2k bits
 * are hashed (a bijection) and the top `bits` bits are kept, so that every base contributes; masking inside
 * hash64 would make the value depend only on the last bits/2 bases. */
static inline uint64_t blend_kmer_hash(uint64_t kmer, int k, int bits, uint64_t bits_mask)
{
	if (bits >= 2 * k) return blend_hash64(kmer, bits_mask);
	return blend_hash64(kmer, (1ULL << 2 * k) - 1) >> (2 * k - bits);
}

typedef struct { uint64_t x, y; } blend_u128_t; /* x = value<<14 | span; y = pos<<1 | strand */

typedef struct { // a simplified version of kdq (lengths of the last k homopolymer runs)
	int front, count;
	int a[32];
} blend_tq_t;

static inline void blend_tq_push(blend_tq_t *q, int x)
{
	q->a[((q->count++) + q->front) & 0x1f] = x;
}

static inline int blend_tq_shift(blend_tq_t *q)
{
	int x;
	if (q->count == 0) return -1;
	x = q->a[q->front++];
	q->front &= 0x1f;
	--q->count;
	return x;
}

#endif
