#!/bin/bash

OUTDIR=$1
PREFIX=$2
READS1=$3
READS2=$4
REF=$5
THREAD=$6
THREAD_SORT=$7
PARAMS=$8 #parameters to set on top of the default parameters

/usr/bin/time -v -p -o "${OUTDIR}/${PREFIX}_minimap2_index.time" minimap2 -x sr -t ${THREAD} -d "${OUTDIR}/${PREFIX}_minimap2.ind" ${PARAMS} ${REF}
#Mapping and sorting run one after the other, so that the sorting threads do not take CPUs from the mapping threads
/usr/bin/time -v -p -o "${OUTDIR}/${PREFIX}_minimap2_map.time" minimap2 -ax sr -t ${THREAD} ${PARAMS} "${OUTDIR}/${PREFIX}_minimap2.ind" ${READS1} ${READS2} > "${OUTDIR}/${PREFIX}_minimap2.sam"
/usr/bin/time -v -p -o "${OUTDIR}/${PREFIX}_minimap2_sort.time" samtools sort -l5 -m4G -@ ${THREAD_SORT} -o "${OUTDIR}/${PREFIX}_minimap2.bam" "${OUTDIR}/${PREFIX}_minimap2.sam" && rm "${OUTDIR}/${PREFIX}_minimap2.sam"
samtools index "${OUTDIR}/${PREFIX}_minimap2.bam"

