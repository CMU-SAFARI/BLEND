#!/bin/bash

THREAD="${THREAD:-32}" #32 threads unless THREAD is set (e.g., THREAD=16 bash read_mapping_slurm.sh)
THREAD_SORT=8
TOT_THREAD=${THREAD} #mapping and sorting run one after the other

SLURM_OPTIONS="-p bio"

#Optional arguments: the datasets to run, with the names used in the comments below
#(e.g., bash read_mapping_slurm.sh e.coli-pb-sequelii yeast-ont-pbsim-100x). Without arguments, all datasets are run.
ALL_DATASETS="e.coli-pb-sequelii e.coli-pb-rs yeast-pb-pbsim-200x yeast-ont-pbsim-100x yeast-illumina d.ananassae-pb-sequelii chm13-pb-sequelii-16X chm13-ont-pbsim2 hg002-pb-ccs-52X"
for d in "$@"; do if [[ " ${ALL_DATASETS} " != *" $d "* ]]; then echo "Unknown dataset: $d (available: ${ALL_DATASETS})" >&2; exit 1; fi; done
DATASETS="$*"
selected() { [ -z "${DATASETS}" ] || [[ " ${DATASETS} " == *" $1 "* ]]; }

#e.coli-pb-sequelii
if selected e.coli-pb-sequelii; then
OUTDIR="./e.coli-pb-sequelii/read_mapping/"
READS="../data/e.coli-pb-sequelii/Ecoli.PB.HiFi.100X.fastq"
REF="../data/e.coli-pb-sequelii/ref.fa"
PRESET="map-hifi"

mkdir -p ${OUTDIR}

PREFIX="Ecoli.PB.HiFi.100X"
sbatch -J mm2.${PREFIX} -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${TOT_THREAD} $SLURM_OPTIONS --wrap="/usr/bin/time -vpo ${OUTDIR}/${PREFIX}.time bash ../scripts/minimap2-map.sh ${OUTDIR} ${PREFIX} ${READS} ${REF} ${PRESET} ${THREAD} ${THREAD_SORT}"

PREFIX="Ecoli.PB.HiFi.100X_eq"
PARAMS="-k23 -w50"
sbatch -J mm2.${PREFIX} -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${TOT_THREAD} $SLURM_OPTIONS --wrap="/usr/bin/time -vpo ${OUTDIR}/${PREFIX}.time bash ../scripts/minimap2-map.sh ${OUTDIR} ${PREFIX} ${READS} ${REF} ${PRESET} ${THREAD} ${THREAD_SORT} \"${PARAMS}\""
fi

#e.coli-pb-rs
if selected e.coli-pb-rs; then
OUTDIR="./e.coli-pb-rs/read_mapping/"
READS="../data/e.coli-pb-rs/SRR1509640_subreads.fastq"
REF="../data/e.coli-pb-rs/ref.fa"
PRESET="map-pb"

mkdir -p ${OUTDIR}

PREFIX="SRR1509640_subreads"
sbatch -J mm2.${PREFIX} -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${TOT_THREAD} $SLURM_OPTIONS --wrap="/usr/bin/time -vpo ${OUTDIR}/${PREFIX}.time bash ../scripts/minimap2-map.sh ${OUTDIR} ${PREFIX} ${READS} ${REF} ${PRESET} ${THREAD} ${THREAD_SORT}"
fi

#yeast-pb-pbsim-200x
if selected yeast-pb-pbsim-200x; then
OUTDIR="./yeast-pb-pbsim-200x/read_mapping/"
READS="../data/yeast-pb-pbsim2/pbsim_yeast_200x.fasta"
REF="../data/yeast-pb-pbsim2/ref.fa"
PRESET="map-pb"

mkdir -p ${OUTDIR}

PREFIX="pbsim_yeast_200x"
sbatch -J mm2.${PREFIX} -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${TOT_THREAD} $SLURM_OPTIONS --wrap="/usr/bin/time -vpo ${OUTDIR}/${PREFIX}.time bash ../scripts/minimap2-map.sh ${OUTDIR} ${PREFIX} ${READS} ${REF} ${PRESET} ${THREAD} ${THREAD_SORT}"
fi

#yeast-ont-pbsim-100x
if selected yeast-ont-pbsim-100x; then
OUTDIR="./yeast-ont-pbsim-100x/read_mapping/"
READS="../data/yeast-ont-pbsim2/pbsim_yeast_100x.fasta"
REF="../data/yeast-ont-pbsim2/ref.fa"
PRESET="map-ont"

mkdir -p ${OUTDIR}

PREFIX="pbsim_yeast_100x"
sbatch -J mm2.${PREFIX} -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${TOT_THREAD} $SLURM_OPTIONS --wrap="/usr/bin/time -vpo ${OUTDIR}/${PREFIX}.time bash ../scripts/minimap2-map.sh ${OUTDIR} ${PREFIX} ${READS} ${REF} ${PRESET} ${THREAD} ${THREAD_SORT}"
fi

#yeast-illumina
if selected yeast-illumina; then
OUTDIR="./yeast-illumina/read_mapping/"
READS1="../data/yeast-illumina/ERR1938683_1.fastq"
READS2="../data/yeast-illumina/ERR1938683_2.fastq"
REF="../data/yeast-illumina/ref.fa"
PRESET="sr"

mkdir -p ${OUTDIR}

PREFIX="ERR1938683"
sbatch -J mm2.${PREFIX} -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${TOT_THREAD} $SLURM_OPTIONS --wrap="/usr/bin/time -vpo ${OUTDIR}/${PREFIX}.time bash ../scripts/minimap2-map_short.sh ${OUTDIR} ${PREFIX} ${READS1} ${READS2} ${REF} ${THREAD} ${THREAD_SORT}"

PREFIX="ERR1938683_eq"
PARAMS="-k25 -w11"
sbatch -J mm2.${PREFIX} -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${TOT_THREAD} $SLURM_OPTIONS --wrap="/usr/bin/time -vpo ${OUTDIR}/${PREFIX}.time bash ../scripts/minimap2-map_short.sh ${OUTDIR} ${PREFIX} ${READS1} ${READS2} ${REF} ${THREAD} ${THREAD_SORT} \"${PARAMS}\""
fi

#d.ananassae-pb-sequelii
if selected d.ananassae-pb-sequelii; then
OUTDIR="./d.ananassae-pb-sequelii/read_mapping/"
READS="../data/d.ananassae-pb-sequelii/Dana.PB.HiFi.50X.fastq"
REF="../data/d.ananassae-pb-sequelii/ref.fa"
PRESET="map-hifi"

mkdir -p ${OUTDIR}

PREFIX="Dana.PB.HiFi.50X"
sbatch -J mm2.${PREFIX} -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${TOT_THREAD} $SLURM_OPTIONS --wrap="/usr/bin/time -vpo ${OUTDIR}/${PREFIX}.time bash ../scripts/minimap2-map.sh ${OUTDIR} ${PREFIX} ${READS} ${REF} ${PRESET} ${THREAD} ${THREAD_SORT}"

PREFIX="Dana.PB.HiFi.50X_eq"
PARAMS="-k23 -w50"
sbatch -J mm2.${PREFIX} -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${TOT_THREAD} $SLURM_OPTIONS --wrap="/usr/bin/time -vpo ${OUTDIR}/${PREFIX}.time bash ../scripts/minimap2-map.sh ${OUTDIR} ${PREFIX} ${READS} ${REF} ${PRESET} ${THREAD} ${THREAD_SORT} \"${PARAMS}\""
fi

#chm13-pb-sequelii-16X
if selected chm13-pb-sequelii-16X; then
OUTDIR="./chm13-pb-sequelii-16X/read_mapping/"
READS="../data/chm13-pb-sequelii-16X/SRR11292122-3_subreads.fastq"
REF="../data/chm13-pb-sequelii-16X/ref.fa"
PRESET="map-hifi"

mkdir -p ${OUTDIR}

PREFIX="SRR11292122-3_subreads"
sbatch -J mm2.${PREFIX} -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${TOT_THREAD} $SLURM_OPTIONS --wrap="/usr/bin/time -vpo ${OUTDIR}/${PREFIX}.time bash ../scripts/minimap2-map.sh ${OUTDIR} ${PREFIX} ${READS} ${REF} ${PRESET} ${THREAD} ${THREAD_SORT}"

PREFIX="SRR11292122-3_subreads_eq"
PARAMS="-k23 -w50"
sbatch -J mm2.${PREFIX} -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${TOT_THREAD} $SLURM_OPTIONS --wrap="/usr/bin/time -vpo ${OUTDIR}/${PREFIX}.time bash ../scripts/minimap2-map.sh ${OUTDIR} ${PREFIX} ${READS} ${REF} ${PRESET} ${THREAD} ${THREAD_SORT} \"${PARAMS}\""
fi

#chm13-ont-pbsim2
if selected chm13-ont-pbsim2; then
OUTDIR="./chm13-ont-pbsim2/read_mapping/"
READS="../data/chm13-ont-pbsim2/pbsim_chm13_30x.fasta"
REF="../data/chm13-ont-pbsim2/ref.fa"
PRESET="map-ont"

mkdir -p ${OUTDIR}

PREFIX="pbsim_chm13_30x"
sbatch -J mm2.${PREFIX} -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${TOT_THREAD} $SLURM_OPTIONS --wrap="/usr/bin/time -vpo ${OUTDIR}/${PREFIX}.time bash ../scripts/minimap2-map.sh ${OUTDIR} ${PREFIX} ${READS} ${REF} ${PRESET} ${THREAD} ${THREAD_SORT}"
fi

#hg002-pb-ccs-52X
if selected hg002-pb-ccs-52X; then
OUTDIR="./hg002-pb-ccs-52X/read_mapping/"
READS="../data/hg002-pb-ccs-52X/SRR10382244-9.fastq"
REF="../data/hg002-pb-ccs-52X/ref.fa"
PRESET="map-hifi"

mkdir -p ${OUTDIR}

PREFIX="SRR10382244-9"
sbatch -J mm2.${PREFIX} -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${TOT_THREAD} $SLURM_OPTIONS --wrap="/usr/bin/time -vpo ${OUTDIR}/${PREFIX}.time bash ../scripts/minimap2-map.sh ${OUTDIR} ${PREFIX} ${READS} ${REF} ${PRESET} ${THREAD} ${THREAD_SORT}; /usr/bin/time -vpo ${OUTDIR}/${PREFIX}_sniffles.time sniffles --allow-overwrite -i ${OUTDIR}/${PREFIX}_minimap2.bam --threads ${TOT_THREAD} -v ${OUTDIR}/${PREFIX}_minimap2.vcf.gz"

PREFIX="SRR10382244-9_eq"
PARAMS="-k23 -w50"
sbatch -J mm2.${PREFIX} -o ${OUTDIR}/${PREFIX}.out -e ${OUTDIR}/${PREFIX}.err -c ${TOT_THREAD} $SLURM_OPTIONS --wrap="/usr/bin/time -vpo ${OUTDIR}/${PREFIX}.time bash ../scripts/minimap2-map.sh ${OUTDIR} ${PREFIX} ${READS} ${REF} ${PRESET} ${THREAD} ${THREAD_SORT} \"${PARAMS}\"; /usr/bin/time -vpo ${OUTDIR}/${PREFIX}_sniffles.time sniffles --allow-overwrite -i ${OUTDIR}/${PREFIX}_minimap2.bam --threads ${TOT_THREAD} -v ${OUTDIR}/${PREFIX}_minimap2.vcf.gz"
fi
