/* BLEND library, plain C kernel. This is the reference: every other kernel must give the same seeds. */
#include "blend_priv.h"

#define BLEND_KERNEL scalar

typedef struct { int8_t c[64]; } acc_t;

static inline int8_t blend_sat8(int v) { return (int8_t)(v > 127? 127 : v < -128? -128 : v); }

static inline void acc_reset(acc_t *a) { memset(a->c, 0, 64); }

static inline void acc_add(acc_t *a, uint64_t h, int wide)
{
	int b, nb = wide? 64 : 32;
	for (b = 0; b < nb; ++b)
		a->c[b] = blend_sat8(a->c[b] + ((h >> b & 1)? -1 : 1));
}

static inline uint64_t acc_swap(acc_t *a, uint64_t h, uint64_t old, int wide)
{
	int b, nb = wide? 64 : 32;
	uint64_t v = 0;
	for (b = 0; b < nb; ++b) {
		int8_t c = blend_sat8(a->c[b] + ((h >> b & 1)? -1 : 1));
		v |= (uint64_t)(c < 0) << b;
		a->c[b] = blend_sat8(c + ((old >> b & 1)? 1 : -1));
	}
	return v;
}

#include "blend_impl.h"
