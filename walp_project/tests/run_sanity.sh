#!/usr/bin/env bash
# Software-only sanity test of the predictor logic (no gem5 needed).
set -e
cd "$(dirname "$0")"
mkdir -p inc/cpu/pred
cp ../src/walp_bp.hh inc/cpu/pred/walp_bp.hh
cp ../src/walp_bp.cc inc/cpu/pred/walp_bp.cc
g++ -std=c++17 -O2 -Wall -Wextra -Werror=reorder -Istubs -Iinc sanity.cpp inc/cpu/pred/walp_bp.cc -o sanity
./sanity
