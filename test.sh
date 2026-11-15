#!/bin/bash
# Run the official local test suite.  With no arguments all samples are run.
set -e
cd "$(dirname "$0")/testing"
if [ "$#" -eq 0 ]; then
    set -- samples/*.in
fi
python3 tester.py "$@"
