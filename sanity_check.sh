#!/bin/bash
# This script does a quick check if one GPU or all GPUs are in good health.
# usage: ./sanity_check.sh 0   // check GPU 0
#        ./sanity_check.sh 1   // check GPU 1
#        ./sanity_check.sh     // check All GPUs in the system

if [[ $# -eq 1 ]]; then
    args="--device $1"
fi

workdir=$(dirname -- "$0")
"$workdir"/cuda_memtest --stress --num_passes 1 --num_iterations 100 $args
exit $?
