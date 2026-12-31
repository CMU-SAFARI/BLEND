#!/bin/bash

THREAD="${THREAD:-32}" #32 threads unless THREAD is set (e.g., THREAD=16 bash overlap.sh)

#Optional arguments: the datasets to run, with the names used in the comments below
#(e.g., bash overlap.sh e.coli-pb-sequelii yeast-ont-pbsim-100x). Without arguments, all datasets are run.
ALL_DATASETS="e.coli-pb-sequelii e.coli-pb-rs yeast-pb-pbsim-200x yeast-ont-pbsim-100x d.ananassae-pb-sequelii chm13-pb-sequelii-16X chm13-ont-pbsim2"
for d in "$@"; do if [[ " ${ALL_DATASETS} " != *" $d "* ]]; then echo "Unknown dataset: $d (available: ${ALL_DATASETS})" >&2; exit 1; fi; done
DATASETS="$*"
selected() { [ -z "${DATASETS}" ] || [[ " ${DATASETS} " == *" $1 "* ]]; }

#e.coli-pb-sequelii
if selected e.coli-pb-sequelii; then
OUTDIR="./e.coli-pb-sequelii/overlap/"
READS="../data/e.coli-pb-sequelii/Ecoli.PB.HiFi.100X.fastq"
PRESETX="ava-hifi"

mkdir -p ${OUTDIR}

#The following is the run using default parameters:
PREFIX="Ecoli.PB.HiFi.100X"
bash ../scripts/blend-overlap.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESETX} ${THREAD} > ${OUTDIR}/${PREFIX}.out 2> ${OUTDIR}/${PREFIX}.err

PREFIX="Ecoli.PB.HiFi.100X_blendi"
PARAMS="--immediate"
bash ../scripts/blend-overlap.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESETX} ${THREAD} "${PARAMS}" > ${OUTDIR}/${PREFIX}.out 2> ${OUTDIR}/${PREFIX}.err
fi

#e.coli-pb-rs
if selected e.coli-pb-rs; then
OUTDIR="./e.coli-pb-rs/overlap/"
READS="../data/e.coli-pb-rs/SRR1509640_subreads.fastq"
PRESETX="ava-pb"

mkdir -p ${OUTDIR}

#The following is the run using default parameters:
PREFIX="SRR1509640_subreads"
bash ../scripts/blend-overlap.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESETX} ${THREAD} > ${OUTDIR}/${PREFIX}.out 2> ${OUTDIR}/${PREFIX}.err

PREFIX="SRR1509640_subreads_blends"
PARAMS="--strobemers"
bash ../scripts/blend-overlap.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESETX} ${THREAD} "${PARAMS}" > ${OUTDIR}/${PREFIX}.out 2> ${OUTDIR}/${PREFIX}.err
fi

#yeast-pb-pbsim-200x
if selected yeast-pb-pbsim-200x; then
OUTDIR="./yeast-pb-pbsim-200x/overlap/"
READS="../data/yeast-pb-pbsim2/pbsim_yeast_200x.fasta"
PRESETX="ava-pb"

mkdir -p ${OUTDIR}

#The following is the run using default parameters:
PREFIX="pbsim_yeast_200x"
bash ../scripts/blend-overlap.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESETX} ${THREAD} > ${OUTDIR}/${PREFIX}.out 2> ${OUTDIR}/${PREFIX}.err

PREFIX="pbsim_yeast_200x_blends"
PARAMS="--strobemers"
bash ../scripts/blend-overlap.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESETX} ${THREAD} "${PARAMS}" > ${OUTDIR}/${PREFIX}.out 2> ${OUTDIR}/${PREFIX}.err
fi

#yeast-ont-pbsim-100x
if selected yeast-ont-pbsim-100x; then
OUTDIR="./yeast-ont-pbsim-100x/overlap/"
READS="../data/yeast-ont-pbsim2/pbsim_yeast_100x.fasta"
PRESETX="ava-ont"

mkdir -p ${OUTDIR}

#The following is the run using default parameters:
PREFIX="pbsim_yeast_100x"
bash ../scripts/blend-overlap.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESETX} ${THREAD} > ${OUTDIR}/${PREFIX}.out 2> ${OUTDIR}/${PREFIX}.err

PREFIX="pbsim_yeast_100x_blends"
PARAMS="--strobemers"
bash ../scripts/blend-overlap.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESETX} ${THREAD} "${PARAMS}" > ${OUTDIR}/${PREFIX}.out 2> ${OUTDIR}/${PREFIX}.err
fi

#d.ananassae-pb-sequelii
if selected d.ananassae-pb-sequelii; then
OUTDIR="./d.ananassae-pb-sequelii/overlap/"
READS="../data/d.ananassae-pb-sequelii/Dana.PB.HiFi.50X.fastq"
PRESETX="ava-hifi"

mkdir -p ${OUTDIR}

#The following is the run using default parameters:
PREFIX="Dana.PB.HiFi.50X"
bash ../scripts/blend-overlap.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESETX} ${THREAD} > ${OUTDIR}/${PREFIX}.out 2> ${OUTDIR}/${PREFIX}.err

PREFIX="Dana.PB.HiFi.50X_blendi"
PARAMS="--immediate"
bash ../scripts/blend-overlap.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESETX} ${THREAD} "${PARAMS}" > ${OUTDIR}/${PREFIX}.out 2> ${OUTDIR}/${PREFIX}.err
fi

#chm13-pb-sequelii-16X
if selected chm13-pb-sequelii-16X; then
OUTDIR="./chm13-pb-sequelii-16X/overlap/"
READS="../data/chm13-pb-sequelii-16X/SRR11292122-3_subreads.fastq"
PRESETX="ava-hifi"

mkdir -p ${OUTDIR}

#The following is the run using default parameters:
PREFIX="SRR11292122-3_subreads"
bash ../scripts/blend-overlap.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESETX} ${THREAD} > ${OUTDIR}/${PREFIX}.out 2> ${OUTDIR}/${PREFIX}.err

PREFIX="SRR11292122-3_subreads_blendi"
PARAMS="--immediate"
bash ../scripts/blend-overlap.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESETX} ${THREAD} "${PARAMS}" > ${OUTDIR}/${PREFIX}.out 2> ${OUTDIR}/${PREFIX}.err
fi

#chm13-ont-pbsim2
if selected chm13-ont-pbsim2; then
OUTDIR="./chm13-ont-pbsim2/overlap/"
READS="../data/chm13-ont-pbsim2/pbsim_chm13_30x.fasta"
PRESETX="ava-ont"

mkdir -p ${OUTDIR}

#The following is the run using default parameters:
PREFIX="pbsim_chm13_30x"
bash ../scripts/blend-overlap.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESETX} ${THREAD} > ${OUTDIR}/${PREFIX}.out 2> ${OUTDIR}/${PREFIX}.err

PREFIX="pbsim_chm13_30x_blends"
PARAMS="--strobemers"
bash ../scripts/blend-overlap.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESETX} ${THREAD} "${PARAMS}" > ${OUTDIR}/${PREFIX}.out 2> ${OUTDIR}/${PREFIX}.err
fi
