#!/usr/bin/env bash
set -euo pipefail
root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)"
out="$root/.pio/host-fold-angle"
mkdir -p -- "$out"
gcc -std=c11 -Wall -Wextra -Werror -pedantic -g \
    -fsanitize=address,undefined -fno-omit-frame-pointer \
    -DRM2027_BOARD_ROLE=2 -DFOLD_ANGLE_HOST_TEST=1 \
    -I"$root/Test/Fold_Angle/stubs" -I"$root/Core/Inc" -I"$root/Test/Gimbal_Test" \
    -I"$root/Test/Upper_Board" -I"$root/Motor_Drivers" -I"$root/PID" \
    -I"$root/Extern" \
    "$root/Test/Fold_Angle/test_fold_angle.c" \
    "$root/Test/Gimbal_Test/Fold_Angle_Test.c" \
    "$root/Motor_Drivers/DM_ControlMode.c" \
    "$root/Motor_Drivers/DM_J4310_2EC_Driver.c" \
    "$root/PID/PID.c" \
    "$root/Extern/Common/CAN_Tx.c" \
    -lm -o "$out/test_fold_angle"
ASAN_OPTIONS=detect_leaks=0 "$out/test_fold_angle"

for yaw_flags in "" "-DRM2027_DISABLE_YAW=1"; do
gcc $yaw_flags -std=c11 -Wall -Wextra -Werror -pedantic -g \
    -I"$root/Test/Fold_Angle/stubs" -I"$root/Applacation" -I"$root/RC_Control_Computation" \
    -I"$root/Test/Gimbal_Test" "$root/Test/Fold_Angle/test_remote_bridge.c" \
    "$root/Applacation/Remote_Control/OperatingMode.c" "$root/Test/Gimbal_Test/Gimbal_RC_Bridge.c" \
    -o "$out/test_remote_bridge"
"$out/test_remote_bridge"
done

gcc -std=c11 -Wall -Wextra -Werror -pedantic -I"$root/Test/Fold_Angle/stubs" \
    -I"$root/TWO_Borad_Connect" "$root/Test/Fold_Angle/test_fold_telemetry.c" \
    "$root/TWO_Borad_Connect/Two_Board.c" -lm -o "$out/test_fold_telemetry"
"$out/test_fold_telemetry"
