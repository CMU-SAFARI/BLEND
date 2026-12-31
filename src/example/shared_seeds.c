/* Example of the BLEND library: finds the BLEND seeds that two sequences share.
 * Usage: shared_seeds [seqA seqB]   (without arguments: a random sequence and a copy of it with substitutions) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "blend.h"

#define LEN 100000

static int cmp(const void *a, const void *b)
{
	uint64_t x = ((const blend_seed_t*)a)->hash, y = ((const blend_seed_t*)b)->hash;
	return x < y? -1 : x > y;
}

/* The bases at the end of a seed, as codes 0..3. rev: of the reverse complement */
static void seed_end(const char *seq, const blend_seed_t *s, int len, int rev, uint8_t *out)
{
	blend_encode(rev? seq + s->pos + 1 - s->span : seq + s->pos + 1 - len, len, rev, out);
}

static void compare(const char *name, const blend_opt_t *opt, const char *a, const char *b)
{
	blend_seed_v va = { 0, 0, 0 }, vb = { 0, 0, 0 };
	size_t i = 0, j = 0, shared = 0, exact = 0;
	int len = blend_core_len(opt);

	/* 1. generate the seeds of both sequences with the same options */
	if (blend_sketch(opt, a, (int)strlen(a), &va) < 0 || blend_sketch(opt, b, (int)strlen(b), &vb) < 0) {
		fprintf(stderr, "invalid options: %s\n", blend_strerror(blend_opt_check(opt)));
		exit(1);
	}
	/* 2. find the seeds with the same hash value (a real tool uses a hash table) */
	qsort(va.a, va.n, sizeof(blend_seed_t), cmp);
	qsort(vb.a, vb.n, sizeof(blend_seed_t), cmp);
	while (i < va.n && j < vb.n) {
		if (va.a[i].hash < vb.a[j].hash) ++i;
		else if (va.a[i].hash > vb.a[j].hash) ++j;
		else {
			/* 3. the same hash value does not mean the same bases: compare them if your tool needs exact matches */
			uint8_t x[256], y[256];
			seed_end(a, &va.a[i], len, 0, x);
			seed_end(b, &vb.a[j], len, va.a[i].strand != vb.a[j].strand, y);
			++shared, exact += memcmp(x, y, len) == 0;
			++i, ++j;
		}
	}
	printf("%-10s %5zu and %5zu seeds, %5zu with the same hash value, %5zu of them with the same last %d bases\n", name, va.n, vb.n, shared, exact, len);
	free(va.a), free(vb.a);
}

int main(int argc, char *argv[])
{
	static char ra[LEN + 1], rb[LEN + 1];
	const char *a = ra, *b = rb;
	blend_opt_t opt;
	int i;

	if (argc == 3) a = argv[1], b = argv[2];
	else for (srand(11), i = 0; i < LEN; ++i) {
		ra[i] = "ACGT"[rand() / 7 % 4];
		rb[i] = rand() / 7 % 100 < 1? "ACGT"[rand() / 7 % 4] : ra[i];
	}
	printf("SIMD implementation: %s\n", blend_simd_name());

	blend_opt_init(&opt);
	opt.k = 15, opt.w = 10, opt.n_neighbors = 1; /* one k-mer per seed: the minimizers of minimap2 */
	compare("minimizers", &opt, a, b);

	opt.mode = BLEND_MODE_I, opt.k = 9, opt.w = 10, opt.n_neighbors = 7, opt.bits = 32; /* preset map-ont */
	compare("BLEND-I", &opt, a, b);

	opt.mode = BLEND_MODE_S, opt.k = 19, opt.w = 50, opt.n_neighbors = 5, opt.bits = 38; /* preset map-hifi */
	compare("BLEND-S", &opt, a, b);
	return 0;
}
