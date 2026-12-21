#include "qemu/osdep.h"
#include "qemu/vrf.h"

static void test_budget(void)
{
    VrfBudget b = { .current = 10, .minimum = 2, .maximum = 20,
                    .increase = 2, .decrease = 3, .target_load = .5,
                    .hysteresis = .1, .load = { .alpha = 1.0 } };
    vrf_budget_update(&b, .9); g_assert_cmpuint(b.current, ==, 7);
    vrf_budget_update(&b, .1); g_assert_cmpuint(b.current, ==, 9);
}

static void test_histogram(void)
{
    VrfHistogram h = { 0 };
    vrf_histogram_add(&h, 1); vrf_histogram_add(&h, 8); vrf_histogram_add(&h, 64);
    g_assert_cmpuint(h.count, ==, 3);
    g_assert_cmpuint(vrf_histogram_percentile(&h, 50), >=, 7);
}

static void test_bounded_structures(void)
{
    VrfHotspot items[1]; VrfHotspots h = { .items = items, .capacity = 1 };
    g_assert_true(vrf_hotspots_add(&h, 1));
    g_assert_true(vrf_hotspots_add(&h, 1));
    g_assert_true(vrf_hotspots_add(&h, 2));
    g_assert_cmpuint(h.dropped, ==, 1);
    VrfEvent events[2]; VrfRecorder r;
    g_assert_true(vrf_recorder_init(&r, events, 2));
    uint32_t p = 7;
    vrf_recorder_put(&r, 10, 1, &p, sizeof(p));
    vrf_recorder_put(&r, 11, 2, &p, sizeof(p));
    vrf_recorder_put(&r, 12, 3, &p, sizeof(p));
    g_assert_cmpuint(r.overwritten, ==, 1);
    g_assert_cmpuint(vrf_recorder_get(&r, 0)->type, ==, 2);
    vrf_recorder_cleanup(&r);
}

static void test_block_aimd(void)
{
    VrfBlockController c = { .limit = 8, .minimum = 1, .maximum = 16,
                             .additive_step = 1,
                             .multiplicative_decrease = .5,
                             .target_latency_ns = 100,
                             .latency = { .alpha = 1.0 } };
    vrf_block_complete(&c, 200, false);
    g_assert_cmpuint(c.limit, ==, 4);
    vrf_block_complete(&c, 10, false);
    g_assert_cmpuint(c.limit, ==, 5);
}

static void replay_count(const VrfEvent *event, void *opaque)
{
    guint *count = opaque;
    (*count) += event->type != 0;
}

static void test_replay(void)
{
    VrfEvent events[2]; VrfRecorder r; guint count = 0;
    g_assert_true(vrf_recorder_init(&r, events, 2));
    vrf_recorder_put(&r, 1, 1, NULL, 0);
    vrf_recorder_put(&r, 2, 2, NULL, 0);
    vrf_recorder_put(&r, 3, 3, NULL, 0);
    vrf_recorder_replay(&r, replay_count, &count);
    g_assert_cmpuint(count, ==, 2);
    vrf_recorder_cleanup(&r);
}

int main(int argc, char **argv)
{
    g_test_init(&argc, &argv, NULL);
    g_test_add_func("/vrf/budget", test_budget);
    g_test_add_func("/vrf/histogram", test_histogram);
    g_test_add_func("/vrf/bounded", test_bounded_structures);
    g_test_add_func("/vrf/block-aimd", test_block_aimd);
    g_test_add_func("/vrf/replay", test_replay);
    return g_test_run();
}
