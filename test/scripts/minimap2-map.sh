#!/bin/bash

OUTDIR=$1
PREFIX=$2
READS=$3
REF=$4
PRESET=$5
THREAD=$6
THREAD_SORT=$7
PARAMS=$8 #parameters to set on top of the default parameters

/usr/bin/time -v -p -o "${OUTDIR}/${PREFIX}_minimap2_index.time" minimap2 -x ${PRESET} -t ${THREAD} -d "${OUTDIR}/${PREFIX}_minimap2.ind" ${PARAMS} ${REF}
#Mapping and sorting run one after the other, so that the sorting threads do not take CPUs from the mapping threads
/usr/bin/time -v -p -o "${OUTDIR}/${PREFIX}_minimap2_map.time" minimap2 -ax ${PRESET} -t ${THREAD} --secondary=no ${PARAMS} "${OUTDIR}/${PREFIX}_minimap2.ind" ${READS} > "${OUTDIR}/${PREFIX}_minimap2.sam"
/usr/bin/time -v -p -o "${OUTDIR}/${PREFIX}_minimap2_sort.time" samtools sort -l5 -m4G -@ ${THREAD_SORT} -o "${OUTDIR}/${PREFIX}_minimap2.bam" "${OUTDIR}/${PREFIX}_minimap2.sam" && rm "${OUTDIR}/${PREFIX}_minimap2.sam"
samtools index "${OUTDIR}/${PREFIX}_minimap2.bam"

