#include "qemu/osdep.h"
#include "qemu/host-utils.h"
#include "qemu/vrf.h"
#include "qemu/cutils.h"

void vrf_ewma_update(VrfEwma *e, double sample)
{
    if (!e->valid) { e->value = sample; e->valid = true; }
    else { e->value += e->alpha * (sample - e->value); }
}

void vrf_budget_update(VrfBudget *b, double load)
{
    double low = b->target_load - b->hysteresis;
    double high = b->target_load + b->hysteresis;
    vrf_ewma_update(&b->load, load);
    if (b->load.value > high && b->current > b->minimum) {
        b->current = MAX(b->minimum, b->current - b->decrease);
    } else if (b->load.value < low && b->current < b->maximum) {
        b->current = MIN(b->maximum, b->current + b->increase);
    }
}

void vrf_block_complete(VrfBlockController *c, uint64_t latency_ns, bool error)
{
    if (!c || !c->limit) {
        return;
    }
    c->completed++;
    c->errors += error;
    vrf_ewma_update(&c->latency, latency_ns);
    if (error || c->latency.value > c->target_latency_ns) {
        c->limit = MAX(c->minimum,
                       (uint32_t)(c->limit * c->multiplicative_decrease));
    } else {
        c->limit = MIN(c->maximum, c->limit + c->additive_step);
    }
}

void vrf_histogram_add(VrfHistogram *h, uint64_t ns)
{
    unsigned b = ns ? 63 - clz64(ns) : 0;
    b = MIN(b, VRF_HISTOGRAM_BUCKETS - 1);
    h->buckets[b]++; h->count++;
}

uint64_t vrf_histogram_percentile(const VrfHistogram *h, unsigned percentile)
{
    uint64_t want, seen = 0;
    unsigned i;
    if (!h->count) return 0;
    percentile = MIN(percentile, 100);
    want = (h->count * percentile + 99) / 100;
    for (i = 0; i < VRF_HISTOGRAM_BUCKETS; i++) {
        seen += h->buckets[i];
        if (seen >= want) return i ? (UINT64_C(1) << i) - 1 : 0;
    }
    return UINT64_MAX;
}

bool vrf_hotspots_add(VrfHotspots *h, uint64_t key)
{
    uint32_t i, min;
    for (i = 0; i < h->used; i++) if (h->items[i].key == key) { h->items[i].samples++; return true; }
    h->sampled++;
    if (h->used == h->capacity) {
        if (!h->capacity) { h->dropped++; return false; }
        min = 0;
        for (i = 1; i < h->used; i++)
            if (h->items[i].samples < h->items[min].samples) min = i;
        h->items[min] = (VrfHotspot){ .key = key, .samples = 1 };
        h->dropped++;
        return true;
    }
    h->items[h->used++] = (VrfHotspot){ .key = key, .samples = 1 };
    return true;
}

void vrf_hotspots_reset(VrfHotspots *h) { h->used = h->sampled = h->dropped = 0; }

bool vrf_recorder_init(VrfRecorder *r, VrfEvent *events, uint32_t capacity)
{
    if (!capacity || !events) return false;
    *r = (VrfRecorder){ .events = events, .capacity = capacity };
    qemu_mutex_init(&r->lock);
    r->initialized = true;
    return true;
}

void vrf_recorder_cleanup(VrfRecorder *r)
{
    if (r->initialized) qemu_mutex_destroy(&r->lock);
    r->initialized = false;
}

void vrf_recorder_put(VrfRecorder *r, uint64_t ts, uint32_t type, const void *data, uint32_t size)
{
    if (!r->initialized) return;
    qemu_mutex_lock(&r->lock);
    VrfEvent *e = &r->events[r->next];
    e->sequence = r->count + r->overwritten + 1; e->timestamp_ns = ts; e->type = type;
    e->size = MIN(size, (uint32_t)sizeof(e->payload));
    memcpy(e->payload, data, e->size);
    r->next = (r->next + 1) % r->capacity;
    if (r->count < r->capacity) r->count++; else r->overwritten++;
    qemu_mutex_unlock(&r->lock);
}

const VrfEvent *vrf_recorder_get(const VrfRecorder *r, uint32_t index)
{
    if (index >= r->count) return NULL;
    return &r->events[(r->next + r->capacity - r->count + index) % r->capacity];
}

void vrf_recorder_dump_json(const VrfRecorder *r, FILE *fp)
{
    uint32_t i;
    if (!r->initialized) { fputs("{\"events\":[],\"overwritten\":0}\n", fp); return; }
    qemu_mutex_lock((QemuMutex *)&r->lock);
    fprintf(fp, "{\"overwritten\":%" PRIu64 ",\"events\":[", r->overwritten);
    for (i = 0; i < r->count; i++) {
        const VrfEvent *e = vrf_recorder_get(r, i);
        if (i) fputc(',', fp);
        fprintf(fp, "{\"sequence\":%" PRIu64 ",\"timestamp_ns\":%" PRIu64
                ",\"type\":%u,\"size\":%u,\"payload_hex\":\"",
                e->sequence, e->timestamp_ns, e->type, e->size);
        for (uint32_t j = 0; j < e->size; j++) fprintf(fp, "%02x", e->payload[j]);
        fputs("\"}", fp);
    }
    fputs("]}\n", fp);
    qemu_mutex_unlock((QemuMutex *)&r->lock);
}

void vrf_recorder_replay(const VrfRecorder *r, VrfReplayCallback callback,
                         void *opaque)
{
    uint32_t count;

    if (!r || !callback || !r->initialized) {
        return;
    }
    qemu_mutex_lock((QemuMutex *)&r->lock);
    count = r->count;
    for (uint32_t i = 0; i < count; i++) {
        uint32_t index = (r->next + r->capacity - count + i) % r->capacity;
        callback(&r->events[index], opaque);
    }
    qemu_mutex_unlock((QemuMutex *)&r->lock);
}
