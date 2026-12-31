#!/bin/bash

OUTDIR=$1
PREFIX=$2
READS=$3
REF=$4
THREAD=$5

#S-conLSH needs a FASTQ file. The simulated datasets include only a FASTA file, so we generate a FASTQ file from it with fake quality scores
if [ ! -e "${READS}" ] && [ -e "${READS%.fastq}.fasta" ]; then seqtk seq -F I "${READS%.fastq}.fasta" > "${READS}.tmp.$$" && mv "${READS}.tmp.$$" "${READS}"; fi

/usr/bin/time -v -p -o "${OUTDIR}/${PREFIX}_conlsh.time" S-conLSH --threads ${THREAD} ${OUTDIR} ${REF} ${READS} --align 1 > "${OUTDIR}/${PREFIX}_conlsh.sam"

