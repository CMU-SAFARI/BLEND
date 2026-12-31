#!/bin/bash

OUTDIR=$1
PREFIX=$2
READS=$3
REF=$4
PRESETX=$5
THREAD=$6
THREAD_SORT=$7
PARAMS=$8 #parameters to set on top of the default parameters

/usr/bin/time -v -p -o "${OUTDIR}/${PREFIX}_blend_index.time" blend -x ${PRESETX} -t ${THREAD} -d "${OUTDIR}/${PREFIX}_blend.ind" ${PARAMS} ${REF}
#Mapping and sorting run one after the other, so that the sorting threads do not take CPUs from the mapping threads
/usr/bin/time -v -p -o "${OUTDIR}/${PREFIX}_blend_map.time" blend -ax ${PRESETX} -t ${THREAD} --secondary=no ${PARAMS} "${OUTDIR}/${PREFIX}_blend.ind" ${READS} > "${OUTDIR}/${PREFIX}_blend.sam"
/usr/bin/time -v -p -o "${OUTDIR}/${PREFIX}_blend_sort.time" samtools sort -l5 -m4G -@ ${THREAD_SORT} -o "${OUTDIR}/${PREFIX}_blend.bam" "${OUTDIR}/${PREFIX}_blend.sam" && rm "${OUTDIR}/${PREFIX}_blend.sam"
samtools index "${OUTDIR}/${PREFIX}_blend.bam"

