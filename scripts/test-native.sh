#!/usr/bin/env bash
# Copyright (c) 2024 S. Leclerc (sle118@hotmail.com)
#
# This file is part of the Pool Heater Controller component project.
#
# @project Pool Heater Controller Component
# @developer S. Leclerc (sle118@hotmail.com)
# @license MIT License
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.

set -euo pipefail
ulimit -c 0

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
repo_root="$(cd -- "$script_dir/.." && pwd)"
build_dir="${TMPDIR:-/tmp}/hayward-native-tests"
cxx="${CXX:-g++}"
failed=0
mkdir -p "$build_dir"
# Flatten tracked JSON fixtures outside the repository; the native test consumes
# these exact bytes rather than maintaining another set of copied captures.
python3 - "$repo_root" "$build_dir/frame-layout-packets.txt" <<'PY_FIXTURES'
import json
import pathlib
import sys

root = pathlib.Path(sys.argv[1])
records = []
for path in sorted((root / "tests/fixtures/packets").glob("*.json")):
    fixture = json.loads(path.read_text())
    records.extend((f"{path.stem}/{packet['id']}", packet) for packet in fixture["packets"])
for path in sorted((root / "tests/fixtures/active_tx").glob("*.json")):
    for transaction in json.loads(path.read_text())["transactions"]:
        for direction in ("command", "echo"):
            records.append((f"{path.stem}/{transaction['id']}/{direction}", transaction[direction]))
with pathlib.Path(sys.argv[2]).open("w") as output:
    for name, packet in records:
        if packet["checksum_valid"]:
            output.write(f"{name} {packet['source']} {packet['length']} " +
                         " ".join(packet["bytes"]) + "\n")
PY_FIXTURES

"$cxx" --version

frame_sources=(base_frame Schema protocol_core FrameClock FrameConditions1 FrameConditions1B
  FrameConditions2 FrameConditions2B FrameConditionsD FrameConf1 FrameConf2 FrameConf3
  FrameConf4 FrameConf5 FrameConf6 frame_registry)

run_test() {
  if "$@"; then
    echo "PASS: $*"
  else
    echo "FAIL: $*" >&2
    failed=1
  fi
}

for standard in c++17 c++20; do
  target_dir="$build_dir/$standard"
  mkdir -p "$target_dir"
  flags=(-std="$standard" -DHWP_NATIVE_TEST -D_GLIBCXX_ASSERTIONS
    -Wall -Wextra -Werror -Woverloaded-virtual -Wno-unused-parameter -Wno-unused-variable
    -Wno-unused-but-set-variable -Wno-sign-compare -ffunction-sections -fdata-sections
    -I"$repo_root/components/hwp" -I"$repo_root/components/hwp_simulator")
  frame_objects=()
  objects=()
  for source in "${frame_sources[@]}" Decoder hwp_web_dashboard hwp_simulator_engine; do
    source_dir="$repo_root/components/hwp"
    if [ "$source" = hwp_simulator_engine ]; then
      source_dir="$repo_root/components/hwp_simulator"
    fi
    object="$target_dir/$source.o"
    "$cxx" "${flags[@]}" -c "$source_dir/$source.cpp" -o "$object"
    objects+=("$object")
    for frame_source in "${frame_sources[@]}"; do
      if [ "$source" = "$frame_source" ]; then frame_objects+=("$object"); fi
    done
  done
  reversed=()
  for ((i=${#objects[@]}-1; i>=0; i--)); do reversed+=("${objects[i]}"); done
  for order in normal reversed; do
    library="$target_dir/libhwp-$order.a"
    rm -f "$library"
    if [ "$order" = normal ]; then
      ar rcs "$library" "${objects[@]}"
    else
      ar rcs "$library" "${reversed[@]}"
    fi
    object="$target_dir/test_frame_registry.o"
    "$cxx" "${flags[@]}" -c "$repo_root/tests/native/hwp/test_frame_registry.cpp" -o "$object"
    "$cxx" -Wl,--gc-sections "$object" "$library" -o "$target_dir/registry-archive-$order"
    run_test "$target_dir/registry-archive-$order"
  done
  reversed_frames=()
  for ((i=${#frame_objects[@]}-1; i>=0; i--)); do reversed_frames+=("${frame_objects[i]}"); done
  for order in normal reversed; do
    direct_objects=("${frame_objects[@]}")
    if [ "$order" = reversed ]; then direct_objects=("${reversed_frames[@]}"); fi
    "$cxx" -Wl,--gc-sections "$target_dir/test_frame_registry.o" "${direct_objects[@]}" \
      -o "$target_dir/registry-direct-$order"
    run_test "$target_dir/registry-direct-$order"
  done
  for test in test_protocol_core test_frame_contracts test_decoder_pulses test_web_dashboard \
      test_hwp_simulator test_frame_registry_types test_fan_traits test_frame_layout; do
    test_flags=()
    if [ "$test" = test_frame_layout ]; then test_flags=(-O2); fi
    "$cxx" "${flags[@]}" "${test_flags[@]}" "$repo_root/tests/native/hwp/$test.cpp" \
      -Wl,--gc-sections "$target_dir/libhwp-normal.a" -o "$target_dir/$test"
    if [ "$test" = test_frame_layout ]; then
      run_test "$target_dir/$test" "$build_dir/frame-layout-packets.txt"
    else
      run_test "$target_dir/$test"
    fi
  done
done

if [ "$failed" -ne 0 ]; then
  echo "Native tests failed." >&2
  exit 1
fi
echo "Native tests passed (C++17/C++20, archive/direct, normal/reversed order)."
