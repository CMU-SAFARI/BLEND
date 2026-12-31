#!/bin/bash

OUTDIR=$1
PREFIX=$2
READS1=$3
READS2=$4
REF=$5
THREAD=$6
THREAD_SORT=$7
PARAMS=$8 #parameters to set on top of the default parameters

#Mapping and sorting run one after the other, so that the sorting threads do not take CPUs from the mapping threads
/usr/bin/time -vpo "${OUTDIR}/${PREFIX}_strobealign_map.time" strobealign -t ${THREAD} ${PARAMS} ${REF} ${READS1} ${READS2} > "${OUTDIR}/${PREFIX}_strobealign.sam"
/usr/bin/time -v -p -o "${OUTDIR}/${PREFIX}_strobealign_sort.time" samtools sort -l5 -m4G -@ ${THREAD_SORT} -o "${OUTDIR}/${PREFIX}_strobealign.bam" "${OUTDIR}/${PREFIX}_strobealign.sam" && rm "${OUTDIR}/${PREFIX}_strobealign.sam"
samtools index "${OUTDIR}/${PREFIX}_strobealign.bam"
