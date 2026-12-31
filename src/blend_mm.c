/* BLEND seeds in minimap2, using the BLEND library. Everything BLEND-specific that minimap2 needs is in this file:
 *   mm_blend_sketch()  seeds of one sequence, in minimap2's mm128_t layout
 *   mm_blend_cut_ok()  is an anchor exact, so that the alignment can be cut there? (BLEND hits are hash matches)
 *   mm_blend_est_err() divergence estimate (the dv tag) for seeds whose spans differ in length
 * The rest of the integration is: index flags that carry the BLEND parameters (minimap.h), three call sites of
 * the sketching routine, a wider seed span (MM_A_SPAN / MM_MZ_SPAN in mmpriv.h), the calls of mm_blend_cut_ok()
 * where the alignment is cut (align.c), a separate index magic, and the command-line options. */
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "mmpriv.h"
#include "kvec.h"
#include "kalloc.h"
#include "blend.h"

static void mm_blend_opt(const int idx_flag, int w, int k, blend_opt_t *o)
{
	o->k = k, o->w = w;
	o->n_neighbors = MM_I_BLEND_N(idx_flag);
	o->bits = MM_I_BLEND_BITS(idx_flag);
	o->mode = (idx_flag & MM_I_BLEND_S)? BLEND_MODE_S : BLEND_MODE_I;
	o->hpc = !!(idx_flag & MM_I_HPC);
}

typedef struct { void *km; mm128_v *p; uint64_t rid; int wide_span; } mm_blend_emit_t;

static void mm_blend_emit(void *data, uint64_t hash, uint32_t pos, uint32_t span, int strand)
{
	mm_blend_emit_t *e = (mm_blend_emit_t*)data;
	mm128_t t;
	t.x = hash << 8 | (span & 0xff);
	t.y = e->rid << 32 | (uint64_t)pos << 1 | (uint64_t)strand;
	if (e->wide_span) t.y |= (uint64_t)(span >> 8 & MM_SPAN_HI_MASK) << 40; // see MM_MZ_SPAN()
	kv_push(mm128_t, e->km, *e->p, t);
}

/* Same contract as mm_sketch(): seeds are appended to p as x = value<<8 | span, y = rid<<32 | lastPos<<1 | strand.
 * A BLEND seed can span more than 255 bases. For query sequences (wide_span != 0; rid is then a segment
 * number below 256) the upper span bits are stored above the segment number in y; index sequences do not need
 * the span. */
void mm_blend_sketch(void *km, const char *str, int len, int w, int k, uint32_t rid, int idx_flag, int wide_span, mm128_v *p)
{
	blend_opt_t o;
	mm_blend_emit_t e;
	if (len <= 0) return;
	mm_blend_opt(idx_flag, w, k, &o);
	e.km = km, e.p = p, e.rid = rid, e.wide_span = wide_span;
	kv_resize(mm128_t, km, *p, p->n + len/w);
	blend_sketch_cb(&o, str, len, mm_blend_emit, &e);
}

/* Are hits of these seeds possibly inexact? Plain minimizers hashed with a bijection (n = 1, bits >= 2k) are exact. */
static int mm_blend_inexact(int idx_flag, int k)
{
	int n = MM_I_BLEND_N(idx_flag), bits = MM_I_BLEND_BITS(idx_flag);
	if (idx_flag & MM_I_BLEND_S) return 1;
	if (n > 1) return 1;
	return bits > 0 && bits < 2 * k;
}

/* collect up to L homopolymer-compressed characters walking back from p (inclusive) down to lo */
static inline int mm_blend_hpc_back(const uint8_t *s, int64_t p, int64_t lo, int L, uint8_t *out, int64_t *span)
{
	int n = 0;
	int64_t p0 = p;
	while (p >= lo && n < L) {
		uint8_t c = s[p];
		out[n++] = c;
		while (p >= lo && s[p] == c) --p;
	}
	*span = p0 - p;
	return n;
}

static inline int mm_blend_ham(const uint8_t *x, const uint8_t *y, int n)
{
	int i, d = 0;
	for (i = 0; i < n; ++i)
		if (x[i] != y[i] || x[i] > 3) ++d;
	return d;
}

#define MM_BLEND_MAX_CMP 64 /* bases compared at most: a cut is at most one k-mer (28 bases) away from the end of the seed */
#define MM_BLEND_MAX_WIN 640

/* May the alignment be cut at this anchor?
 * minimap2 chains the anchors, cuts the alignment near the end of some of them (at least min_ksw_len bases apart) and
 * aligns each piece from cut to cut. A cut forces the alignment through that point, which is right if the seed match is
 * exact there. A match of BLEND seeds is a match of hash values: the two seeds can differ, or be shifted by some bases,
 * and a cut there would add gaps that are not needed. So the seed is compared with the reference right before a cut:
 *   exact       the alignment is cut there, as in minimap2
 *   not exact   it is not: the piece goes on to the next anchor, so the alignment goes through the region of the seed
 *               (up to ten times min_ksw_len; then the alignment is cut at any anchor, which keeps the pieces small)
 * Compared are the last bases of the seed: the whole seed for BLEND-I, the newest linked k-mer for BLEND-S (at_start: the
 * first bases instead, for short reads, whose alignment starts at the start of the first anchor). With homopolymer
 * compression the compressed bases are compared. qseq0[]: the read on both strands, encoded. */
int mm_blend_cut_ok(const mm_mapopt_t *opt, const mm_idx_t *mi, int qlen, uint8_t *const qseq0[2], const mm128_t *a, int at_start)
{
	const int rid = a->x << 1 >> 33, rev = a->x >> 63, qstrand = !!(opt->flag & MM_F_QSTRAND), span = MM_A_SPAN(a->y);
	const uint8_t *q = qseq0[qstrand? 0 : rev];
	const int64_t len = mi->seq[rid].len;
	int64_t re = (int32_t)a->x, qe = (int32_t)a->y, n, i;
	uint8_t t[MM_BLEND_MAX_WIN], qc[MM_BLEND_MAX_CMP], rc[MM_BLEND_MAX_CMP];
	blend_opt_t o;
	int L;

	if ((opt->flag & MM_F_NO_BLEND_VERIFY) || !mm_blend_inexact(mi->flag, mi->k)) return 1;
	mm_blend_opt(mi->flag, mi->w, mi->k, &o);
	L = blend_core_len(&o);
	if (L > MM_BLEND_MAX_CMP) L = MM_BLEND_MAX_CMP;
	if (at_start && span > L) re -= span - L, qe -= span - L;
	n = mi->flag & MM_I_HPC? 4 * (int64_t)span + 64 : L; // reference bases to look at
	if (n > MM_BLEND_MAX_WIN) n = MM_BLEND_MAX_WIN;
	if (qe < L - 1 || qe >= qlen || re < L - 1 || re >= len) return 0;
	if (n > re + 1) n = re + 1;
	if (qstrand) mm_idx_getseq2(mi, rev, rid, re + 1 - n, re + 1, t);
	else mm_idx_getseq(mi, rid, re + 1 - n, re + 1, t);
	if (mi->flag & MM_I_HPC) {
		int64_t sq, sr;
		return mm_blend_hpc_back(q, qe, 0, L, qc, &sq) == L && mm_blend_hpc_back(t, n - 1, 0, L, rc, &sr) == L && mm_blend_ham(qc, rc, L) == 0;
	}
	for (i = 0; i < L; ++i)
		if (t[i] != q[qe + 1 - L + i] || t[i] > 3) return 0;
	return 1;
}

/* Let the alignment of a chain start and end at anchors that are exact there: a[*as] and a[*as + *cnt - 1]. The ends are
 * extended from these two anchors. The search goes up to ten times min_ksw_len into the chain. If there is no exact anchor,
 * that end stays where it is, so a chain without any exact anchor keeps both ends and always gets an alignment. */
void mm_blend_trim_ends(const mm_mapopt_t *opt, const mm_idx_t *mi, int qlen, uint8_t *const qseq0[2], const mm128_t *a, int at_start, int32_t *as, int32_t *cnt)
{
	const int32_t max = opt->min_ksw_len * 10, st0 = *as, en0 = *as + *cnt - 1;
	int32_t i, st = st0, en = en0;
	for (i = st0; i <= en0 && (int32_t)a[i].x - (int32_t)a[st0].x < max && (int32_t)a[i].y - (int32_t)a[st0].y < max; ++i)
		if (mm_blend_cut_ok(opt, mi, qlen, qseq0, &a[i], at_start)) { st = i; break; }
	for (i = en0; i >= st && (int32_t)a[en0].x - (int32_t)a[i].x < max && (int32_t)a[en0].y - (int32_t)a[i].y < max; --i)
		if (mm_blend_cut_ok(opt, mi, qlen, qseq0, &a[i], 0)) { en = i; break; }
	*as = st, *cnt = en - st + 1;
}

/* The forward-strand query coordinate that identifies the query seed of an anchor: the last base of the seed
 * for an anchor on the forward strand, the first base for an anchor on the reverse strand (there a[].y is the
 * last base on the reversed query, which is the first base on the forward strand). */
static inline int32_t mm_blend_seed_key(int32_t qlen, const mm128_t *a)
{
	int32_t x = (int32_t)a->y;
	return a->x >> 63? qlen - 1 - x : x;
}

static int32_t mm_blend_key_search(int32_t x, int32_t n, const uint64_t *keys) // keys[]: key << 32 | index, sorted
{
	int32_t L = 0, R = n - 1;
	while (L <= R) {
		int32_t m = ((uint64_t)L + R) >> 1, y = (int32_t)(keys[m] >> 32);
		if (y < x) L = m + 1;
		else if (y > x) R = m - 1;
		else return m;
	}
	return -1;
}

/* Divergence estimate (the dv tag) for BLEND seeds: mm_est_err() of minimap2 with the two changes that seeds
 * with spans of different lengths (BLEND-S) need.
 *   - minimap2 walks the query seeds by their last base. A chain on the reverse strand lists its anchors by the
 *     first base of the query seed, and with spans of different lengths that is another order, so most anchors
 *     of such a chain were not found and dv came out about ten times too high. Here the query seeds are looked
 *     up by their last base for forward chains and by their first base for reverse chains.
 *   - the number of bases that must be identical for a seed to match is the whole seed for BLEND-I, but only
 *     the linked k-mers (not the bases between them) for BLEND-S. */
void mm_blend_est_err(const mm_idx_t *mi, int qlen, int n_regs, mm_reg1_t *regs, const mm128_t *a, int32_t n, const uint64_t *mini_pos)
{
	const int is_strobe = !!(mi->flag & MM_I_BLEND_S), nk = MM_I_BLEND_N(mi->flag) * mi->k;
	uint64_t sum_k = 0, *end_keys, *st_keys;
	float avg_k;
	int i;

	if (n == 0) return;
	end_keys = (uint64_t*)malloc((size_t)n * 16);
	st_keys = end_keys + n;
	for (i = 0; i < n; ++i) {
		int32_t span = mini_pos[i] >> 32 & MM_SPAN_MASK, end = (int32_t)mini_pos[i];
		sum_k += is_strobe && nk < span? nk : span;
		end_keys[i] = (uint64_t)end << 32 | (uint32_t)i;
		st_keys[i] = (uint64_t)(end - span + 1) << 32 | (uint32_t)i;
	}
	avg_k = (float)sum_k / n;
	radix_sort_64(end_keys, end_keys + n);
	radix_sort_64(st_keys, st_keys + n);

	for (i = 0; i < n_regs; ++i) {
		mm_reg1_t *r = &regs[i];
		const uint64_t *keys = r->rev? st_keys : end_keys;
		int32_t st, en, j, k, n_match, n_tot, l_ref;
		r->div = -1.0f;
		if (r->cnt == 0) continue;
		st = en = mm_blend_key_search(mm_blend_seed_key(qlen, r->rev? &a[r->as + r->cnt - 1] : &a[r->as]), n, keys);
		if (st < 0) {
			if (mm_verbose >= 2)
				fprintf(stderr, "[WARNING] logic inconsistency in mm_blend_est_err(). Please contact the developer.\n");
			continue;
		}
		l_ref = mi->seq[r->rid].len;
		for (k = 1, j = st + 1, n_match = 1; j < n && k < r->cnt; ++j) {
			int32_t x = mm_blend_seed_key(qlen, r->rev? &a[r->as + r->cnt - 1 - k] : &a[r->as + k]);
			if (x == (int32_t)(keys[j] >> 32))
				++k, en = j, ++n_match;
		}
		n_tot = en - st + 1;
		if (r->qs > avg_k && r->rs > avg_k) ++n_tot;
		if (qlen - r->qs > avg_k && l_ref - r->re > avg_k) ++n_tot;
		r->div = n_match >= n_tot? 0.0f : (float)(1.0 - pow((double)n_match / n_tot, 1.0 / avg_k));
	}
	free(end_keys);
}
