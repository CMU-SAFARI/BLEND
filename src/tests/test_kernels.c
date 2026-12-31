/* Test of the BLEND library: every SIMD kernel available on this machine must give exactly the seeds of the scalar
 * kernel, for BLEND-I and BLEND-S over a grid of k, w, n_neighbors, hash bits and HPC, on random sequences
 * (plain, with ambiguous bases, low complexity, short, lower case) and optionally on reads from a FASTA/FASTQ
 * file given as the first argument. Prints one checksum over all seeds of the scalar kernel: the same number
 * on every machine means the library gives the same seeds everywhere.
 * Usage: test_kernels [reads.fa|reads.fq] [max_reads]
 *        test_kernels --kernels      list the kernels this machine can run */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "blend.h"

static uint64_t rng_s = 0x9E3779B97F4A7C15ULL;
static uint64_t rng(void) { rng_s ^= rng_s << 13; rng_s ^= rng_s >> 7; rng_s ^= rng_s << 17; return rng_s; }

typedef struct { int n, m; char **s; int *l; } seqs_t;

static void add_seq(seqs_t *q, char *s, int l)
{
	if (q->n == q->m) {
		q->m = q->m? q->m * 2 : 64;
		q->s = (char**)realloc(q->s, q->m * sizeof(char*));
		q->l = (int*)realloc(q->l, q->m * sizeof(int));
	}
	q->s[q->n] = s, q->l[q->n++] = l;
}

static void random_seqs(seqs_t *q)
{
	static const char *acgt = "ACGT", *iupac = "NRYKMSWnacgtU";
	int t, i;
	for (t = 0; t < 60; ++t) {
		int kind = t % 6, len = kind == 4? (int)(rng() % 60) + 1 : (int)(rng() % 6000) + 200;
		char *s = (char*)malloc(len + 1);
		for (i = 0; i < len; ++i) {
			if (kind == 1 && rng() % 97 == 0) { int r = (int)(rng() % 9) + 1, j; for (j = 0; j < r && i < len; ++j) s[i++] = iupac[rng() % 13]; --i; continue; } // runs of ambiguous bases
			if (kind == 2 && i > 0 && rng() % 3) { s[i] = s[i - 1]; continue; }             // long homopolymers
			if (kind == 3 && i >= 5 && rng() % 20) { s[i] = s[i - 5]; continue; }           // period-5 repeat with errors
			if (kind == 5) { s[i] = "acgt"[rng() & 3]; continue; }                          // lower case
			s[i] = acgt[rng() & 3];
		}
		s[len] = 0;
		add_seq(q, s, len);
	}
}

static void read_file(const char *fn, int max_reads, seqs_t *q)
{
	FILE *fp = fopen(fn, "r");
	size_t cap = 1 << 20, l = 0;
	char *line, *cur = 0;
	int is_fq = -1, ln = 0, n = 0;
	if (fp == 0) { fprintf(stderr, "cannot open %s\n", fn); exit(1); }
	line = (char*)malloc(cap);
	while (n < max_reads) {
		int c; size_t len = 0;
		while ((c = fgetc(fp)) != EOF && c != '\n') { if (len + 2 > cap) line = (char*)realloc(line, cap *= 2); line[len++] = (char)c; }
		if (c == EOF && len == 0) break;
		line[len] = 0;
		if (is_fq < 0) is_fq = line[0] == '@';
		if (is_fq) { if (ln % 4 == 1) { add_seq(q, strdup(line), (int)len); ++n; } }
		else if (line[0] == '>') { if (cur) { add_seq(q, cur, (int)l); ++n; } cur = 0, l = 0; }
		else { cur = (char*)realloc(cur, l + len + 1); memcpy(cur + l, line, len + 1); l += len; }
		++ln;
	}
	if (!is_fq && cur && n < max_reads) add_seq(q, cur, (int)l);
	free(line);
	fclose(fp);
}

static uint64_t mix(uint64_t h, uint64_t x) { h ^= x + 0x9E3779B97F4A7C15ULL + (h << 6) + (h >> 2); return h * 0xff51afd7ed558ccdULL; }

int main(int argc, char *argv[])
{
	static const int ks[] = { 5, 11, 15, 19, 21, 25, 28 }, ws[] = { 1, 5, 10, 17, 50, 200 }, ns[] = { 1, 2, 3, 5, 7, 11, 21, 140 };
	static const int bs[] = { 0, 8, 16, 30, 32, 33, 38, 50, 56 };
	seqs_t q = { 0, 0, 0, 0 };
	char avail[128], *names[8], *tok;
	int n_k = 0, i, mode, ik, iw, in, ib, hpc, fails = 0, n_cfg = 0;
	int64_t total = 0;
	uint64_t sum = 0;
	blend_seed_v ref = { 0, 0, 0 }, cur = { 0, 0, 0 };

	if (argc > 1 && strcmp(argv[1], "--kernels") == 0) { printf("%s\n", blend_simd_available()); return 0; } // just list the kernels
	random_seqs(&q);
	if (argc > 1) read_file(argv[1], argc > 2? atoi(argv[2]) : 20, &q);
	strcpy(avail, blend_simd_available());
	for (tok = strtok(avail, " "); tok; tok = strtok(0, " ")) names[n_k++] = tok;
	printf("BLEND library %s | kernels on this machine: %s | default: %s | %d sequences\n", BLEND_VERSION, blend_simd_available(), blend_simd_name(), q.n);

	for (mode = 0; mode < 2; ++mode)
	for (ik = 0; ik < 7; ++ik) for (iw = 0; iw < 6; ++iw) for (in = 0; in < 8; ++in) for (ib = 0; ib < 9; ++ib) for (hpc = 0; hpc < 2; ++hpc) {
		blend_opt_t o;
		int kn, s;
		if ((ik * 7 + iw * 5 + in * 3 + ib + hpc + mode) % 5 != 0 && !(ks[ik] == 25 && ws[iw] == 17 && ns[in] == 5 && bs[ib] == 50)) continue; // a fifth of the grid, plus one setting with long seeds
		o.k = ks[ik], o.w = ws[iw], o.n_neighbors = ns[in], o.bits = bs[ib], o.mode = mode, o.hpc = hpc;
		if (blend_opt_check(&o) != 0) { printf("invalid options?\n"); return 1; }
		++n_cfg;
		for (s = 0; s < q.n; ++s) {
			if (s >= 60 && n_cfg % 16) continue; // file reads: every 16th configuration
			blend_simd_set("scalar");
			ref.n = 0;
			if (blend_sketch(&o, q.s[s], q.l[s], &ref) < 0) { printf("sketch failed\n"); return 1; }
			total += (int64_t)ref.n;
			for (i = 0; i < (int)ref.n; ++i) sum = mix(mix(mix(sum, ref.a[i].hash), (uint64_t)ref.a[i].pos << 1 | ref.a[i].strand), ref.a[i].span);
			sum = mix(sum, ref.n);
			for (kn = 0; kn < n_k; ++kn) {
				if (strcmp(names[kn], "scalar") == 0) continue;
				if (blend_simd_set(names[kn]) != 0) { printf("cannot select %s\n", names[kn]); return 1; }
				cur.n = 0;
				blend_sketch(&o, q.s[s], q.l[s], &cur);
				if (cur.n != ref.n || (ref.n && memcmp(cur.a, ref.a, ref.n * sizeof(blend_seed_t)) != 0)) {
					if (++fails <= 10) printf("MISMATCH %s vs scalar: mode=%d k=%d w=%d n=%d bits=%d hpc=%d seq=%d len=%d (%zu vs %zu seeds)\n",
						names[kn], mode, o.k, o.w, o.n_neighbors, o.bits, hpc, s, q.l[s], cur.n, ref.n);
				}
			}
		}
	}
	printf("%d configurations, %lld seeds, checksum %016llx\n", n_cfg, (long long)total, (unsigned long long)sum);
	printf("%s\n", fails? "FAILED" : "all kernels identical to scalar");
	return fails? 1 : 0;
}
