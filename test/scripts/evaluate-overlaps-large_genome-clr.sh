#!/bin/bash

BASE_DIR=$1
THREAD=$2

#Only the tools that were run are evaluated: the link to the file of a tool that was not run points to no file
FASTAS=""; for i in ${BASE_DIR}/*.fasta; do if [ -e "$i" ]; then FASTAS="${FASTAS} $i"; fi; done
PAFS=""; for i in ${BASE_DIR}/*.paf; do if [ -e "$i" ]; then PAFS="${PAFS} $i"; fi; done

#mkdir -p ${BASE_DIR}/dnadiff
#for i in ${FASTAS}; do fname=`basename $i | sed s/.fasta/_dnadiff/g`; 
#nucmer -l 100 -c 1000 -t ${THREAD} -p ${BASE_DIR}/dnadiff/$fname ${BASE_DIR}/ref.fa $i > ${BASE_DIR}/dnadiff/$fname.stdout 2> ${BASE_DIR}/dnadiff/$fname.stderr;
#dnadiff -d ${BASE_DIR}/dnadiff/$fname.delta -p ${BASE_DIR}/dnadiff/$fname >> ${BASE_DIR}/dnadiff/$fname.stdout 2>> ${BASE_DIR}/dnadiff/$fname.stderr; 
#done

rm -rf ${BASE_DIR}/quast
mkdir -p ${BASE_DIR}/quast
quast -t ${THREAD} -m 0 -o ${BASE_DIR}/quast --k-mer-size 13 --use-all-alignments --min-alignment 65 --min-identity 85.0 --large -r ${BASE_DIR}/ref.fa -k ${FASTAS} ${BASE_DIR}/ref.fa > ${BASE_DIR}/quast/quast.stdout 2> ${BASE_DIR}/quast/quast.stderr

#for i in ${PAFS}; do fname=`basename $i | sed s/.paf//g`; bash ../../../scripts/overlap_stats.sh ${BASE_DIR}/$fname; done
