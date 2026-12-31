#!/bin/bash

#This script generates the data of the fuzzy seed matching statistics (Figure 7) using collisions.c, which finds the seeds
#using the BLEND library (../../../src). It needs a C compiler, samtools, and bowtie (version 1, only for PART2).

REF="../../data/e.coli-pb-sequelii/ref.fa"
SRC="../../../src"
#Number of neighbors and k-mer lengths of BLEND: the seed length (neighbors + k - 1) is always 16
SETTINGS="3:14 5:12 7:10 9:8 11:6 13:4"

cc -O2 -I ${SRC} collisions.c ${SRC}/blend.c ${SRC}/blend_scalar.c -o collisions || exit 1

######################################################
#PART1: Find the minimizers of the E. coli genome with and without the BLEND functionality, and report the pairs of non-identical minimizers with the same hash value.
#Each pair is reported once along with its edit distance in the *_sim.csv files. The statistics are in the *_collision_stats.txt files.
#The number and ratio of the pairs for each edit distance are written to fuzzy_matches.csv, which fuzzy.py uses to generate the figure.
######################################################

samtools faidx ${REF} "ecoli.genome" > ecoli_genome.fasta
echo "Edit Distance,Ratio,Number,Tool" > fuzzy_matches.csv

#Regular hash function that minimap2 uses: a single 16-mer per seed. This hash function cannot generate the same hash value for two different 16-mers.
./collisions -k 16 -n 1 -w 10 -l minimap2 -o fuzzy_matches.csv ecoli_genome.fasta > minimap2_sim.csv 2> minimap2_collision_stats.txt

for i in ${SETTINGS}; do
	n=${i%%:*}; k=${i##*:}
	./collisions -k ${k} -n ${n} -w 10 -l BLEND-${n} -o fuzzy_matches.csv ecoli_genome.fasta > blend_n${n}_sim.csv 2> blend_n${n}_collision_stats.txt
done

######################################################
#PART2: 1) We extract 25-mers from the E. coli reference genome and align them back to the same reference genome by allowing mismatches up to 3 characters
#2) We also extract the aligned regions from the reference genome.
#Our set includes: 1) The extracted 25-mers that have an alignment with at least 1 mismatch in the reference genome and 2) the portions in the reference genome that our extracted 25-mers align to with at most 3 mismatches.
#We then go through all 16-mers (i.e., not only the minimizers) of these sequences. We report the pairs of sequences that have non-identical 16-mers with the same hash value (*_kmer.csv files).
#Each pair of sequences is reported once. The statistics are in the *_kmer_stats.txt files.
######################################################

if ! command -v bowtie > /dev/null; then echo "bowtie (version 1) is not in PATH: skipping PART2"; exit 0; fi

#Extract non-overlapping 25-mers (separated by 100 characters to avoid potential repeats) from the E. coli genome
for ((i = 1; i < 4944400; i = i+100)); do echo "ecoli.genome:${i}-$(( i + 24 ))"; done > ecoli_regions.txt
samtools faidx -r ecoli_regions.txt ${REF} > ecoli_kmers.fasta
#1) Align 25-mers to the reference genome it is extracted from. Allow at most 3 mismatches. 2) Extract the alignments with at least 1 mismatch
bowtie-build -q ${REF} ecoli_index
bowtie -v 3 -a -f -x ecoli_index ecoli_kmers.fasta 2> bowtie.err | awk -F'\t' '$2 == "+" && $8 != ""' > bowtie.out

#The following generates a FASTA file for each group of sequences that align to each other. The IDs without the "_sim_" subsequence are the original k-mer we sampled
#The rest of the reads are the reference sequences that align to the sampled sequence
awk -F'\t' '{print $3":"$4+1"-"$4+25}' bowtie.out | sort -u > aligned_regions.txt
samtools faidx -r aligned_regions.txt ${REF} > aligned_regions.fasta
mkdir -p aligned_kmers; rm -f aligned_kmers/*.fasta
awk -F'\t' 'NR == FNR {if(substr($0,1,1) == ">"){id = substr($0,2)}else{seq[id] = $0}; next}
{
	f = "./aligned_kmers/ecoli_"$5".fasta";
	if(last != $1){if(lastf != "") close(lastf); print ">"$1"\n"$5 > f; last = $1; lastf = f}
	print ">"$3"_sim_"$4+1"_"$4+25"\n"seq[$3":"$4+1"-"$4+25] >> f;
}' aligned_regions.fasta bowtie.out

./collisions -s -k 16 -n 1 ./aligned_kmers/*.fasta > minimap2_kmer.csv 2> minimap2_kmer_stats.txt
for i in ${SETTINGS}; do
	n=${i%%:*}; k=${i##*:}
	./collisions -s -k ${k} -n ${n} ./aligned_kmers/*.fasta > blend_n${n}_kmer.csv 2> blend_n${n}_kmer_stats.txt
done
for i in minimap2_kmer_stats.txt blend_n{3,5,7,9,11,13}_kmer_stats.txt; do echo $i; cat $i; echo; done

rm -f ecoli_index*.ebwt ecoli_regions.txt aligned_regions.txt aligned_regions.fasta bowtie.out bowtie.err
