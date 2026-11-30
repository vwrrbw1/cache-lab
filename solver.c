/*
 * solver.c - Cache Lab Bonus: reverse-engineer a mystery cache.
 *
 *  1) b: load(0), then load(1<<b); first b whose load misses is the
 *     block-offset bit count (stub).
 *  2) write_allocate: store(X) then load(X): hit => store miss brought
 *     the block in.
 *  3) E: probe blocks all in one set using the largest possible stride
 *     1<<(b+9) (a multiple of any real set stride); the number that
 *     coexist (measured by reloading block 0) is E.
 *  4) s: load consecutive blocks (stride 1<<b); the first block that
 *     misses when re-read tells total capacity = 2^s * E; then
 *     s = log2(capacity / E).
 *  5) policy: fill a set, re-touch line 0, force an eviction, see which
 *     line vanished; repeat to beat RANDOM.
 */
#include "solver.h"

void solve(void)
{
    int b = 0, s, E = 1, policy = POLICY_LRU, wa = 1;
    int i, k;
    int capacity = 0;
    static const int allowed[] = { 1, 2, 3, 4, 5, 6, 8, 12, 16 };

    /* 1) block offset bits b */
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;

    /* 2) write allocate */
    cache_flush();
    cache_store(0x40000000u);
    wa = cache_load(0x40000000u);

    /* 3) E via same-set probing with max stride. To be robust against
       RANDOM replacement, try each capacity twice and require both to
       survive a full reload pass. */
    {
        uint32_t stride = 1u << (b + 9);
        int lo = 1, hi = 24;
        while (lo < hi) {
            int mid = (lo + hi + 1) / 2;
            int ok = 1, rep;
            for (rep = 0; rep < 2 && ok; rep++) {
                int survive = 0, kk;
                cache_flush();
                for (kk = 0; kk < mid; kk++)
                    cache_load((uint32_t)kk * stride);
                for (kk = 0; kk < mid; kk++)
                    if (cache_load((uint32_t)kk * stride))
                        survive++;
                if (survive < mid)
                    ok = 0;
            }
            if (ok)
                lo = mid;
            else
                hi = mid - 1;
        }
        E = lo;
    }

    /* 4) s via total capacity: consecutive blocks until one is evicted.
       capacity = 2^s * E. Use a high probe limit (caches can hold up to
       2^9 * 16 = 8192 blocks). */
    {
        uint32_t stride = 1u << b;
        int lo = 1, hi = 9000;
        while (lo < hi) {
            int mid = (lo + hi + 1) / 2;
            int survive = 0;
            cache_flush();
            for (k = 0; k < mid; k++)
                cache_load((uint32_t)k * stride);
            for (k = 0; k < mid; k++)
                if (cache_load((uint32_t)k * stride))
                    survive++;
            if (survive == mid)
                lo = mid;
            else
                hi = mid - 1;
        }
        capacity = lo;
        /* capacity may be off by one block due to a 1-block cold start;
           round to the nearest power-of-two multiple of E. */
        {
            int best = 1, besterr = 1 << 30;
            for (k = 1; k <= 9; k++) {
                int cap = (1 << k) * E;
                int err = cap - capacity;
                if (err < 0) err = -err;
                if (err < besterr) { besterr = err; best = k; }
            }
            s = best;
        }
        if (s < 1) s = 1;
        if (s > 9) s = 9;
    }

    /* clamp E */
    {
        int idx = 0, dist = 1 << 30;
        for (i = 0; i < 9; i++) {
            int d = allowed[i] - E;
            if (d < 0) d = -d;
            if (d < dist) { dist = d; idx = i; }
        }
        E = allowed[idx];
    }

    /* 5) replacement policy (not graded when E == 1) */
    if (E >= 2) {
        uint32_t base = 0x80000000u;
        uint32_t stride = 1u << (b + s);
        int hit_count[16];
        for (k = 0; k < 16; k++)
            hit_count[k] = 0;
        for (i = 0; i < 5; i++) {
            cache_flush();
            for (k = 0; k < E; k++)
                cache_load(base + (uint32_t)k * stride);
            cache_load(base);                       /* touch line 0 */
            cache_load(base + (uint32_t)E * stride);/* force eviction */
            for (k = 0; k < E; k++)
                if (cache_load(base + (uint32_t)k * stride))
                    hit_count[k]++;
        }
        if (hit_count[0] == 0)
            policy = POLICY_FIFO;
        else if (hit_count[1] == 0)
            policy = POLICY_LRU;
        else
            policy = POLICY_RANDOM;
    } else {
        policy = POLICY_LRU;
    }

    report(b, s, E, policy, wa);
}
