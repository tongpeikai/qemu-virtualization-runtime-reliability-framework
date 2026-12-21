# QEMU Virtualization Runtime Reliability Framework

## Abstract

This work adds bounded, opt-in runtime diagnostics for QEMU.  The current
source baseline contains the shared primitives for adaptive budgets, latency
histograms, sampled hotspots, and event recording.  Adapters are connected at
existing QEMU subsystem boundaries and remain opt-in.

## Motivation

Runtime failures are easier to diagnose when measurements have explicit
bounds, clock domains, and loss accounting.  The framework preserves default
behavior and does not represent a complete virtual-machine replay facility.

## System Architecture and Core Contributions

Adapters target TCG execution, MemoryRegion dispatch, guest-memory sampling,
IRQ delivery, block admission, virtual timers, and structured event export.
Enable individual adapters with `QEMU_VRF_VCPU_BUDGET`, `QEMU_VRF_MMIO`,
`QEMU_VRF_HOTSPOT`, `QEMU_VRF_IRQ`, `QEMU_VRF_BLOCK`, or `QEMU_VRF_TIMER`.
The common implementation is in `include/qemu/vrf.h` and `util/vrf.c`.

## Algorithm Design and Implementation

EWMA values are guarded by hysteresis and limits; latency uses 32 logarithmic
fixed buckets; hotspots use a bounded Space-Saving-style replacement table;
events use a sequence-numbered ring with overwrite accounting.

## Experimental Evaluation and Reproducibility

Raw baseline/on-off startup data from a configured x86_64-softmmu QEMU build
are included in `vrf-results.csv`; the exact command is in
`scripts/vrf_benchmark.sh`.  The interpretation and scope of those small
synthetic measurements are documented in `EXPERIMENT_REPORT.md`.

## Limitations

The shared primitives alone do not prove subsystem integration.  They do not
infer guest response time, replace QEMU record/replay, or alter scheduling
unless an adapter explicitly invokes them.

## Build and Usage

The focused CI job configures an x86_64 TCG build and runs `test-vrf`.  Feature
adapters must remain disabled by default and require their own integration
tests before activation.
