#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
include=$(python -c 'from pathlib import Path; import esphome; print(Path(esphome.__file__).parent.parent)')
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -I. -isystem "$include" tests/test_conversions.cpp -o "$work/test"
"$work/test"
python tests/test_codegen.py "$@"
