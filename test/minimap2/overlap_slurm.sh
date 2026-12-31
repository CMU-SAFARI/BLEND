#!/bin/bash

#Hifi "_eq" reads should have had -k31 but Minimap2 can only use k <= 28. So we set them to 28

THREAD="${THREAD:-32}" #32 threads unless THREAD is set (e.g., THREAD=16 bash overlap_slurm.sh)

SLURM_OPTIONS="-p bio"

#Optional arguments: the datasets to run, with the names used in the comments below
#(e.g., bash overlap_slurm.sh e.coli-pb-sequelii yeast-ont-pbsim-100x). Without arguments, all datasets are run.
ALL_DATASETS="e.coli-pb-sequelii e.coli-pb-rs yeast-pb-pbsim-200x yeast-ont-pbsim-100x d.ananassae-pb-sequelii chm13-pb-sequelii-16X chm13-ont-pbsim2"
for d in "$@"; do if [[ " ${ALL_DATASETS} " != *" $d "* ]]; then echo "Unknown dataset: $d (available: ${ALL_DATASETS})" >&2; exit 1; fi; done
DATASETS="$*"
selected() { [ -z "${DATASETS}" ] || [[ " ${DATASETS} " == *" $1 "* ]]; }

#e.coli-pb-sequelii
if selected e.coli-pb-sequelii; then
OUTDIR="./e.coli-pb-sequelii/overlap/"
READS="../data/e.coli-pb-sequelii/Ecoli.PB.HiFi.100X.fastq"
PRESET="ava-pb"

mkdir -p ${OUTDIR}

PREFIX="Ecoli.PB.HiFi.100X"
sbatch -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${THREAD} -J mmo.${PREFIX} ${SLURM_OPTIONS} --wrap="bash ../scripts/minimap2-overlap-hifi.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESET} ${THREAD}"

PREFIX="Ecoli.PB.HiFi.100X_eq"
PARAMS="-k28 -w200"
sbatch -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${THREAD} -J mmo.${PREFIX} ${SLURM_OPTIONS} --wrap="bash ../scripts/minimap2-overlap-hifi.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESET} ${THREAD} \"${PARAMS}\""
fi

#e.coli-pb-rs
if selected e.coli-pb-rs; then
OUTDIR="./e.coli-pb-rs/overlap/"
READS="../data/e.coli-pb-rs/SRR1509640_subreads.fastq"
PRESET="ava-pb"

mkdir -p ${OUTDIR}

PREFIX="SRR1509640_subreads"
sbatch -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${THREAD} -J mmo.${PREFIX} ${SLURM_OPTIONS} --wrap="bash ../scripts/minimap2-overlap.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESET} ${THREAD}"

PREFIX="SRR1509640_subreads_eq"
PARAMS="-k23 -w10"
sbatch -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${THREAD} -J mmo.${PREFIX} ${SLURM_OPTIONS} --wrap="bash ../scripts/minimap2-overlap.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESET} ${THREAD} \"${PARAMS}\""
fi

#yeast-pb-pbsim-200x
if selected yeast-pb-pbsim-200x; then
OUTDIR="./yeast-pb-pbsim-200x/overlap/"
READS="../data/yeast-pb-pbsim2/pbsim_yeast_200x.fasta"
PRESET="ava-pb"

mkdir -p ${OUTDIR}

PREFIX="pbsim_yeast_200x"
sbatch -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${THREAD} -J mmo.${PREFIX} ${SLURM_OPTIONS} --wrap="bash ../scripts/minimap2-overlap.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESET} ${THREAD}"

PREFIX="pbsim_yeast_200x_eq"
PARAMS="-k23 -w10"
sbatch -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${THREAD} -J mmo.${PREFIX} ${SLURM_OPTIONS} --wrap="bash ../scripts/minimap2-overlap.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESET} ${THREAD} \"${PARAMS}\""
fi

#yeast-ont-pbsim-100x
if selected yeast-ont-pbsim-100x; then
OUTDIR="./yeast-ont-pbsim-100x/overlap/"
READS="../data/yeast-ont-pbsim2/pbsim_yeast_100x.fasta"
PRESET="ava-ont"

mkdir -p ${OUTDIR}

PREFIX="pbsim_yeast_100x"
sbatch -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${THREAD} -J mmo.${PREFIX} ${SLURM_OPTIONS} --wrap="bash ../scripts/minimap2-overlap.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESET} ${THREAD}"

PREFIX="pbsim_yeast_100x_eq"
PARAMS="-k19 -w10"
sbatch -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${THREAD} -J mmo.${PREFIX} ${SLURM_OPTIONS} --wrap="bash ../scripts/minimap2-overlap.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESET} ${THREAD} \"${PARAMS}\""
fi

#d.ananassae-pb-sequelii
if selected d.ananassae-pb-sequelii; then
OUTDIR="./d.ananassae-pb-sequelii/overlap/"
READS="../data/d.ananassae-pb-sequelii/Dana.PB.HiFi.50X.fastq"
PRESET="ava-pb"

mkdir -p ${OUTDIR}

PREFIX="Dana.PB.HiFi.50X"
sbatch -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${THREAD} -J mmo.${PREFIX} ${SLURM_OPTIONS} --wrap="bash ../scripts/minimap2-overlap-hifi.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESET} ${THREAD}"

PREFIX="Dana.PB.HiFi.50X_eq"
PARAMS="-k28 -w200"
sbatch -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${THREAD} -J mmo.${PREFIX} ${SLURM_OPTIONS} --wrap="bash ../scripts/minimap2-overlap-hifi.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESET} ${THREAD} \"${PARAMS}\""
fi

#chm13-pb-sequelii-16X
if selected chm13-pb-sequelii-16X; then
OUTDIR="./chm13-pb-sequelii-16X/overlap/"
READS="../data/chm13-pb-sequelii-16X/SRR11292122-3_subreads.fastq"
PRESET="ava-pb"

mkdir -p ${OUTDIR}

PREFIX="SRR11292122-3_subreads"
sbatch -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${THREAD} -J mmo.${PREFIX} ${SLURM_OPTIONS} --wrap="bash ../scripts/minimap2-overlap-hifi.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESET} ${THREAD}"

PREFIX="SRR11292122-3_subreads_eq"
PARAMS="-k28 -w200"
sbatch -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${THREAD} -J mmo.${PREFIX} ${SLURM_OPTIONS} --wrap="bash ../scripts/minimap2-overlap-hifi.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESET} ${THREAD} \"${PARAMS}\""
fi

#chm13-ont-pbsim2
if selected chm13-ont-pbsim2; then
OUTDIR="./chm13-ont-pbsim2/overlap/"
READS="../data/chm13-ont-pbsim2/pbsim_chm13_30x.fasta"
PRESET="ava-ont"

mkdir -p ${OUTDIR}

PREFIX="pbsim_chm13_30x"
sbatch -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${THREAD} -J mmo.${PREFIX} ${SLURM_OPTIONS} --wrap="bash ../scripts/minimap2-overlap.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESET} ${THREAD}"

PREFIX="pbsim_chm13_30x_eq"
PARAMS="-k19 -w10"
sbatch -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${THREAD} -J mmo.${PREFIX} ${SLURM_OPTIONS} --wrap="bash ../scripts/minimap2-overlap.sh ${OUTDIR} ${PREFIX} ${READS} ${PRESET} ${THREAD} \"${PARAMS}\""
fi
