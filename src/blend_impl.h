/* The two sketching routines of the BLEND library, written against a "vote accumulator" that each kernel file defines
 * before including this file:
 *
 *   BLEND_KERNEL                      kernel name (scalar, sse2, sse41, avx2, avx512, neon)
 *   acc_t                             64 signed 8-bit vote counters, one per hash bit
 *   acc_reset(acc_t *a)               all counters to 0
 *   acc_add(acc_t *a, h, wide)        add the votes of hash h: +1 where the bit is 0, -1 where it is 1
 *                                     (saturating); only bits 0..31 unless wide
 *   acc_swap(acc_t *a, h, old, wide)  add the votes of h, read the value (bit = 1 where the counter is
 *                                     negative), then take the votes of `old` out again; returns the value
 */
#include "blend_priv.h"

#define BLEND_CAT_(a, b) a##b
#define BLEND_CAT(a, b) BLEND_CAT_(a, b)
#define BLEND_FN(base) BLEND_CAT(base, BLEND_KERNEL)

#define BLEND_EMIT(v) (emit(data, (v).x >> BLEND_SPAN_BITS, (uint32_t)(v).y >> 1, (uint32_t)((v).x & ((1U << BLEND_SPAN_BITS) - 1)), (int)((v).y & 1)), ++n_out)

typedef struct { uint64_t x, y; uint32_t i; uint16_t k; } blend_ring_t; /* hashes of a k-mer on both strands, its end and span */

/* BLEND-I: a seed is the SimHash of the n_neighbors consecutive k-mers ending at a position; one seed is
 * kept per window of w positions, like a minimizer. */
int64_t BLEND_FN(blend_sketch_i_)(const blend_opt_t *o, const char *str, int len, blend_emit_f emit, void *data)
{
	const int k = o->k, w = o->w, n_neighbors = o->n_neighbors, is_hpc = o->hpc;
	const int blndK = o->bits > 0? o->bits : 2 * k;
	const int bk = n_neighbors + k < 30? n_neighbors + k - 1 : 28; // the seed's own k-mer, capped at 28 bases; decides the strand
	const int wide = blndK > 32;
	const uint64_t shift1 = 2 * (k - 1), bshift1 = 2 * (bk - 1), mask = (1ULL << 2 * k) - 1, bkmask = (1ULL << 2 * bk) - 1, blndMask = (1ULL << blndK) - 1;
	uint64_t kmer[2] = {0, 0}, hkmer[2] = {0, 0}, bkmer[2] = {0, 0}, blendVal[2] = {0, 0};
	int i, j, l, buf_pos, min_pos, kmer_span = 0, tot_span, f_blendpos;
	int64_t n_out = 0;
	blend_u128_t *buf, min = { UINT64_MAX, UINT64_MAX };
	blend_ring_t *ring;
	blend_tq_t tq;
	acc_t facc, racc; // votes of the forward and of the reverse-complement k-mers

	buf = (blend_u128_t*)malloc((size_t)w * sizeof(blend_u128_t) + (size_t)n_neighbors * sizeof(blend_ring_t));
	if (buf == 0) return -100;
	ring = (blend_ring_t*)(buf + w);
	memset(buf, 0xff, (size_t)w * sizeof(blend_u128_t));
	memset(ring, 0, (size_t)n_neighbors * sizeof(blend_ring_t));
	memset(&tq, 0, sizeof(blend_tq_t));
	acc_reset(&facc), acc_reset(&racc);

	for (i = l = f_blendpos = buf_pos = min_pos = 0; i < len; ++i) {
		int c = blend_nt4_table[(uint8_t)str[i]];
		blend_u128_t info = { UINT64_MAX, UINT64_MAX };
		if (c < 4) { // not an ambiguous base
			int z;
			if (is_hpc) {
				int skip_len = 1;
				if (i + 1 < len && blend_nt4_table[(uint8_t)str[i + 1]] == c) {
					for (skip_len = 2; i + skip_len < len; ++skip_len)
						if (blend_nt4_table[(uint8_t)str[i + skip_len]] != c)
							break;
					i += skip_len - 1; // put $i at the end of the current homopolymer run
				}
				blend_tq_push(&tq, skip_len);
				kmer_span += skip_len;
				if (tq.count > k) kmer_span -= blend_tq_shift(&tq);
			} else kmer_span = l + 1 < k? l + 1 : k;

			kmer[0] = (kmer[0] << 2 | c) & mask;              // forward k-mer
			kmer[1] = (kmer[1] >> 2) | (3ULL ^ c) << shift1;  // reverse k-mer
			bkmer[0] = (bkmer[0] << 2 | c) & bkmask;
			bkmer[1] = (bkmer[1] >> 2) | (3ULL ^ c) << bshift1;
			if (bkmer[0] == bkmer[1]) continue; // skip "symmetric k-mers" as we don't know the strand
			z = bkmer[0] < bkmer[1]? 0 : 1; // strand

			++l;
			if (l >= k && kmer_span < 256) {
				hkmer[0] = blend_kmer_hash(kmer[0], k, blndK, blndMask);
				hkmer[1] = blend_kmer_hash(kmer[1], k, blndK, blndMask);
				ring[f_blendpos].x = hkmer[0];
				ring[f_blendpos].y = hkmer[1];
				ring[f_blendpos].k = (uint16_t)kmer_span;
				ring[f_blendpos].i = (uint32_t)i;
				if (++f_blendpos == n_neighbors) f_blendpos = 0; // now points to the oldest k-mer of the seed
				if (l >= n_neighbors + k - 1) {
					blendVal[0] = acc_swap(&facc, hkmer[0], ring[f_blendpos].x, wide);
					blendVal[1] = acc_swap(&racc, hkmer[1], ring[f_blendpos].y, wide);
					tot_span = (int)((uint32_t)i - ring[f_blendpos].i + (uint32_t)ring[f_blendpos].k);
					info.x = blendVal[z] << BLEND_SPAN_BITS | (uint64_t)(int64_t)tot_span;
					info.y = (uint64_t)(uint32_t)i << 1 | (uint64_t)z;
				} else {
					acc_add(&facc, hkmer[0], wide);
					acc_add(&racc, hkmer[1], wide);
				}
			}
		} else { // ambiguous base: restart the window, including the vote counters (their k-mers are never taken out otherwise)
			l = 0, tq.count = tq.front = 0, kmer_span = 0;
			acc_reset(&facc), acc_reset(&racc);
		}
		buf[buf_pos] = info; // need to do this here as appropriate buf_pos and buf[buf_pos] are needed below

		if (l == w + k - 1 && min.x != UINT64_MAX) { // special case for the first window - because identical k-mers are not stored yet
			for (j = buf_pos + 1; j < w; ++j)
				if (min.x == buf[j].x && buf[j].y != min.y) BLEND_EMIT(buf[j]);
			for (j = 0; j < buf_pos; ++j)
				if (min.x == buf[j].x && buf[j].y != min.y) BLEND_EMIT(buf[j]);
		}
		if (info.x <= min.x) { // a new minimum; then write the old min
			if (l >= w + k && min.x != UINT64_MAX) BLEND_EMIT(min);
			min = info, min_pos = buf_pos;
		} else if (buf_pos == min_pos) { // old min has moved outside the window
			if (l >= w + k - 1 && min.x != UINT64_MAX) BLEND_EMIT(min);
			for (j = buf_pos + 1, min.x = UINT64_MAX; j < w; ++j) // the two loops are necessary when there are identical k-mers
				if (min.x >= buf[j].x) min = buf[j], min_pos = j; // >= is important s.t. min is always the closest k-mer
			for (j = 0; j <= buf_pos; ++j)
				if (min.x >= buf[j].x) min = buf[j], min_pos = j;
			if (l >= w + k - 1 && min.x != UINT64_MAX) { // write identical k-mers
				for (j = buf_pos + 1; j < w; ++j) // these two loops make sure the output is sorted
					if (min.x == buf[j].x && min.y != buf[j].y) BLEND_EMIT(buf[j]);
				for (j = 0; j <= buf_pos; ++j)
					if (min.x == buf[j].x && min.y != buf[j].y) BLEND_EMIT(buf[j]);
			}
		}
		if (++buf_pos == w) buf_pos = 0;
	}
	if (min.x != UINT64_MAX) BLEND_EMIT(min);
	free(buf);
	return n_out;
}

/* state of one strand's BLEND-S window: the last n_neighbors same-strand minimizers and their votes */
typedef struct {
	blend_u128_t *buf; // x = minimizer hash<<14 | k-mer span; y = position of the minimizer's last base
	int pos;           // next slot to write; after a write it points to the oldest minimizer
	uint64_t nm;       // number of minimizers linked so far
	acc_t acc;
} BLEND_FN(blend_sb_);

/* Link minimizer m into its strand's window; once n_neighbors minimizers are linked, emit a seed:
 * value = SimHash(n minimizer hashes), span = newest minimizer end - oldest minimizer start + 1, position and
 * strand of the newest minimizer. Seeds whose span does not fit BLEND_SPAN_BITS are not emitted. */
static inline void BLEND_FN(blend_sb_link_)(const blend_u128_t *m, BLEND_FN(blend_sb_) *sb, int n_neighbors, int wide, blend_emit_f emit, void *data, int64_t *n_out_)
{
	const uint64_t sMask = (1ULL << BLEND_SPAN_BITS) - 1;
	uint64_t newest = (uint32_t)m->y >> 1;
	int64_t n_out = 0;
	sb->buf[sb->pos].x = m->x;
	sb->buf[sb->pos].y = newest;
	if (++sb->pos == n_neighbors) sb->pos = 0;
	if (++sb->nm >= (uint64_t)n_neighbors) {
		const blend_u128_t *oldest = &sb->buf[sb->pos];
		uint64_t blendVal = acc_swap(&sb->acc, m->x >> BLEND_SPAN_BITS, oldest->x >> BLEND_SPAN_BITS, wide);
		uint64_t span = newest - oldest->y + (oldest->x & sMask);
		if (span <= sMask) {
			blend_u128_t info;
			info.x = blendVal << BLEND_SPAN_BITS | span;
			info.y = m->y;
			BLEND_EMIT(info);
		}
	} else acc_add(&sb->acc, m->x >> BLEND_SPAN_BITS, wide);
	*n_out_ += n_out;
}

/* BLEND-S: (w,k)-minimizers as in minimap2 (hashed with `bits` bits); a seed is the SimHash of n_neighbors
 * consecutive minimizers of the same strand. */
int64_t BLEND_FN(blend_sketch_s_)(const blend_opt_t *o, const char *str, int len, blend_emit_f emit, void *data)
{
	const int k = o->k, w = o->w, n_neighbors = o->n_neighbors, is_hpc = o->hpc;
	const int blndK = o->bits > 0? o->bits : 2 * k;
	const int wide = blndK > 32;
	const uint64_t shift1 = 2 * (k - 1), mask = (1ULL << 2 * k) - 1, blndMask = (1ULL << blndK) - 1;
	uint64_t kmer[2] = {0, 0};
	int i, j, l, buf_pos, min_pos, kmer_span = 0;
	int64_t n_out = 0;
	blend_u128_t *buf, min = { UINT64_MAX, UINT64_MAX };
	blend_tq_t tq;
	BLEND_FN(blend_sb_) sb[2]; // one window per strand (0: forward, 1: reverse)

	buf = (blend_u128_t*)malloc(((size_t)w + 2 * (size_t)n_neighbors) * sizeof(blend_u128_t));
	if (buf == 0) return -100;
	memset(buf, 0xff, (size_t)w * sizeof(blend_u128_t));
	memset(buf + w, 0, 2 * (size_t)n_neighbors * sizeof(blend_u128_t));
	memset(&tq, 0, sizeof(blend_tq_t));
	sb[0].buf = buf + w, sb[1].buf = buf + w + n_neighbors;
	for (j = 0; j < 2; ++j) {
		sb[j].pos = 0, sb[j].nm = 0;
		acc_reset(&sb[j].acc);
	}

#define BLEND_SB_LINK(m) BLEND_FN(blend_sb_link_)(&(m), &sb[(m).y & 1], n_neighbors, wide, emit, data, &n_out)
	for (i = l = buf_pos = min_pos = 0; i < len; ++i) {
		int c = blend_nt4_table[(uint8_t)str[i]];
		blend_u128_t f_info = { UINT64_MAX, UINT64_MAX };
		if (c < 4) { // not an ambiguous base
			int z;
			if (is_hpc) {
				int skip_len = 1;
				if (i + 1 < len && blend_nt4_table[(uint8_t)str[i + 1]] == c) {
					for (skip_len = 2; i + skip_len < len; ++skip_len)
						if (blend_nt4_table[(uint8_t)str[i + skip_len]] != c)
							break;
					i += skip_len - 1; // put $i at the end of the current homopolymer run
				}
				blend_tq_push(&tq, skip_len);
				kmer_span += skip_len;
				if (tq.count > k) kmer_span -= blend_tq_shift(&tq);
			} else kmer_span = l + 1 < k? l + 1 : k;

			kmer[0] = (kmer[0] << 2 | c) & mask;             // forward k-mer
			kmer[1] = (kmer[1] >> 2) | (3ULL ^ c) << shift1; // reverse k-mer
			if (kmer[0] == kmer[1]) continue; // skip "symmetric k-mers" as we don't know the strand
			z = kmer[0] < kmer[1]? 0 : 1; // strand

			++l;
			if (l >= k && kmer_span < 256) {
				f_info.x = blend_kmer_hash(kmer[z], k, blndK, blndMask) << BLEND_SPAN_BITS | (uint64_t)kmer_span;
				f_info.y = (uint64_t)(uint32_t)i << 1 | (uint64_t)z;
			}
		} else l = 0, tq.count = tq.front = 0, kmer_span = 0;
		buf[buf_pos] = f_info; // need to do this here as appropriate buf[buf_pos] are needed below

		if (l == w + k - 1 && min.x != UINT64_MAX) { // special case for the first window - because identical k-mers are not stored yet
			for (j = buf_pos + 1; j < w; ++j)
				if (min.x == buf[j].x && buf[j].y != min.y) BLEND_SB_LINK(buf[j]);
			for (j = 0; j < buf_pos; ++j)
				if (min.x == buf[j].x && buf[j].y != min.y) BLEND_SB_LINK(buf[j]);
		}
		if (f_info.x <= min.x) { // a new minimum; then write the old min
			if (l >= w + k && min.x != UINT64_MAX) BLEND_SB_LINK(min);
			min = f_info, min_pos = buf_pos;
		} else if (buf_pos == min_pos) { // old min has moved outside the window
			if (l >= w + k - 1 && min.x != UINT64_MAX) BLEND_SB_LINK(min);
			for (j = buf_pos + 1, min.x = UINT64_MAX; j < w; ++j) // the two loops are necessary when there are identical k-mers
				if (min.x >= buf[j].x) min = buf[j], min_pos = j; // >= is important s.t. min is always the closest k-mer
			for (j = 0; j <= buf_pos; ++j)
				if (min.x >= buf[j].x) min = buf[j], min_pos = j;
			if (l >= w + k - 1 && min.x != UINT64_MAX) { // write identical k-mers
				for (j = buf_pos + 1; j < w; ++j) // these two loops make sure the output is sorted
					if (min.x == buf[j].x && min.y != buf[j].y) BLEND_SB_LINK(buf[j]);
				for (j = 0; j <= buf_pos; ++j)
					if (min.x == buf[j].x && min.y != buf[j].y) BLEND_SB_LINK(buf[j]);
			}
		}
		if (++buf_pos == w) buf_pos = 0;
	}
	if (min.x != UINT64_MAX) BLEND_SB_LINK(min);
#undef BLEND_SB_LINK
	free(buf);
	return n_out;
}
