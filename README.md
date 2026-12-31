# BLEND: A Fast, Memory-Efficient, and Accurate Mechanism to Find Fuzzy Seed Matches in Genome Analysis

BLEND is a mechanism that can generate the same hash value for highly similar seeds to find fuzzy (approximate) seed matches between sequences with a single lookup from their hash values. By replacing the hash functions with BLEND, any seeding technique can integrate BLEND to enable the fuzzy seed matching mechanism.

By efficiently finding fuzzy seed matches with a single lookup, BLEND can significantly improve the performance and accuracy while reducing the memory footprint of two important applications: 1) read overlapping and 2) read mapping. Apart from these two applications, we envision that any application that uses seeds can exploit BLEND. Latest version of BLEND is described in [bioRxiv](https://doi.org/10.1101/2022.11.23.517691).

**We strongly recommend using BLEND for overlapping and mapping long and highly accurate reads (e.g., PacBio HiFi). We demonstrate in our manuscript that BLEND can run significantly faster, generate more accurate results, and use less memory space than minimap2 when using these long and accurate reads.**

For proof of work, we integrate the BLEND mechanism into [minimap2](https://github.com/lh3/minimap2). We show the benefits of BLEND when used with the minimizer and strobemer seeding techniques. Since version 1.1, this repository is organized as follows:

- The BLEND mechanism is a small C library in [src](./src/) (`blend.h` and `blend*.c`) that any tool can use to generate BLEND seeds. It generates 1) BLEND-I seeds, which combine the hash values of the overlapping k-mers of a minimizer-like seed, and 2) BLEND-S seeds, which link `n` consecutive minimizer k-mers as a simple version of the strobemer seeds. The SIMD implementation (SSE2, SSE4.1, AVX2, AVX-512, and NEON) is chosen at run time based on the CPU. We explain how to use the library in another tool in [src/README.md](./src/README.md).
- minimap2 is in [src/minimap2](./src/minimap2/) as a [git subtree](https://git-scm.com/book/en/v2/Git-Tools-Advanced-Merging#_subtree_merge) of its original repository (currently [v2.31](https://github.com/lh3/minimap2/releases/tag/v2.31)), so that we can follow the new versions of minimap2. We change minimap2 only where it needs to call BLEND: 1) to generate BLEND seeds instead of minimizers, 2) to use seeds longer than 255 characters (minimap2 allocates 8 bits to store seed lengths; we use 14 bits), and 3) to verify an anchor before the alignment is cut into pieces there, because a fuzzy seed match is not necessarily an exact match.
- `blend` uses BLEND seeds by default. The `--no-blend` option turns the BLEND seeds off, in which case `blend` works exactly as the minimap2 version it includes.

Our code that we have used for generating the results in our manuscript is available at Zenodo:
[![DOI](https://zenodo.org/badge/437586354.svg)](https://zenodo.org/badge/latestdoi/437586354)

We generated the results in our manuscript using version 1.0 of BLEND ([v.1.0.0](https://github.com/CMU-SAFARI/BLEND/tree/v.1.0.0)), which is based on minimap2 v2.24.

# Installation

BLEND can be installed from its source code, Docker, or conda.

## [Source Code](https://github.com/CMU-SAFARI/BLEND)

* Download the code from its GitHub repository:

```bash
git clone https://github.com/CMU-SAFARI/BLEND.git blend
```

Compilation process is similar to minimap2's compilation as also explained in more detail [here](https://github.com/lh3/minimap2/tree/v2.31#installation). BLEND compiles on x86-64 and ARM (AArch64) CPUs, including Apple silicon.

* Compile (Make sure you have a C compiler and GNU make):

```bash
cd blend && make
```

If the compilation is successful, the binary will be in `bin/blend`. You can test the BLEND library on your machine by running `make test`.

## [Conda](https://anaconda.org/bioconda/blend-bio)

* Install BLEND from the bioconda channel (version 1.0)

```bash
conda install -c bioconda blend-bio
```

## [Docker](https://hub.docker.com/r/firtinac/blend)

**Important** Your docker version should be at least 20.10.12. For the older versions, unexpected behaviors may occur.

* Build and running from the local Dockerfile:

```bash
#Build
docker build --rm -f "Dockerfile" -t blend "."

#Note: If your network connection is behind a proxy, you can define the following variables to set the proxy and build
# docker build --build-arg http_proxy="YOUR_HTTP_PROXY" --build-arg https_proxy="YOUR_HTTPS_PROXY" --no-cache --rm -f "Dockerfile" -t blend "."

#Example run
docker run -v $PWD/e.coli-pb-sequelii/:/input -v $PWD/output/:/output blend -x ava-hifi -o /output/output.paf /input/Ecoli.PB.HiFi.100X.fasta /input/Ecoli.PB.HiFi.100X.fasta

#You can also work from the docker image after executing the following (interactive usage):
docker run --rm -it --entrypoint /bin/bash blend
```

* Build from DockerHub:

```bash
#Build
docker pull firtinac/blend

#Example run
docker run -v $PWD/e.coli-pb-sequelii/:/input -v $PWD/output/:/output firtinac/blend -x ava-hifi -o /output/output.paf /input/Ecoli.PB.HiFi.100X.fasta /input/Ecoli.PB.HiFi.100X.fasta

#You can also work from the docker image after executing the following (interactive usage):
docker run --rm -it --entrypoint /bin/bash firtinac/blend
```

# Usage

You can print the help message to learn how to use `blend`:

```bash
blend -h
```

Below we show how to use blend for 1) finding overlapping reads and 2) read mapping when using the default preset parameters for each use application and genome.

BLEND seeds are used by default in the presets listed [below](#getting-help). Without a preset (`-x`), `blend` uses the `map-hifi` preset. The other presets of minimap2 (e.g., `lr:hq`, `splice`, and `asm5`) do not have BLEND parameters yet and use the minimizers of minimap2, which `blend` reports in its log. To use `blend` as plain minimap2 for any preset, add `--no-blend`.

BLEND provides the preset parameters depending on:

* The application: 1) Finding overlapping reads and 2) read mapping.
* Sequencing Technology: 1) Accurate long reads (e.g., PacBio HiFi reads), 2) erroneous long reads (e.g., PacBio CLR reads), and 2) short reads (i.e., Illumina paired-end reads). 

**It is important to use the preset that matches your reads and application:**

| Reads | Finding overlapping reads | Read mapping |
|---|---|---|
| PacBio HiFi | `-x ava-hifi` | `-x map-hifi` |
| PacBio CLR | `-x ava-pb` | `-x map-pb` |
| Oxford Nanopore (ONT) | `-x ava-ont` | `-x map-ont` |
| Illumina paired-end | - | `-x sr` |

Each preset sets all the parameters of BLEND, including the type of the seeds (i.e., BLEND-I or BLEND-S). There is no need to choose the type of the seeds when using a preset.

## Finding Overlapping Reads

Assume that you would like to perform `all-vs-all` overlapping between all pairs of HiFi reads from a human genome located in file `reads.fastq`. To find overlapping reads and store them in the [PAF](https://github.com/lh3/miniasm/blob/master/PAF.md) file `output.paf`:

```bash
blend -x ava-hifi reads.fastq reads.fastq > output.paf
```

## Read Mapping

Assume that you would like to map PacBio CLR reads in file `reads.fastq` to a reference genome in file `ref.fasta`. To generate the read mapping with the CIGAR output in the [SAM](https://samtools.github.io/hts-specs/SAMv1.pdf) file `output.sam`:

```bash
blend -ax map-pb ref.fasta reads.fastq > output.sam
```

## Getting Help

Since we integrate the BLEND mechanism into minimap2, most portion of the parameters are the same as explained in the [man page of minimap2](https://github.com/lh3/minimap2/blob/v2.31/minimap2.1) or as explained in the public page of [minimap2.1](https://lh3.github.io/minimap2/minimap2.html), which is subject to change as the new versions of minimap2 role out. We explain the parameters that BLEND adds below. `blend` gives an error for the presets and options that it does not recognize.

The following option (i.e., `neighbors`) defines the number of k-mers that BLEND uses to generate a seed.

```bash
--neighbors INT  BLEND seeds: combine INT k-mers into one seed [5]
```

The following option (i.e., `fixed-bits`) defines the number of bits that BLEND uses when generating the hash values of seeds. By default, it uses 2 bits per character of a k-mer and, thus, 2*k bits for a hash value of a seed. This value can be decreased to increase the collision rate for assigning the same hash values for similar seeds, but also may start assigning the same hash value for slightly dissimilar seeds.
 
```bash
--fixed-bits INT BLEND seeds: hash bits per k-mer, at most 56; fewer bits make seeds fuzzier (0: 2k) [38]
```

The following option (i.e., `--strobemers`) tells BLEND that it should link consecutive `neighbors` many minimizer k-mers to generate a strobemer sequence as seed and use the hash values of these minimizer k-mers to generate a hash value for the strobemer sequence using the SimHash hashing strategy as suggested in the BLEND paper.

```bash
--strobemers     BLEND-S: a seed links --neighbors consecutive minimizers of one strand
```

The following option (i.e., `immediate`) tells BLEND that it should link consecutive `neighbors` many overlapping k-mers to generate a seed sequence and use the hash values of these k-mers to generate a hash value for the seed sequence using the SimHash hashing strategy as suggested in the BLEND paper.

```bash
--immediate      BLEND-I: a seed combines --neighbors overlapping k-mers
```

The following option (i.e., `--no-anchor-verify`) turns off the verification of the anchors. minimap2 performs base-level alignment (`-c` or `-a`) in pieces: it cuts the alignment at some of the chained anchors, which is correct if the anchor is an exact match. As a fuzzy seed match of BLEND is not necessarily exact, `blend` compares the anchor to the reference sequence before each cut. If the anchor is not exact, `blend` does not cut the alignment there but aligns through it until the next exact anchor.

```bash
--no-anchor-verify  BLEND seeds: do not check the anchors where the alignment is cut into pieces
```

The following option (i.e., `--no-blend`) uses the minimizers of minimap2 instead of the BLEND seeds. With this option, the output of `blend` is identical to the output of the minimap2 version it includes.

```bash
--no-blend       minimizers in place of BLEND seeds: plain minimap2 2.31-r1302
```

BLEND provides the following preset options. The presets with `--strobemers` use the BLEND-S seeds, and the other presets use the BLEND-I seeds:

```bash
-x map-ont (-k9 -w10 --fixed-bits=32 --neighbors=7)
-x ava-ont (-k15 -w10 --fixed-bits=30 --neighbors=5 -e0 -m100 -r2k)
-x map-pb (-Hk13 -w10 --fixed-bits=32 --neighbors=7)
-x ava-pb (-Hk19 -Xw10 --fixed-bits=38 --neighbors=5 -e0 -m100)
-x map-hifi (--strobemers -k19 -w50 --fixed-bits=38 --neighbors=5 -U50,500 -g10k -A1 -B4 -O6,26 -E2,1 -s200)
-x ava-hifi (--strobemers -k25 -Xw200 --fixed-bits=50 --neighbors=7 -e0 -m100)
-x sr (-k21 -w11 --fixed-bits=32 --neighbors=5 and the short-read parameters of minimap2)
```

## Changes in version 1.1

- BLEND is based on minimap2 v2.31 (version 1.0: v2.24). The BLEND mechanism is a separate library in `src/` that other tools can use (see the [guide](./src/README.md)), and minimap2 is in `src/minimap2/`.
- BLEND compiles on ARM CPUs (NEON), and chooses the fastest SIMD implementation that the CPU supports at run time.
- `blend` cuts the base-level alignment only at the anchors that are exact matches (see `--no-anchor-verify`).
- `--no-blend` runs `blend` as plain minimap2.
- Fixed: with BLEND-I, an ambiguous character (e.g., `N`) in a sequence corrupted the hash values of all the following seeds of that sequence, and the estimated divergence (`dv` tag) was too high for the BLEND-S mappings on the reverse strand.
- Fixed: the script that finds the hash collisions of the seeds compared some minimizers with the wrong k-mer. It now uses the BLEND library ([test/figures/fuzzy_seed_matching](./test/figures/fuzzy_seed_matching/)).
- Removed unused options.

## Reproducing the results in the paper

We explain how to reproduce the results we show in the BLEND paper in the [test directory](./test/).

# <a name="cite"></a>Citing BLEND

If you use BLEND in your work, please cite:

```bibtex
@article{firtina_blend_2023,
  title = {{BLEND}: a fast, memory-efficient and accurate mechanism to find fuzzy seed matches in genome analysis},
  volume = {5},
  issn = {2631-9268},
  doi = {10.1093/nargab/lqad004},
  number = {1},
  journal = {NAR Genomics and Bioinformatics},
  author = {Firtina, Can and Park, Jisung and Alser, Mohammed and Kim, Jeremie S and Cali, Damla Senol and Shahroodi, Taha and Ghiasi, Nika Mansouri and Singh, Gagandeep and Kanellopoulos, Konstantinos and Alkan, Can and Mutlu, Onur},
  month = {mar},
  year = {2023},
  pages = {lqad004},
}
```
