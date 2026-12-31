/* Hash collisions of BLEND seeds: non-identical seeds that have the same hash value.
 * It uses the BLEND library in src/, so the seeds are those that BLEND uses. With one k-mer per seed (-n 1) and
 * all 2k hash bits, the seeds are the minimizers of minimap2. Their hash function is a bijection, so two different
 * seeds cannot have the same hash value.
 *
 * Minimizers of one sequence set (e.g., a genome):
 *   collisions [-k INT] [-n INT] [-w INT] [-b INT] [-l LABEL -o FILE] in.fa > pairs.csv
 *     Finds the seeds and prints each pair of non-identical seeds with the same hash value once, with the edit
 *     distance between the two seeds. -o appends the number and ratio of the pairs for each edit distance to FILE,
 *     in the format of fuzzy_matches.csv.
 * Similar sequences:
 *   collisions -s [-k INT] [-n INT] [-b INT] set1.fa [set2.fa ...] > pairs.csv
 *     Each file is a set of similar sequences. Goes through all seeds (not only the minimizers) and prints each
 *     pair of sequences of a set that has non-identical seeds with the same hash value once.
 * In both modes the statistics are printed to the standard error output. "-" reads from the standard input. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "blend.h"

typedef struct { uint64_t hash; const char *s; int pos, span, strand, id; } seed_t; // hash value; the sequence and where the seed is on it
typedef struct { size_t n, m; seed_t *a; } seed_v;
typedef struct { size_t n, m; char **a; } str_v;
typedef struct { seed_v *v; const char *s; int id; } emit_t;

static void *grow(void *a, size_t n, size_t *m, size_t size)
{
	if (n < *m) return a;
	*m = *m? *m * 2 : 1024;
	if ((a = realloc(a, *m * size)) == 0) { fprintf(stderr, "[ERROR] out of memory\n"); exit(1); }
	return a;
}

static void read_fasta(const char *fn, str_v *s)
{
	FILE *fp = strcmp(fn, "-") == 0? stdin : fopen(fn, "r");
	size_t len = 0, cap = 0;
	char *cur = 0;
	int c, start = 1;
	if (fp == 0) { fprintf(stderr, "[ERROR] cannot open '%s'\n", fn); exit(1); }
	while ((c = getc(fp)) != EOF) {
		if (start && c == '>') {
			if (cur) cur[len] = 0;
			cur = 0, len = cap = 0;
			while ((c = getc(fp)) != EOF && c != '\n') {}
			cur = (char*)grow(0, 0, &cap, 1);
			s->a = (char**)grow(s->a, s->n, &s->m, sizeof(char*));
			s->a[s->n++] = cur, start = 1;
		} else if (c == '\n') start = 1;
		else if (c != '\r' && cur) {
			cur = (char*)grow(cur, len + 1, &cap, 1), s->a[s->n - 1] = cur;
			cur[len++] = c, start = 0;
		}
	}
	if (cur) cur[len] = 0;
	if (fp != stdin) fclose(fp);
}

static void emit(void *data, uint64_t hash, uint32_t pos, uint32_t span, int strand)
{
	emit_t *e = (emit_t*)data;
	seed_t t = { hash, e->s, (int)pos, (int)span, strand, e->id };
	e->v->a = (seed_t*)grow(e->v->a, e->v->n, &e->v->m, sizeof(seed_t));
	e->v->a[e->v->n++] = t;
}

static void find_seeds(const blend_opt_t *o, const str_v *s, seed_v *v)
{
	size_t i;
	for (i = 0; i < s->n; ++i) {
		emit_t e = { v, s->a[i], (int)i };
		int len = (int)strlen(s->a[i]);
		if (len > 0) blend_sketch_cb(o, s->a[i], len, emit, &e);
	}
}

/* Base i of a seed, on the strand that was hashed. A seed has n + k - 1 bases. Only a few seeds are longer: BLEND (as
 * minimap2) skips a position if its last n + k - 1 bases are equal to their reverse complement. */
static inline char base(const seed_t *t, int i)
{
	uint8_t c;
	blend_encode(t->s + (t->strand? t->pos - i : t->pos - t->span + 1 + i), 1, t->strand, &c);
	return "ACGTN"[c];
}

static int cmp_bases(const seed_t *a, const seed_t *b)
{
	int i;
	if (a->span != b->span) return a->span - b->span;
	for (i = 0; i < a->span; ++i) {
		char x = base(a, i), y = base(b, i);
		if (x != y) return x - y;
	}
	return 0;
}

static int cmp_seed(const void *x, const void *y)
{
	const seed_t *a = (const seed_t*)x, *b = (const seed_t*)y;
	int c;
	if (a->hash != b->hash) return a->hash < b->hash? -1 : 1;
	if ((c = cmp_bases(a, b)) != 0) return c;
	return a->id != b->id? a->id - b->id : a->pos - b->pos;
}

static void print_seed(const seed_t *t)
{
	int i;
	for (i = 0; i < t->span; ++i) putchar(base(t, i));
}

static int edit_distance(const seed_t *a, const seed_t *b)
{
	int i, j, r, *d = (int*)malloc((b->span + 1) * sizeof(int));
	for (j = 0; j <= b->span; ++j) d[j] = j;
	for (i = 1; i <= a->span; ++i) {
		int diag = d[0];
		char x = base(a, i - 1);
		d[0] = i;
		for (j = 1; j <= b->span; ++j) {
			int m = diag + (x != base(b, j - 1));
			diag = d[j];
			if (d[j] + 1 < m) m = d[j] + 1;
			if (d[j-1] + 1 < m) m = d[j-1] + 1;
			d[j] = m;
		}
	}
	r = d[b->span];
	free(d);
	return r;
}

#define MAX_EDIT 1000
static int64_t hist[MAX_EDIT + 1], n_pairs, sum_edit;

static void count(int d) { ++hist[d < MAX_EDIT? d : MAX_EDIT], ++n_pairs, sum_edit += d; }

static void minimizers(const blend_opt_t *o, const char *fn, const char *label, const char *out)
{
	str_v s = { 0, 0, 0 };
	seed_v v = { 0, 0, 0 };
	size_t i, j, k, n = 0, n_seeds;
	int d;
	read_fasta(fn, &s);
	find_seeds(o, &s, &v);
	n_seeds = v.n;
	qsort(v.a, v.n, sizeof(seed_t), cmp_seed);
	for (i = 0; i < v.n; ++i) // keep each different seed once
		if (n == 0 || v.a[i].hash != v.a[n-1].hash || cmp_bases(&v.a[i], &v.a[n-1]) != 0) v.a[n++] = v.a[i];
	printf("Hash Value,Minimizer 1,Minimizer 2,Edit Distance\n");
	for (i = 0; i < n; i = j) {
		for (j = i + 1; j < n && v.a[j].hash == v.a[i].hash; ++j)
			for (k = i; k < j; ++k) {
				count(d = edit_distance(&v.a[k], &v.a[j]));
				printf("%llu,", (unsigned long long)v.a[i].hash);
				print_seed(&v.a[k]), putchar(','), print_seed(&v.a[j]);
				printf(",%d\n", d);
			}
	}
	fprintf(stderr, "Minimizers: %zu\nDifferent minimizers: %zu\nPairs of non-identical minimizers with the same hash value: %lld\n", n_seeds, n, (long long)n_pairs);
	fprintf(stderr, "Pairs per different minimizer: %.6f\nAverage edit distance of the pairs: %.2f\n", n? (double)n_pairs / n : 0., n_pairs? (double)sum_edit / n_pairs : 0.);
	for (d = 1; d <= MAX_EDIT; ++d)
		if (hist[d]) fprintf(stderr, "Edit distance %d: %lld\n", d, (long long)hist[d]);
	if (out) {
		FILE *fp = fopen(out, "a");
		if (fp == 0) { fprintf(stderr, "[ERROR] cannot open '%s'\n", out); exit(1); }
		for (d = 0; d < 16; ++d) fprintf(fp, "%d,%.2f,%lld,%s\n", d, n_pairs? (double)hist[d] / n_pairs : 0., (long long)hist[d], label);
		fclose(fp);
	}
}

typedef struct { const char *a, *b; seed_t x, y; } hit_t; // two sequences (a < b) and their seeds x and y with the same hash value

static int same_pair(const hit_t *p, const hit_t *q) { return strcmp(p->a, q->a) == 0 && strcmp(p->b, q->b) == 0; }

static int cmp_hit(const void *x, const void *y)
{
	const hit_t *p = (const hit_t*)x, *q = (const hit_t*)y;
	int c;
	if ((c = strcmp(p->a, q->a)) != 0 || (c = strcmp(p->b, q->b)) != 0) return c;
	if (p->x.hash != q->x.hash) return p->x.hash < q->x.hash? -1 : 1;
	return (c = cmp_bases(&p->x, &q->x)) != 0? c : cmp_bases(&p->y, &q->y);
}

static void similar(const blend_opt_t *o, int n_fn, char **fn)
{
	size_t n_seq = 0, i, j, k, n_h = 0, m_h = 0;
	hit_t *h = 0;
	int f;
	for (f = 0; f < n_fn; ++f) {
		str_v s = { 0, 0, 0 };
		seed_v v = { 0, 0, 0 };
		read_fasta(fn[f], &s);
		n_seq += s.n;
		find_seeds(o, &s, &v);
		qsort(v.a, v.n, sizeof(seed_t), cmp_seed);
		for (i = 0; i < v.n; i = j)
			for (j = i + 1; j < v.n && v.a[j].hash == v.a[i].hash; ++j)
				for (k = i; k < j; ++k)
					if (v.a[k].id != v.a[j].id && cmp_bases(&v.a[k], &v.a[j]) != 0) {
						const char *x = s.a[v.a[k].id], *y = s.a[v.a[j].id];
						int c = strcmp(x, y);
						if (c == 0) continue;
						h = (hit_t*)grow(h, n_h, &m_h, sizeof(hit_t));
						h[n_h].a = c < 0? x : y, h[n_h].b = c < 0? y : x;
						h[n_h].x = v.a[c < 0? k : j], h[n_h].y = v.a[c < 0? j : k], ++n_h;
					}
		free(v.a);
	}
	if (n_h) qsort(h, n_h, sizeof(hit_t), cmp_hit); // the same two sequences can be in more than one set
	printf("Hash Value,Sequence 1,Sequence 2,K-mer 1,K-mer 2,Edit Distance\n");
	for (i = 0; i < n_h; ++i) {
		int d;
		if (i && same_pair(&h[i-1], &h[i])) continue;
		count(d = edit_distance(&h[i].x, &h[i].y));
		printf("%llu,%s,%s,", (unsigned long long)h[i].x.hash, h[i].a, h[i].b);
		print_seed(&h[i].x), putchar(','), print_seed(&h[i].y);
		printf(",%d\n", d);
	}
	fprintf(stderr, "Sequences: %zu\nPairs of sequences with a fuzzy seed match: %lld\nPairs per sequence: %.6f\nAverage edit distance of the matching seeds: %.2f\n",
		n_seq, (long long)n_pairs, n_seq? (double)n_pairs / n_seq : 0., n_pairs? (double)sum_edit / n_pairs : 0.);
}

int main(int argc, char *argv[])
{
	blend_opt_t o;
	const char *label = "BLEND", *out = 0;
	int c, sim = 0;
	blend_opt_init(&o);
	o.k = 14, o.n_neighbors = 3, o.w = 10, o.bits = 32, o.mode = BLEND_MODE_I, o.hpc = 0;
	while ((c = getopt(argc, argv, "k:n:w:b:l:o:s")) >= 0) {
		if (c == 'k') o.k = atoi(optarg);
		else if (c == 'n') o.n_neighbors = atoi(optarg);
		else if (c == 'w') o.w = atoi(optarg);
		else if (c == 'b') o.bits = atoi(optarg);
		else if (c == 'l') label = optarg;
		else if (c == 'o') out = optarg;
		else if (c == 's') sim = 1;
		else return 1;
	}
	if (sim) o.w = 1; // every seed
	if (optind == argc || blend_opt_check(&o) < 0) {
		fprintf(stderr, "Usage: collisions [-s] [-k INT] [-n INT] [-w INT] [-b INT] [-l LABEL -o FILE] in.fa [...]\n");
		return 1;
	}
	if (sim) similar(&o, argc - optind, &argv[optind]);
	else minimizers(&o, argv[optind], label, out);
	return 0;
}
