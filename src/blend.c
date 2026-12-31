/* BLEND library: options, kernel selection and the public sketching entry points. */
#include <stdio.h>
#include "blend_priv.h"

const unsigned char blend_nt4_table[256] = {
	0, 1, 2, 3,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,
	4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,
	4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,
	4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,
	4, 0, 4, 1,  4, 4, 4, 2,  4, 4, 4, 4,  4, 4, 4, 4,
	4, 4, 4, 4,  3, 3, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,
	4, 0, 4, 1,  4, 4, 4, 2,  4, 4, 4, 4,  4, 4, 4, 4,
	4, 4, 4, 4,  3, 3, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,
	4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,
	4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,
	4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,
	4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,
	4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,
	4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,
	4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,
	4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4,  4, 4, 4, 4
};

/* ---------------- options ---------------- */

void blend_opt_init(blend_opt_t *opt)
{
	opt->k = 15, opt->w = 10, opt->n_neighbors = 5, opt->bits = 0, opt->mode = BLEND_MODE_I, opt->hpc = 0;
}

int blend_opt_check(const blend_opt_t *o)
{
	if (o == 0) return -1;
	if (o->k < 1 || o->k > BLEND_MAX_K) return -2;
	if (o->w < 1 || o->w + o->k >= 8192) return -3;
	if (o->n_neighbors < 1 || o->n_neighbors + o->k >= 8192) return -4;
	if (o->bits < 0 || o->bits > 56) return -5;
	if (o->mode != BLEND_MODE_I && o->mode != BLEND_MODE_S) return -6;
	return 0;
}

const char *blend_strerror(int code)
{
	switch (code) {
	case 0: return "ok";
	case -1: return "no options given";
	case -2: return "k must be between 1 and 28";
	case -3: return "w must be at least 1 and w + k below 8192";
	case -4: return "n_neighbors must be at least 1 and n_neighbors + k below 8192";
	case -5: return "bits must be between 0 (meaning 2k) and 56";
	case -6: return "mode must be BLEND_MODE_I or BLEND_MODE_S";
	case -100: return "out of memory";
	default: return "unknown error";
	}
}

int blend_core_len(const blend_opt_t *o)
{
	if (o->mode == BLEND_MODE_S) return o->k;
	return o->n_neighbors > 1? o->n_neighbors + o->k - 1 : o->k;
}

/* ---------------- kernel selection ---------------- */

typedef struct { const char *name; blend_sketch_f fi, fs; int (*ok)(void); } blend_kernel_t;

static int blend_ok_always(void) { return 1; }

#if (defined(__x86_64__) || defined(_M_X64) || defined(__i386__)) && !defined(BLEND_NO_X86_SIMD)
#define BLEND_X86 1
#if defined(_MSC_VER)
#include <intrin.h>
static void blend_cpuid(int leaf, int sub, unsigned r[4]) { int t[4]; __cpuidex(t, leaf, sub); r[0] = t[0], r[1] = t[1], r[2] = t[2], r[3] = t[3]; }
static uint64_t blend_xcr0(void) { return _xgetbv(0); }
#else
#include <cpuid.h>
static void blend_cpuid(int leaf, int sub, unsigned r[4]) { r[0] = r[1] = r[2] = r[3] = 0; __cpuid_count(leaf, sub, r[0], r[1], r[2], r[3]); }
static uint64_t blend_xcr0(void) { unsigned a, d; __asm__ volatile(".byte 0x0f, 0x01, 0xd0" : "=a"(a), "=d"(d) : "c"(0)); return (uint64_t)d << 32 | a; }
#endif
#ifdef BLEND_HAVE_SSE2
static int blend_ok_sse2(void) { unsigned r[4]; blend_cpuid(1, 0, r); return (r[3] >> 26 & 1) != 0; }
#endif
#ifdef BLEND_HAVE_SSE41
static int blend_ok_sse41(void) { unsigned r[4]; blend_cpuid(1, 0, r); return (r[2] >> 9 & 1) && (r[2] >> 19 & 1); } // SSSE3 and SSE4.1
#endif
#if defined(BLEND_HAVE_AVX2) || defined(BLEND_HAVE_AVX512)
static unsigned blend_max_leaf(void) { unsigned r[4]; blend_cpuid(0, 0, r); return r[0]; }
static int blend_os_avx(uint64_t need) { unsigned r[4]; blend_cpuid(1, 0, r); return (r[2] >> 27 & 1) && (blend_xcr0() & need) == need; } // OSXSAVE and the OS saves these registers
#endif
#ifdef BLEND_HAVE_AVX2
static int blend_ok_avx2(void) { unsigned r[4]; if (blend_max_leaf() < 7 || !blend_os_avx(0x6)) return 0; blend_cpuid(7, 0, r); return (r[1] >> 5 & 1) != 0; }
#endif
#ifdef BLEND_HAVE_AVX512
static int blend_ok_avx512(void) { unsigned r[4]; if (blend_max_leaf() < 7 || !blend_os_avx(0xe6)) return 0; blend_cpuid(7, 0, r); return (r[1] >> 16 & 1) && (r[1] >> 30 & 1); } // AVX-512F and BW
#endif
#endif

/* best first; "scalar" last */
static const blend_kernel_t blend_kernels[] = {
#ifdef BLEND_X86
#ifdef BLEND_HAVE_AVX512
	{ "avx512", blend_sketch_i_avx512, blend_sketch_s_avx512, blend_ok_avx512 },
#endif
#ifdef BLEND_HAVE_AVX2
	{ "avx2", blend_sketch_i_avx2, blend_sketch_s_avx2, blend_ok_avx2 },
#endif
#ifdef BLEND_HAVE_SSE41
	{ "sse4.1", blend_sketch_i_sse41, blend_sketch_s_sse41, blend_ok_sse41 },
#endif
#ifdef BLEND_HAVE_SSE2
	{ "sse2", blend_sketch_i_sse2, blend_sketch_s_sse2, blend_ok_sse2 },
#endif
#endif
#if (defined(__aarch64__) || defined(_M_ARM64)) && defined(BLEND_HAVE_NEON)
	{ "neon", blend_sketch_i_neon, blend_sketch_s_neon, blend_ok_always },
#endif
	{ "scalar", blend_sketch_i_scalar, blend_sketch_s_scalar, blend_ok_always }
};
#define BLEND_N_KERNELS ((int)(sizeof(blend_kernels) / sizeof(blend_kernels[0])))

static const blend_kernel_t *volatile blend_cur = 0;

static const blend_kernel_t *blend_find(const char *name)
{
	int i;
	for (i = 0; i < BLEND_N_KERNELS; ++i) {
		if (name == 0) { if (blend_kernels[i].ok()) return &blend_kernels[i]; }
		else if (strcmp(name, blend_kernels[i].name) == 0) return blend_kernels[i].ok()? &blend_kernels[i] : 0;
	}
	return 0;
}

static const blend_kernel_t *blend_kernel(void)
{
	const blend_kernel_t *k = blend_cur;
	if (k == 0) { // first call: BLEND_SIMD from the environment, else the compile-time default, else the best supported
		const char *env = getenv("BLEND_SIMD");
		if (env && *env && strcmp(env, "auto") != 0) k = blend_find(env);
#ifdef BLEND_SIMD_DEFAULT
		if (k == 0) k = blend_find(BLEND_SIMD_DEFAULT);
#endif
		if (k == 0) k = blend_find(0);
		blend_cur = k; // racing threads compute the same value
	}
	return k;
}

const char *blend_simd_name(void) { return blend_kernel()->name; }

int blend_simd_set(const char *name)
{
	const blend_kernel_t *k;
	if (name == 0 || strcmp(name, "auto") == 0) { blend_cur = blend_find(0); return 0; }
	k = blend_find(name);
	if (k == 0) return -1;
	blend_cur = k;
	return 0;
}

const char *blend_simd_available(void)
{
	static char buf[96];
	int i;
	buf[0] = 0;
	for (i = 0; i < BLEND_N_KERNELS; ++i)
		if (blend_kernels[i].ok()) {
			if (buf[0]) strcat(buf, " ");
			strcat(buf, blend_kernels[i].name);
		}
	return buf;
}

/* ---------------- sketching ---------------- */

int64_t blend_sketch_cb(const blend_opt_t *opt, const char *seq, int len, blend_emit_f emit, void *data)
{
	const blend_kernel_t *k;
	int ret = blend_opt_check(opt);
	if (ret < 0) return ret;
	if (seq == 0 || len <= 0 || emit == 0) return 0;
	k = blend_kernel();
	return opt->mode == BLEND_MODE_S? k->fs(opt, seq, len, emit, data) : k->fi(opt, seq, len, emit, data);
}

typedef struct { blend_seed_v *v; int oom; } blend_push_t;

static void blend_push(void *data, uint64_t hash, uint32_t pos, uint32_t span, int strand)
{
	blend_push_t *p = (blend_push_t*)data;
	blend_seed_v *v = p->v;
	blend_seed_t *s;
	if (p->oom) return;
	if (v->n == v->m) {
		size_t m = v->m? v->m + (v->m >> 1) : 256;
		blend_seed_t *a = (blend_seed_t*)realloc(v->a, m * sizeof(blend_seed_t));
		if (a == 0) { p->oom = 1; return; }
		v->a = a, v->m = m;
	}
	s = &v->a[v->n++];
	s->hash = hash, s->pos = pos, s->span = span, s->strand = (uint32_t)strand;
}

int64_t blend_sketch(const blend_opt_t *opt, const char *seq, int len, blend_seed_v *v)
{
	blend_push_t p;
	int64_t n;
	if (v == 0) return -1;
	p.v = v, p.oom = 0;
	n = blend_sketch_cb(opt, seq, len, blend_push, &p);
	return p.oom? -100 : n;
}

/* ---------------- verification of seed hits ---------------- */

void blend_encode(const char *seq, int len, int rev, uint8_t *out)
{
	int i;
	if (!rev) for (i = 0; i < len; ++i) out[i] = blend_nt4_table[(uint8_t)seq[i]];
	else for (i = 0; i < len; ++i) {
		int c = blend_nt4_table[(uint8_t)seq[len - 1 - i]];
		out[i] = (uint8_t)(c < 4? 3 - c : 4);
	}
}

static inline int blend_ham(const uint8_t *x, const uint8_t *y, int n)
{
	int i, d = 0;
	for (i = 0; i < n; ++i)
		if (x[i] != y[i] || x[i] > 3) ++d;
	return d;
}

/* 1 if the n bases are identical and unambiguous; stops at the first difference */
static inline int blend_same(const uint8_t *x, const uint8_t *y, int n)
{
	int i;
	for (i = 0; i < n; ++i)
		if (x[i] != y[i] || x[i] > 3) return 0;
	return 1;
}

int blend_verify_hit(const uint8_t *qcore, int core_len, const uint8_t *twin, int max_shift, int max_mm, int *shift)
{
	int ad, d, mm;
	if (shift) *shift = 0;
	mm = blend_ham(qcore, twin + max_shift, core_len);
	if (mm == 0) return BLEND_HIT_EXACT;
	for (ad = 1; ad <= max_shift; ++ad) {
		for (d = ad; ; d = -ad) {
			if (blend_same(qcore, twin + (max_shift + d), core_len)) {
				if (shift) *shift = d;
				return BLEND_HIT_SHIFT;
			}
			if (d < 0) break;
		}
	}
	return mm <= max_mm? BLEND_HIT_FUZZY : BLEND_HIT_DROP;
}
