# Experimental Protocol

No performance result is reported until a configured QEMU build exists.  Each
experiment must save the exact command, host/target configuration, raw CSV or
JSON, and the enabled-feature mask.  Baseline and enabled runs use the same
synthetic workload, repetition count, and qtest seed.  Results are reported
with units and variance; a result without a measured improvement is retained
as such.

The required measurements are vCPU scheduling/fairness, MMIO P50/P95/P99 and
instrumentation overhead, hotspot precision and memory use, block throughput
and tail latency, timer drift, and recorder memory/processing overhead.
