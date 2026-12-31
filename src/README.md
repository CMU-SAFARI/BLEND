# Using BLEND in Another Tool

The BLEND mechanism is a small C library without any dependencies. It takes a sequence and generates its BLEND seeds: a hash value, a position, a length, and a strand for each seed. Your tool can use these seeds instead of its own seeds (e.g., minimizers). Highly similar seeds can have the same hash value, so your tool finds fuzzy seed matches with a single lookup in its own hash table. The library only generates the seeds: indexing, chaining, and alignment stay in your tool.

- [Example](#example)
- [Adding the library to your tool](#adding-the-library-to-your-tool)
- [Generating the seeds](#generating-the-seeds)
- [Choosing the parameters](#choosing-the-parameters)
- [What your tool needs to take care of](#what-your-tool-needs-to-take-care-of)
- [How we integrate BLEND into minimap2](#how-we-integrate-blend-into-minimap2)

## Example

[example/shared_seeds.c](./example/shared_seeds.c) is a complete program that finds the seeds that two sequences share. You can compile and run it in the main directory of this repository:

```bash
make example
```

## Adding the library to your tool

Copy the following files to your tool and compile them together with your source code. The files are written in C, and you can include `blend.h` from C and C++.

| CPU | Files | Macros to define when compiling `blend.c` |
|---|---|---|
| All | `blend.h`, `blend_priv.h`, `blend_impl.h`, `blend.c`, `blend_scalar.c` | |
| x86-64 | `blend_sse2.c`, `blend_sse41.c`, `blend_avx2.c` | `BLEND_HAVE_SSE2`, `BLEND_HAVE_SSE41`, `BLEND_HAVE_AVX2` |
| x86-64 (optional) | `blend_avx512.c` | `BLEND_HAVE_AVX512` |
| ARM (AArch64) | `blend_neon.c` | `BLEND_HAVE_NEON` |

`blend_mm.c` and `blend_presets.c` are only for minimap2, and your tool does not need them.

For example, if the files are in the `blend` directory of your tool:

```bash
# x86-64
gcc -O2 -Iblend -DBLEND_HAVE_SSE2 -DBLEND_HAVE_SSE41 -DBLEND_HAVE_AVX2 -o mytool mytool.c blend/blend.c blend/blend_scalar.c blend/blend_sse2.c blend/blend_sse41.c blend/blend_avx2.c

# ARM (AArch64), including Apple silicon
gcc -O2 -Iblend -DBLEND_HAVE_NEON -o mytool mytool.c blend/blend.c blend/blend_scalar.c blend/blend_neon.c
```

- GCC and Clang do not need any SIMD flags (e.g., `-mavx2`) for these files, because each file sets its own instruction set. Please do not use such flags for `blend.c` and `blend_scalar.c`, so that the same binary runs on older CPUs as well.
- The library chooses the fastest SIMD implementation that the CPU supports at run time. All implementations generate the same seeds. You can choose one yourself with the `BLEND_SIMD` environment variable (e.g., `BLEND_SIMD=sse2`) or with `blend_simd_set()`.

## Generating the seeds

```c
#include <stdio.h>
#include <stdlib.h>
#include "blend.h"

void print_seeds(const char *seq, int len)
{
	blend_opt_t opt;
	blend_seed_v v = { 0, 0, 0 };
	size_t i;

	blend_opt_init(&opt);
	opt.mode = BLEND_MODE_S; /* BLEND-S; BLEND_MODE_I for BLEND-I */
	opt.k = 19, opt.w = 50, opt.n_neighbors = 5, opt.bits = 38;

	if (blend_sketch(&opt, seq, len, &v) < 0) { /* a negative value means an error, e.g., invalid options */
		fprintf(stderr, "%s\n", blend_strerror(blend_opt_check(&opt)));
		return;
	}
	for (i = 0; i < v.n; ++i)
		printf("hash %llu, bases %u to %u, strand %c\n", (unsigned long long)v.a[i].hash,
		       v.a[i].pos + 1 - v.a[i].span, v.a[i].pos, "+-"[v.a[i].strand]); /* 0-based, both ends included */
	free(v.a);
}
```

`blend_sketch()` adds the seeds to the end of the array `v`, so you can use the same array for several sequences. If your tool has its own data structure for seeds, use `blend_sketch_cb()`, which calls your function for each seed. Many threads can generate seeds at the same time.

All functions are explained in [blend.h](./blend.h).

## Choosing the parameters

A seed combines `n_neighbors` k-mers. BLEND-I (`BLEND_MODE_I`) combines overlapping k-mers, and its seeds are `n_neighbors + k - 1` bases long. BLEND-S (`BLEND_MODE_S`) links consecutive minimizer k-mers, so its seeds are longer and have different lengths. `bits` is the number of bits of the hash values: fewer bits lead to more fuzzy matches, but also to more matches between seeds that are not similar.

These are the parameters that `blend` uses, and we suggest starting with those that match your data:

| Data and use case | Preset of `blend` | `mode` | `k` | `w` | `n_neighbors` | `bits` | `hpc` |
|---|---|---|---|---|---|---|---|
| PacBio HiFi, read mapping | `map-hifi` | `BLEND_MODE_S` | 19 | 50 | 5 | 38 | 0 |
| PacBio HiFi, read overlapping | `ava-hifi` | `BLEND_MODE_S` | 25 | 200 | 7 | 50 | 0 |
| ONT, read mapping | `map-ont` | `BLEND_MODE_I` | 9 | 10 | 7 | 32 | 0 |
| ONT, read overlapping | `ava-ont` | `BLEND_MODE_I` | 15 | 10 | 5 | 30 | 0 |
| PacBio CLR, read mapping | `map-pb` | `BLEND_MODE_I` | 13 | 10 | 7 | 32 | 1 |
| PacBio CLR, read overlapping | `ava-pb` | `BLEND_MODE_I` | 19 | 10 | 5 | 38 | 1 |
| Short reads, read mapping | `sr` | `BLEND_MODE_I` | 21 | 11 | 5 | 32 | 0 |

`hpc = 1` uses homopolymer-compressed k-mers.

**Tip:** With `BLEND_MODE_I`, `n_neighbors = 1`, and `bits = 0`, the seeds are the minimizers of minimap2 (for `k` up to 25). If your tool already uses these minimizers, first integrate the library with these parameters and check that your results do not change. Then, switch to the BLEND parameters.

## What your tool needs to take care of

1. **Use the same parameters everywhere.** The seeds of the index and of the reads must be generated with the same `blend_opt_t`. If your tool stores its index in a file, store the parameters there as well.
2. **A seed match is not necessarily an exact match.** Two seeds with the same hash value can have a few different bases, can be shifted by a few bases, or can be unrelated. This is fine for finding candidate regions and for chaining. However, if your tool assumes that the bases of matching seeds are identical (e.g., it starts or cuts an alignment there), compare the bases first. `blend_core_len()` returns the number of bases to compare at the end of a seed, and [the example](./example/shared_seeds.c) shows this comparison. `blend_verify_hit()` also finds out whether a match is shifted or has a few mismatches.
3. **Seeds can be long.** The seeds of BLEND-S usually span a few hundred bases or more, and up to 16,383 bases (14 bits). Make sure that your tool does not store the length of a seed in 8 bits.
4. **The hash values have up to 50 bits.** They fit into a 64-bit integer together with the length of the seed.
5. **Positions are on the given sequence.** `pos` is the last base of the seed for both strands. Two matching seeds are on the same strand if their `strand` values are the same.

## How we integrate BLEND into minimap2

`blend` is an example of a complete integration. The code for BLEND is in two files, and minimap2 calls it in a few places:

| Step | Where |
|---|---|
| Generate BLEND seeds instead of minimizers, both for the index and for the reads | `mm_blend_sketch()` in [blend_mm.c](./blend_mm.c), called by `mm_sketch_idx()` in [minimap2/mmpriv.h](./minimap2/mmpriv.h) |
| Store the parameters of BLEND in the index | `MM_I_BLEND` in [minimap2/minimap.h](./minimap2/minimap.h) and [minimap2/index.c](./minimap2/index.c) |
| Use 14 bits instead of 8 bits for the length of a seed | `MM_A_SPAN` and `MM_MZ_SPAN` in [minimap2/mmpriv.h](./minimap2/mmpriv.h) |
| Cut the alignment into pieces only at exact seed matches | `mm_blend_cut_ok()` and `mm_blend_trim_ends()` in [blend_mm.c](./blend_mm.c), called in [minimap2/align.c](./minimap2/align.c) |
| Estimate the divergence (`dv` tag) for seeds of different lengths | `mm_blend_est_err()` in [blend_mm.c](./blend_mm.c), called in [minimap2/esterr.c](./minimap2/esterr.c) |
| Choose the parameters for each preset | [blend_presets.c](./blend_presets.c) |

Chaining stays as it is in minimap2, apart from the longer seeds. A tool that does not perform base-level alignment only needs the first three steps.
