/*
 * solver.c - Infer cache geometry and policies through the cache API.
 * solve() is called once per mystery cache. See solver.h and README.md.
 */
 #include "solver.h"

 /* If all blocks fit, a second pass sees only hits under any policy. */
 static int blocks_fit(uint32_t stride, int count)
 {
     cache_flush();
     for (int i = 0; i < count; i++)
         cache_load((uint32_t)i * stride);
     for (int i = 0; i < count; i++)
         if (!cache_load((uint32_t)i * stride))
             return 0;
     return 1;
 }
 
 static int replacement_policy(uint32_t stride, int ways)
 {
     if (ways == 1)
         return POLICY_LRU;
 
     /*
      * With no hits, FIFO and LRU evict in the same order. Use a circular
      * queue to predict each victim and check it with a load. Each matching
      * probe is itself a miss and inserts that victim at the back.
      */
     uint32_t order[16];
     int oldest = 0;
 
     cache_flush();
     for (int i = 0; i < ways; i++) {
         order[i] = (uint32_t)i * stride;
         cache_load(order[i]);
     }
     for (int i = 0; i < 64; i++) {
         uint32_t fresh = (uint32_t)(ways + i) * stride;
         uint32_t victim = order[oldest];
 
         cache_load(fresh);
         order[oldest] = fresh;
         oldest = (oldest + 1) % ways;
         if (cache_load(victim))
             return POLICY_RANDOM;
         order[oldest] = victim;
         oldest = (oldest + 1) % ways;
     }
 
     /* A hit refreshes LRU order but leaves FIFO insertion order intact. */
     cache_flush();
     for (int i = 0; i < ways; i++)
         cache_load((uint32_t)i * stride);
     cache_load(0);
     cache_load((uint32_t)ways * stride);
     return cache_load(0) ? POLICY_LRU : POLICY_FIFO;
 }
 
 void solve(void)
 {
     const int max_set_bits = 9;
     const int max_ways = 16;
     int b = 0;
 
     /* Load block 0. The first power-of-two offset that misses is its size. */
     cache_flush();
     cache_load(0);
     while (b < 31 && cache_load(1u << b))
         b++;
 
     /* This stride keeps every probe in set zero throughout the API range. */
     uint32_t widest_stride = UINT32_C(1) << (b + max_set_bits);
     int ways = 1;
     while (ways < max_ways && blocks_fit(widest_stride, ways + 1))
         ways++;
 
     /*
      * A smaller stride spreads ways + 1 blocks over at least two sets.
      * The first stride that overfills a set is exactly one set period.
      */
     int s = 1;
     while (s < max_set_bits && blocks_fit(UINT32_C(1) << (b + s), ways + 1))
         s++;
 
     int policy = replacement_policy(UINT32_C(1) << (b + s), ways);
     cache_flush();
     cache_store(0);
     int write_allocate = cache_load(0);
     report(b, s, ways, policy, write_allocate);
 }
 