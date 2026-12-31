/* BLEND as the default of this program. minimap2 is built on minimizers; here every preset that BLEND has
 * settings for uses BLEND seeds, and --no-blend turns the program into plain minimap2.
 *   mm_blend_set_opt()  a preset of minimap2 with BLEND's seeds on top, or BLEND's own preset (ava-hifi)
 *   mm_blend_check()    --no-blend cannot be combined with an option that asks for BLEND seeds
 *   mm_blend_note()     one line in the log when a run does not use BLEND seeds
 *   mm_blend_version()  version of this program, with the version of minimap2 it contains */
#include <stdio.h>
#include <string.h>
#include "mmpriv.h"

typedef struct {
	const char *name, *alias;
	int strobemers; // 1: BLEND-S (a seed links consecutive minimizers); 0: BLEND-I (a seed combines overlapping k-mers)
	int hpc, k, w, bits, n; // homopolymer compression, k-mer length, window, hash bits, k-mers per seed
} mm_blend_preset_t;

/* The seeds of BLEND 1.0 (Firtina et al., NAR Genomics and Bioinformatics 2023). Everything else of a preset
 * (chaining, scoring, output) is minimap2's preset of the same name. */
static const mm_blend_preset_t mm_blend_presets[] = {
	{ "map-ont",  0,         0, 0,  9,  10, 32, 7 },
	{ "ava-ont",  0,         0, 0, 15,  10, 30, 5 },
	{ "map-pb",   "map10k",  0, 1, 13,  10, 32, 7 },
	{ "ava-pb",   0,         0, 1, 19,  10, 38, 5 },
	{ "map-hifi", "map-ccs", 1, 0, 19,  50, 38, 5 },
	{ "ava-hifi", 0,         1, 0, 25, 200, 50, 7 },
	{ "sr",       "short",   0, 0, 21,  11, 32, 5 },
};

#define MM_BLEND_DEFAULT_PRESET "map-hifi" // the settings when no preset (-x) is given

static const char *mm_blend_plain_preset = 0; // the last preset that has no BLEND settings

/* Apply a preset with BLEND's seeds (preset == 0: the settings when no preset is given).
 * Returns 0, or -1 for a preset that neither BLEND nor minimap2 knows. */
int mm_blend_set_opt(const char *preset, mm_idxopt_t *io, mm_mapopt_t *mo)
{
	const mm_blend_preset_t *p = 0;
	size_t i;
	if (preset == 0) preset = MM_BLEND_DEFAULT_PRESET;
	for (i = 0; i < sizeof(mm_blend_presets) / sizeof(mm_blend_presets[0]); ++i)
		if (strcmp(preset, mm_blend_presets[i].name) == 0 || (mm_blend_presets[i].alias && strcmp(preset, mm_blend_presets[i].alias) == 0))
			p = &mm_blend_presets[i];
	if (strcmp(preset, "ava-hifi") == 0) { // BLEND's own preset: minimap2 has none for overlaps of HiFi reads
		mo->flag |= MM_F_ALL_CHAINS | MM_F_NO_DIAG | MM_F_NO_DUAL | MM_F_NO_LJOIN;
		mo->min_chain_score = 100;
		mo->bw_long = mo->bw;
		mo->occ_dist = 0;
	} else if (mm_set_opt(preset, io, mo) < 0) return -1;
	if (p == 0) { // minimap2 knows the preset, BLEND has no settings for it yet: minimizers
		io->flag &= ~(MM_I_BLEND | MM_I_BLEND_S);
		io->blend_bits = io->blend_n = 0;
		mm_blend_plain_preset = preset;
		return 0;
	}
	io->k = p->k, io->w = p->w;
	io->flag = (io->flag & ~(MM_I_HPC | MM_I_BLEND_S)) | MM_I_BLEND | (p->hpc? MM_I_HPC : 0) | (p->strobemers? MM_I_BLEND_S : 0);
	io->blend_bits = p->bits, io->blend_n = p->n;
	mm_blend_plain_preset = 0;
	return 0;
}

int mm_blend_check(int blend_on, const mm_idxopt_t *io)
{
	if (!blend_on && (io->flag & MM_I_BLEND)) {
		if (mm_verbose >= 1)
			fprintf(stderr, "[ERROR]\033[1;31m --no-blend cannot be combined with --neighbors, --fixed-bits, --strobemers or --immediate\033[0m\n");
		return -1;
	}
	return 0;
}

void mm_blend_note(int blend_on, const mm_idxopt_t *io)
{
	if (mm_verbose < 3) return;
	if (!blend_on)
		fprintf(stderr, "[M::main] --no-blend: minimizers, as in minimap2 %s\n", MM_VERSION);
	else if (!(io->flag & MM_I_BLEND))
		fprintf(stderr, "[M::main] preset '%s' has no BLEND settings yet: minimizers, as in minimap2 %s\n", mm_blend_plain_preset? mm_blend_plain_preset : "", MM_VERSION);
}

const char *mm_blend_version(void)
{
	return BLEND_VERSION " (minimap2 " MM_VERSION ")";
}
