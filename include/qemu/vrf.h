/*
 * Virtualization Runtime Reliability Framework.
 *
 * These deliberately small, bounded primitives are policy-free: callers must
 * opt in and remain responsible for the semantics of the subsystem they
 * instrument.  In particular, the memory sampler is not a guest-wide trace.
 */
#ifndef QEMU_VRF_H
#define QEMU_VRF_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "qemu/thread.h"

typedef struct VrfEwma { double value; double alpha; bool valid; } VrfEwma;
void vrf_ewma_update(VrfEwma *e, double sample);

typedef struct VrfBudget {
    uint64_t current, minimum, maximum;
    uint64_t increase, decrease;
    double target_load, hysteresis;
    VrfEwma load;
} VrfBudget;
void vrf_budget_update(VrfBudget *b, double load);

#define VRF_HISTOGRAM_BUCKETS 32
typedef struct VrfHistogram { uint64_t count, buckets[VRF_HISTOGRAM_BUCKETS]; } VrfHistogram;
void vrf_histogram_add(VrfHistogram *h, uint64_t ns);
uint64_t vrf_histogram_percentile(const VrfHistogram *h, unsigned percentile);
typedef struct VrfMmioStats { uint64_t reads, writes, errors; VrfHistogram latency; } VrfMmioStats;
typedef struct VrfTimerStats { uint64_t fired, overdue; int64_t max_drift_ns; } VrfTimerStats;
typedef struct VrfIrqStats {
    uint64_t triggered, delivered, duplicate, pending;
    int64_t max_delivery_ns;
} VrfIrqStats;

typedef struct VrfBlockController {
    uint32_t limit, minimum, maximum, additive_step;
    double multiplicative_decrease, target_latency_ns;
    VrfEwma latency;
    uint64_t submitted, completed, errors;
    uint32_t active;
} VrfBlockController;
void vrf_block_complete(VrfBlockController *c, uint64_t latency_ns, bool error);

typedef struct VrfHotspot { uint64_t key, samples; } VrfHotspot;
typedef struct VrfHotspots { VrfHotspot *items; uint32_t capacity, used; uint64_t sampled, dropped; } VrfHotspots;
bool vrf_hotspots_add(VrfHotspots *h, uint64_t key);
void vrf_hotspots_reset(VrfHotspots *h);

#define VRF_EVENT_PAYLOAD 48
typedef struct VrfEvent { uint64_t sequence, timestamp_ns; uint32_t type, size; uint8_t payload[VRF_EVENT_PAYLOAD]; } VrfEvent;
typedef struct VrfRecorder {
    VrfEvent *events;
    uint32_t capacity, next, count;
    uint64_t overwritten;
    QemuMutex lock;
    bool initialized;
} VrfRecorder;
typedef void (*VrfReplayCallback)(const VrfEvent *event, void *opaque);
bool vrf_recorder_init(VrfRecorder *r, VrfEvent *events, uint32_t capacity);
void vrf_recorder_cleanup(VrfRecorder *r);
void vrf_recorder_put(VrfRecorder *r, uint64_t timestamp_ns, uint32_t type, const void *data, uint32_t size);
const VrfEvent *vrf_recorder_get(const VrfRecorder *r, uint32_t index);
void vrf_recorder_dump_json(const VrfRecorder *r, FILE *fp);
void vrf_recorder_replay(const VrfRecorder *r, VrfReplayCallback callback,
                         void *opaque);

#endif
