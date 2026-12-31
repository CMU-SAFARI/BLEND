/* BLEND library: generates BLEND seeds (fuzzy, SimHash-based seeds for genome analysis).
 *
 * A BLEND seed is the SimHash of several k-mer hash values: every bit of the seed value is the
 * majority vote of that bit over the hashed k-mers, so two k-mer sets that differ in a few k-mers
 * can get the same value and match with a single hash-table lookup.
 *   BLEND-I  the k-mers are a minimizer k-mer's window of n_neighbors consecutive, overlapping k-mers
 *            (seed span n_neighbors + k - 1 bases); the seed is then selected like a minimizer
 *   BLEND-S  the k-mers are n_neighbors consecutive (w,k)-minimizers of the same strand (seed span from
 *            the first base of the oldest minimizer to the last base of the newest one)
 * With n_neighbors = 1 and bits = 2k, BLEND-I seeds are exactly minimap2's (w,k)-minimizers.
 *
 * The library only makes seeds. Index, chaining and alignment stay in the host tool; see README.md for
 * what a host has to take care of (span width, seed hits are not exact matches).
 */
#ifndef BLEND_H
#define BLEND_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BLEND_VERSION "1.1" /* one version for the library and for the program blend */

#define BLEND_MODE_I 0 /* immediately overlapping k-mers around a minimizer-like k-mer */
#define BLEND_MODE_S 1 /* linked same-strand minimizers (strobemer-like) */

#define BLEND_MAX_K     28    /* k-mers are packed into 56 bits */
#ifndef BLEND_SPAN_BITS
#define BLEND_SPAN_BITS 14    /* seeds spanning more than 2^14 - 1 bases are not produced */
#endif
#if BLEND_SPAN_BITS > 14
#error "BLEND_SPAN_BITS: the span of a seed gets at most 14 bits, so that 50 bits remain for its hash value"
#endif
#define BLEND_HASH_BITS (64 - BLEND_SPAN_BITS)    /* the seed value keeps the remaining bits: 50 with a span of 14 bits */

typedef struct {
	int k;           /* k-mer length, 1..28 */
	int w;           /* window: one seed (BLEND-I) or one minimizer (BLEND-S) per w consecutive k-mers */
	int n_neighbors; /* k-mers combined into one seed; 1 with BLEND-I gives plain minimizers */
	int bits;        /* hash bits per k-mer, 1..56; 0 means 2k. Values above 50 are cut to 50 in the seed value */
	int mode;        /* BLEND_MODE_I or BLEND_MODE_S */
	int hpc;         /* 1: k-mers in homopolymer-compressed space */
} blend_opt_t;

typedef struct {
	uint64_t hash;   /* seed value: look this up in a hash table */
	uint32_t pos;    /* 0-based position of the LAST base of the seed on the input sequence */
	uint32_t span;   /* bases covered: the seed occupies [pos - span + 1, pos] */
	uint32_t strand; /* 0 if the seed was read from the given strand, 1 from its reverse complement */
} blend_seed_t;

typedef struct { size_t n, m; blend_seed_t *a; } blend_seed_v;

/* Called once per seed, in the order the seeds are selected along the sequence. */
typedef void (*blend_emit_f)(void *data, uint64_t hash, uint32_t pos, uint32_t span, int strand);

/* Defaults: BLEND-I, k=15, w=10, n_neighbors=5, bits=0 (2k), no HPC. */
void blend_opt_init(blend_opt_t *opt);

/* 0 if the options are valid; otherwise a negative code (see blend_strerror()). */
int blend_opt_check(const blend_opt_t *opt);
const char *blend_strerror(int code);

/* Sketch one sequence (ASCII, any case; characters other than ACGT/U break k-mers). Returns the number of
 * seeds, or a negative error code. blend_sketch() appends to v (set v->n = 0 to start over; free(v->a) when
 * done); blend_sketch_cb() calls emit() for every seed and allocates nothing the caller has to free. */
int64_t blend_sketch(const blend_opt_t *opt, const char *seq, int len, blend_seed_v *v);
int64_t blend_sketch_cb(const blend_opt_t *opt, const char *seq, int len, blend_emit_f emit, void *data);

/* ---- seed hits are hash matches, not exact matches: verification ---- */

/* Number of bases at the END of a seed whose exact match makes a hit trustworthy ("core"):
 * BLEND-I: the whole seed, n_neighbors + k - 1; BLEND-S: the newest minimizer, k. (Not for HPC seeds.) */
int blend_core_len(const blend_opt_t *opt);

#define BLEND_HIT_EXACT 0 /* cores are identical */
#define BLEND_HIT_SHIFT 1 /* identical after moving the target by *shift bases (adjacent windows with one value) */
#define BLEND_HIT_FUZZY 2 /* at most max_mm mismatches on the given diagonal: a genuine fuzzy match */
#define BLEND_HIT_DROP  3 /* unrelated hash collision */

/* Check one seed hit. qcore: the core_len query bases ending at the seed end, on the strand of the hit.
 * twin: core_len + 2*max_shift target bases, so that twin + max_shift is the target core at the hit position.
 * Bases are codes 0..3; any other value never matches. On BLEND_HIT_SHIFT, *shift is the offset to add to
 * the target position.
 * Most hits are exact, so the cheap way is two calls: first with max_shift = 0 and only the core_len target
 * bases at the hit; only if that is not BLEND_HIT_EXACT, fetch the wider window and call again with the real
 * max_shift (the second result is the final one). */
int blend_verify_hit(const uint8_t *qcore, int core_len, const uint8_t *twin, int max_shift, int max_mm, int *shift);

/* ASCII to codes 0..3 (4 for anything else); rev != 0 writes the reverse complement. */
void blend_encode(const char *seq, int len, int rev, uint8_t *out);

/* ---- SIMD kernels ---- */

/* The SimHash vote counters have one implementation per instruction set; all give identical seeds. The best
 * one the CPU supports is chosen at the first call. blend_simd_set() overrides it ("scalar", "sse2", "sse4.1",
 * "avx2", "avx512", "neon"; NULL or "auto" for the default); it returns 0 on success and -1 if that kernel
 * is not compiled in or not supported by this CPU. Not thread-safe against concurrent sketching.
 * The environment variable BLEND_SIMD, if set, selects the kernel at the first call. */
const char *blend_simd_name(void);
int blend_simd_set(const char *name);
/* Space-separated names of the kernels this build can run on this CPU. */
const char *blend_simd_available(void);

#ifdef __cplusplus
}
#endif

#endif
