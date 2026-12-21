# QEMU Virtualization Runtime Reliability Framework

## Status

This directory contains the bounded measurement primitives used by the
framework.  They are compiled into QEMU but have no effect unless a subsystem
explicitly creates and calls them.  This default-off property preserves QEMU's
existing behavior and deterministic execution modes.

## Architecture

Subsystem adapters are intended to sit at existing semantic boundaries: the
TCG execution loop, MemoryRegion dispatch, the guest-memory sampling boundary,
IRQ injection/delivery, block request admission, timer callbacks, and the
event/diagnostic export path.  Adapters must record only facts observable at
that boundary.  They must not infer guest response time or claim complete VM
replay.

The common primitives in `include/qemu/vrf.h` are bounded and allocation-free
after caller initialization:

* EWMA plus hysteresis and min/max limits for adaptive budgets;
* logarithmic fixed-capacity latency histograms;
* a capacity-limited Space-Saving-style hotspot table;
* a fixed-capacity sequence-numbered event ring with overwrite accounting.

The block controller, interrupt and timer adapters remain separate work items;
their ordering, cancellation, migration and clock-domain invariants must be
validated at their actual QEMU call sites before being enabled.

## Verification boundary

`tests/unit/test-vrf.c` tests the common primitives only.  It does not prove
that a device, vCPU, block backend, or timer is instrumented.  Integration
tests and baseline/on/off measurements must therefore be reported separately.
