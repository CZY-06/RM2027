#!/usr/bin/env bash
set -euo pipefail

remote_test_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
project_dir="$(cd -- "$remote_test_dir/../.." && pwd)"
output_dir="$project_dir/.pio/host-remote-control"
mkdir -p -- "$output_dir"

for yaw_flags in "" "-DRM2027_DISABLE_YAW=1"; do
    gcc $yaw_flags -std=c11 -Wall -Wextra -Werror -pedantic -g \
        -I"$project_dir/Test/Gimbal/Fold_Angle/stubs" \
        -I"$project_dir/Applacation" \
        -I"$project_dir/RC_Control_Computation" \
        -I"$remote_test_dir" \
        "$remote_test_dir/test_remote_bridge.c" \
        "$project_dir/Applacation/Remote_Control/OperatingMode.c" \
        "$remote_test_dir/Gimbal_RC_Bridge.c" \
        -o "$output_dir/test_remote_bridge"
    "$output_dir/test_remote_bridge"
done
