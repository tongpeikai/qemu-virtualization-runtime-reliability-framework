# Reproducible Commands

The focused build used for the current evidence was configured in WSL2 with:

```sh
./configure --target-list=x86_64-softmmu --disable-docs --disable-gtk \
  --disable-sdl --disable-werror
ninja -C build -j2 qemu-system-x86_64
ninja -C build -j2 tests/unit/test-vrf
./build/tests/unit/test-vrf
```

The bounded startup comparison can be repeated with:

```sh
./scripts/vrf_benchmark.sh ./build vrf-results.csv
```

This script measures only process startup/teardown on a minimal machine.  It
is not presented as a vCPU, MMIO, timer, or Block I/O performance result.

Real qtest baseline/on-off timing:

```sh
./scripts/vrf_qtest_benchmark.sh ./build vrf-qtest-results.csv
```

MMIO JSON export from the real fw_cfg qtest path:

```sh
QEMU_VRF_MMIO=1 QEMU_VRF_MMIO_DUMP=vrf-mmio.json \
  QTEST_QEMU_BINARY=$PWD/build/qemu-system-x86_64 \
  ./build/tests/qtest/fw_cfg-test -m quick
```

Bounded event export from a small TCG run:

```sh
QEMU_VRF_HOTSPOT=1 QEMU_VRF_EVENT_DUMP=vrf-events.json \
  timeout 2 ./build/qemu-system-x86_64 -machine pc -accel tcg \
  -display none -nodefaults -m 16M
```
