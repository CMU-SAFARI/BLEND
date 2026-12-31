#!/bin/bash

for i in `echo *.bam`; do if [ -e "$i" ]; then samtools view -h $i | ../../../scripts/paftools.js mapeval -m2 - > $i.mapeval; fi; done
rm -f lra.bam.mapeval

