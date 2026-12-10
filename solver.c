/*
 * solver.c - Cache Lab Bonus: reverse-engineer an unknown cache.
 *
 * Only cache_load / cache_store / cache_flush / report are used.
 *
 * Key geometric facts used below.  For a block number B (= addr >> b) the
 * set is B mod 2^s.  So a stride of 1024 blocks always lands in set 0 for
 * every s in 1..9, which lets us build a "pile" of blocks that all contend
 * for the same single set, without knowing s.
 *
 *   b   : load block 0, then walk 1, 2, 4, ... ; the first offset that
 *         misses is 2^b, i.e. the block size.
 *   E   : fill set 0 with K blocks, then re-read the first.  It survives
 *         iff K <= E (LRU and FIFO both evict only on the (E+1)-th insert;
 *         RANDOM is handled by repeating the trial).
 *   s   : fill set 0 with exactly E blocks, insert a candidate block and
 *         read the pile back.  Any miss proves the candidate shares set 0.
 *         The smallest b-bit offset that does so is 2^s.
 *   wa  : flush, store to a missing block, then load it.  A hit means the
 *         store miss brought the block in (write-allocate).
 *   pol : fill set 0, touch the oldest block (a hit), then insert a fresh
 *         block.  LRU evicts the second oldest, so the touched block hits;
 *         FIFO evicts the oldest, so it misses.  RANDOM mixes the two.
 */
#include <stdio.h>
#include "solver.h"

#define STRIDE_BLOCKS 1024ull   /* multiple of 2^s for every s in 1..9 */
#define MAX_K 17
#define TRIALS_E 32
#define TRIALS_POLICY 256

static uint32_t at(unsigned long long blk, int b)
{
    return (uint32_t)(blk << b);
}

/* Fill set 0 with K distinct blocks (all multiples of STRIDE_BLOCKS). */
static void fill_set0(int K, int b)
{
    int n;
    for (n = 1; n <= K; n++)
        cache_load(at((unsigned long long)n * STRIDE_BLOCKS, b));
}

static int snap_E(int E)
{
    static const int allowed[] = {1, 2, 3, 4, 5, 6, 8, 12, 16};
    int i, best = 1;

    for (i = 0; i < (int)(sizeof(allowed) / sizeof(allowed[0])); i++)
        if (allowed[i] <= E)
            best = allowed[i];
    return best;
}

void solve(void)
{
    int b, s, E, wa, policy;
    int K, t, n, p, ok, miss;
    int lru_like = 0, fifo_like = 0;

    /* ---------- b: block size ---------- */
    cache_flush();
    cache_load(0);
    b = 0;
    while (b < 31 && cache_load(1u << b))
        b++;

    /* ---------- E: lines per set ---------- */
    E = 16;
    for (K = 1; K <= MAX_K; K++) {
        ok = 1;
        for (t = 0; t < TRIALS_E && ok; t++) {
            cache_flush();
            fill_set0(K, b);
            if (!cache_load(at(STRIDE_BLOCKS, b)))
                ok = 0;                 /* the first block is gone: K > E */
        }
        if (!ok) {
            E = K - 1;
            break;
        }
    }
    if (E < 1)
        E = 1;
    E = snap_E(E);

    /* ---------- s: set index bits ---------- */
    s = 9;
    for (p = 1; p <= 9; p++) {
        miss = 0;
        cache_flush();
        fill_set0(E, b);
        cache_load(at(1ull << p, b));    /* candidate block */
        for (n = 1; n <= E; n++) {
            if (!cache_load(at((unsigned long long)n * STRIDE_BLOCKS, b))) {
                miss = 1;                /* candidate stole a line from set 0 */
                break;
            }
        }
        if (miss) {
            s = p;
            break;
        }
    }

    /* ---------- write-allocate: two probes ---------- */
    cache_flush();
    cache_store(at(STRIDE_BLOCKS, b));           /* store miss */
    wa = cache_load(at(STRIDE_BLOCKS, b));       /* hit => block was fetched */

    /* ---------- policy ---------- */
    if (E <= 1) {
        policy = POLICY_LRU;                     /* not graded when E == 1 */
    } else {
        for (t = 0; t < TRIALS_POLICY; t++) {
            cache_flush();
            fill_set0(E, b);
            cache_load(at(STRIDE_BLOCKS, b));            /* touch the oldest */
            cache_load(at((unsigned long long)(E + 1) * STRIDE_BLOCKS, b));
            if (cache_load(at(STRIDE_BLOCKS, b)))
                lru_like++;
            else
                fifo_like++;
        }
        if (fifo_like == 0)
            policy = POLICY_LRU;
        else if (lru_like == 0)
            policy = POLICY_FIFO;
        else
            policy = POLICY_RANDOM;
    }

    printf("solver: b=%d s=%d E=%d policy=%d wa=%d (lru=%d fifo=%d)\n",
           b, s, E, policy, wa, lru_like, fifo_like);
    report(b, s, E, policy, wa);
}
