#!/usr/bin/env bash
set -euo pipefail

heading_test_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
heading_project_dir="$(cd -- "$heading_test_dir/../../.." && pwd)"
heading_output_dir="$heading_project_dir/.pio/host-heading"
mkdir -p -- "$heading_output_dir"

gcc -std=c11 -Wall -Wextra -Werror -pedantic -g \
    -fsanitize=address,undefined,float-cast-overflow -fno-omit-frame-pointer \
    -DRM2027_HOST_TEST=1 \
    -I"$heading_test_dir/stubs" -I"$heading_project_dir/Core/Inc" \
    -I"$heading_project_dir/IMU" -I"$heading_project_dir/Extern" -I"$heading_project_dir/PID" \
    "$heading_test_dir/Rate_Step_Test.c" \
    "$heading_test_dir/test_heading.c" \
    "$heading_project_dir/IMU/IMU.c" \
    "$heading_project_dir/IMU/BMI088.c" \
    "$heading_project_dir/IMU/Imu_Heading.c" \
    "$heading_project_dir/Extern/Classic/Chassis_Brake.c" \
    "$heading_project_dir/Extern/Classic/Chassis_Heading.c" \
    "$heading_project_dir/PID/PID.c" \
    -lm -o "$heading_output_dir/test_heading"
ASAN_OPTIONS=detect_leaks=0 "$heading_output_dir/test_heading"
