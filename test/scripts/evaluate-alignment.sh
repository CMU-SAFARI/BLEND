#!/bin/bash

#Alignment quality of the read mappings in each BAM file (samtools stats): reads, mapped reads, aligned bases,
#mismatches (edit distance, NM tag), error rate (mismatches / aligned bases) and supplementary alignments

#Only the tools that were run are evaluated: the link to the file of a tool that was not run points to no file
BAMS=""; for i in *.bam; do if [ -e "$i" ]; then BAMS="${BAMS} $i"; fi; done

for i in ${BAMS}; do samtools stats $i 2> $i.alnstats.err | grep '^SN' | cut -f 2- > $i.alnstats; done
