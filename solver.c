/*
 * solver.c - Starter for Cache Lab Bonus.
 * solve() is called once per mystery cache. See solver.h and README.md.
 */
#include "solver.h"

/*
 * Return 1 if loading count blocks spaced by stride keeps all of them in cache,
 * or 0 if at least one block is evicted (deterministic for LRU/FIFO/RANDOM).
 */
static int all_fit(uint32_t stride, int count)
{
    cache_flush();
    for (int i = 0; i < count; i++)
        cache_load((uint32_t)i * stride);
    for (int i = 0; i < count - 1; i++) {
        if (!cache_load((uint32_t)i * stride))
            return 0;
    }
    return 1;
}

void solve(void)
{
    int b = 0, s, E, write_allocate, policy = POLICY_LRU;

    /* 1. Find b: load block 0 and find the first power-of-two offset that misses. */
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;

    /* 2. Find write_allocate: a store miss brings the block in iff write_allocate == 1. */
    cache_flush();
    cache_store(0);
    write_allocate = cache_load(0);

    /*
     * 3. Find E: since s <= 9, stride = 2^(b + 9) maps every multiple to set 0.
     * Incrementally load blocks into set 0; the first count that evicts an earlier
     * block determines E deterministically under LRU, FIFO, and RANDOM.
     */
    uint32_t set0_stride = 1u << (b + 9);
    cache_flush();
    E = 1;
    for (int m = 0; m <= 32; m++) {
        cache_load((uint32_t)m * set0_stride);
        int evicted = 0;
        for (int i = 0; i < m; i++) {
            if (!cache_load((uint32_t)i * set0_stride)) {
                evicted = 1;
                break;
            }
        }
        if (evicted) {
            E = m;
            break;
        }
    }

    /*
     * 4. Find s in [1, 9] via binary search:
     * With stride = 2^(b + mid), E + 1 blocks all map to set 0 (and thus fail to fit)
     * iff mid >= s; when mid < s they spread across >= 2 sets so <= ceil((E+1)/2) <= E
     * map to any single set and all E + 1 blocks fit.
     */
    int lo = 1, hi = 9;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        if (all_fit(1u << (b + mid), E + 1))
            lo = mid + 1;
        else
            hi = mid;
    }
    s = lo;

    /*
     * 5. Find replacement policy when E > 1.
     * Avoid flushing between trials so a PRNG reset on flush cannot fool us;
     * use fresh tags in set 0 on every trial.
     */
    if (E > 1) {
        uint32_t stride = 1u << (b + s);
        int always_lru = 1, always_fifo = 1;
        uint32_t tag = 0;
        cache_flush();
        for (int trial = 0; trial < 32 && (always_lru || always_fifo); trial++) {
            uint32_t base = tag;
            for (int i = 0; i < E; i++)
                cache_load((base + (uint32_t)i) * stride);
            if (!cache_load(base * stride)) {
                always_lru = 0;
                always_fifo = 0;
                break;
            }
            cache_load((base + (uint32_t)E) * stride);
            if (cache_load(base * stride)) {
                always_fifo = 0;
                if (cache_load((base + 1u) * stride))
                    always_lru = 0;
            } else {
                always_lru = 0;
            }
            tag += (uint32_t)(E + 1);
        }
        if (always_lru && !always_fifo)
            policy = POLICY_LRU;
        else if (always_fifo && !always_lru)
            policy = POLICY_FIFO;
        else
            policy = POLICY_RANDOM;
    }

    report(b, s, E, policy, write_allocate);
}
