#!/bin/bash
# Configure and build gitlite.  Run from anywhere; output is build/gitlite.
set -e
cd "$(dirname "$0")"
rm -rf build
cmake -B build
cmake --build build
