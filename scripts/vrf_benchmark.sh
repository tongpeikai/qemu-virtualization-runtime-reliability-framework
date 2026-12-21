#!/bin/sh
set -eu

build_dir=${1:?build directory required}
out=${2:-vrf-results.csv}
qemu="$build_dir/qemu-system-x86_64"
printf 'feature,mode,run,elapsed_ms\n' > "$out"

measure() {
    feature=$1 mode=$2 run=$3
    start=$(date +%s%N)
    timeout 2 "$qemu" -machine none -accel tcg -display none -nodefaults -S >/dev/null 2>&1 || test $? -eq 124
    end=$(date +%s%N)
    elapsed=$(( (end - start) / 1000000 ))
    printf '%s,%s,%s,%s\n' "$feature" "$mode" "$run" "$elapsed" >> "$out"
}

for run in 1 2 3 4 5; do
    measure startup off "$run"
    QEMU_VRF_VCPU_BUDGET=1 measure vcpu_budget on "$run"
    QEMU_VRF_MMIO=1 measure mmio on "$run"
    QEMU_VRF_HOTSPOT=1 measure hotspot on "$run"
    QEMU_VRF_IRQ=1 measure irq on "$run"
    QEMU_VRF_BLOCK=1 measure block on "$run"
    QEMU_VRF_TIMER=1 measure timer on "$run"
done
