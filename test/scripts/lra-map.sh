#!/bin/bash

OUTDIR=$1
PREFIX=$2
READS=$3
REF=$4
PRESET=$5 #CCS, CLR, ONT, CONTIG
THREAD=$6
THREAD_SORT=$7

/usr/bin/time -v -p -o "${OUTDIR}/${PREFIX}_lra-index.time" lra index -${PRESET} ${REF}
#Mapping and sorting run one after the other, so that the sorting threads do not take CPUs from the mapping threads
/usr/bin/time -v -p -o "${OUTDIR}/${PREFIX}_lra.time" lra align -${PRESET} -t ${THREAD} -p s ${REF} ${READS} > "${OUTDIR}/${PREFIX}_lra.sam"
/usr/bin/time -v -p -o "${OUTDIR}/${PREFIX}_lra_sort.time" samtools sort -l5 -m4G -@ ${THREAD_SORT} -o "${OUTDIR}/${PREFIX}_lra.bam" "${OUTDIR}/${PREFIX}_lra.sam" && rm "${OUTDIR}/${PREFIX}_lra.sam"
samtools index "${OUTDIR}/${PREFIX}_lra.bam"

