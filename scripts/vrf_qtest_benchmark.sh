#!/bin/sh
set -eu

build_dir=${1:?build directory required}
out=${2:-vrf-qtest-results.csv}
qemu="$PWD/$build_dir/qemu-system-x86_64"
fw="$PWD/$build_dir/tests/qtest/fw_cfg-test"
drive="$PWD/$build_dir/tests/qtest/drive_del-test"

printf 'workload,feature,mode,run,elapsed_ms\n' > "$out"
measure() {
    workload=$1 feature=$2 mode=$3 run=$4 binary=$5
    start=$(date +%s%N)
    if [ "$mode" = 1 ]; then
        env QTEST_QEMU_BINARY="$qemu" "$feature=1" "$binary" -m quick >/dev/null
    else
        QTEST_QEMU_BINARY="$qemu" "$binary" -m quick >/dev/null
    fi
    end=$(date +%s%N)
    printf '%s,%s,%s,%s,%s\n' "$workload" "$feature" "$mode" "$run" \
        "$(( (end - start) / 1000000 ))" >> "$out"
}

for run in 1 2 3 4 5; do
    measure fw_cfg QEMU_VRF_MMIO 0 "$run" "$fw"
    measure fw_cfg QEMU_VRF_MMIO 1 "$run" "$fw"
    measure drive_del QEMU_VRF_BLOCK 0 "$run" "$drive"
    measure drive_del QEMU_VRF_BLOCK 1 "$run" "$drive"
done
