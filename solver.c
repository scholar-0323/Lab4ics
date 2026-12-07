/*
 * solver.c - Cache Lab Bonus: infer the geometry and replacement policy.
 */
#include "solver.h"

void solve(void)
{
    int b = 0;
    int s = 1;
    int E = 1;
    int write_allocate;
    int policy = POLICY_LRU;
    int x, m, j, c;
    uint32_t stride;
    int all_hit;

    /* Find b from the first offset that crosses the initially loaded block. */
    cache_flush();
    cache_load(0);
    for (x = 0; x <= 7; x++) {
        if (!cache_load((uint32_t)1 << x)) {
            b = x;
            break;
        }
    }

    /*
     * Addresses spaced by 2^(b+9) share a set for every possible s <= 9.
     * The largest m blocks that all survive one pass is the associativity.
     */
    stride = (uint32_t)1 << (b + 9);
    for (m = 1; m <= 17; m++) {
        cache_flush();
        for (j = 0; j < m; j++)
            cache_load((uint32_t)j * stride);

        all_hit = 1;
        for (j = 0; j < m; j++) {
            if (!cache_load((uint32_t)j * stride))
                all_hit = 0;
        }
        if (!all_hit) {
            E = m - 1;
            break;
        }
    }

    /*
     * With spacing 2^(b+c), c < s spreads E+1 blocks over at least two
     * sets, so each set can hold its share.  For c >= s they conflict.
     */
    for (c = 1; c <= 9; c++) {
        stride = (uint32_t)1 << (b + c);
        cache_flush();
        for (j = 0; j <= E; j++)
            cache_load((uint32_t)j * stride);

        all_hit = 1;
        for (j = 0; j <= E; j++) {
            if (!cache_load((uint32_t)j * stride))
                all_hit = 0;
        }
        if (!all_hit) {
            s = c;
            break;
        }
    }

    /* A store followed by a load exposes store-miss allocation. */
    cache_flush();
    cache_store(0);
    write_allocate = cache_load(0);

    /*
     * After filling p0..p(E-1), hit p0 and insert pE.  LRU removes p1,
     * so probing p0 hits.  FIFO removes p0, so probing p0 misses.
     * RANDOM eventually produces both outcomes when the probe is repeated.
     */
    if (E > 1) {
        int hit_seen = 0;
        int miss_seen = 0;

        stride = (uint32_t)1 << (b + s);
        for (c = 0; c < 256; c++) {
            cache_flush();
            for (j = 0; j < E; j++)
                cache_load((uint32_t)j * stride);

            cache_load(0);
            cache_load((uint32_t)E * stride);
            x = cache_load(0);

            if (x)
                hit_seen = 1;
            else
                miss_seen = 1;
        }

        if (hit_seen && miss_seen)
            policy = POLICY_RANDOM;
        else if (hit_seen)
            policy = POLICY_LRU;
        else
            policy = POLICY_FIFO;
    }

    report(b, s, E, policy, write_allocate);
}
