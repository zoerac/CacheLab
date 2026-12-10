/*
 * trans.c - Matrix transpose B = A^T
 *
 * Each transpose function must have a prototype of the form:
 * void trans(int M, int N, int A[N][M], int B[M][N]);
 *
 * A transpose function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_transpose(int M, int N, int A[N][M], int B[M][N]);

/*
 * transpose_submit - solution for Part B.
 *
 * Cache: s=5, E=1, b=5  ->  32 sets, direct mapped, 32-byte block (8 ints).
 * One 8-int row segment is exactly one cache line.
 *
 * Set of an element: ((i * row_ints + j) / 8) % 32
 *   32x32: rows 8 apart share a set -> an 8x8 tile fits in 8 of the 32 sets
 *   64x64: rows 4 apart share a set -> an 8x8 tile fits in only 4 sets
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, k, l;
    int v0, v1, v2, v3, v4, v5, v6, v7;

    if (M == 32 && N == 32) {
        /*
         * 8x8 tiles. Read one A row segment into registers (1 miss) and
         * scatter it down the 8 rows of a B tile. An 8x8 tile needs 8 A
         * lines and 8 B lines, and the set allows 8 of each, so it fits.
         */
        for (i = 0; i < N; i += 8) {
            for (j = 0; j < M; j += 8) {
                for (k = 0; k < 8; k++) {
                    v0 = A[i + k][j + 0];
                    v1 = A[i + k][j + 1];
                    v2 = A[i + k][j + 2];
                    v3 = A[i + k][j + 3];
                    v4 = A[i + k][j + 4];
                    v5 = A[i + k][j + 5];
                    v6 = A[i + k][j + 6];
                    v7 = A[i + k][j + 7];
                    B[j + 0][i + k] = v0;
                    B[j + 1][i + k] = v1;
                    B[j + 2][i + k] = v2;
                    B[j + 3][i + k] = v3;
                    B[j + 4][i + k] = v4;
                    B[j + 5][i + k] = v5;
                    B[j + 6][i + k] = v6;
                    B[j + 7][i + k] = v7;
                }
            }
        }
        return;
    }

    if (M == 64 && N == 64) {
        /*
         * An 8x8 tile needs 8 A lines + 8 B lines, but rows 4 apart share a
         * set, so at most 4 A lines and 4 B lines can be resident. Work on
         * the tile in three phases, never holding more than 4 lines a side.
         *
         * Phase 1 (k = rows of A):
         *   read A[i+k][j..j+7]   -- one line holds all 8 of them
         *   B[j+0..j+3][i+k]      top-left quadrant, final position
         *   B[j+0..j+3][i+k+4]    top-right values, PARKED here
         *   Both land in the same 4 lines (columns i..i+7 are one block),
         *   so parking costs nothing.
         *
         * Phase 2 (k = rows of B):
         *   The parked row B[j+k][i+4..i+7] holds A[i+0..i+3][j+k+4] --
         *   a COLUMN of A. Its real home is B[j+k+4][i+0..i+3], one line.
         *   Pull it into registers (1 line), refill that slot with the
         *   bottom-left of A (same line, already resident), then write it
         *   home (1 new line). B rows k and k+4 share a set, so writing row
         *   k+4 evicts exactly row k, which we just finished with.
         *
         * Phase 3: bottom-right. A rows i+4..i+7 and B rows j+4..j+7 are
         *   both already resident from phase 2 -> zero new misses.
         */
        for (i = 0; i < N; i += 8) {
            for (j = 0; j < M; j += 8) {
                for (k = 0; k < 4; k++) {
                    v0 = A[i + k][j + 0];
                    v1 = A[i + k][j + 1];
                    v2 = A[i + k][j + 2];
                    v3 = A[i + k][j + 3];
                    v4 = A[i + k][j + 4];
                    v5 = A[i + k][j + 5];
                    v6 = A[i + k][j + 6];
                    v7 = A[i + k][j + 7];
                    B[j + 0][i + k] = v0;
                    B[j + 1][i + k] = v1;
                    B[j + 2][i + k] = v2;
                    B[j + 3][i + k] = v3;
                    B[j + 0][i + k + 4] = v4;
                    B[j + 1][i + k + 4] = v5;
                    B[j + 2][i + k + 4] = v6;
                    B[j + 3][i + k + 4] = v7;
                }
                for (k = 0; k < 4; k++) {
                    v4 = B[j + k][i + 4];
                    v5 = B[j + k][i + 5];
                    v6 = B[j + k][i + 6];
                    v7 = B[j + k][i + 7];
                    v0 = A[i + 4][j + k];
                    v1 = A[i + 5][j + k];
                    v2 = A[i + 6][j + k];
                    v3 = A[i + 7][j + k];
                    B[j + k][i + 4] = v0;
                    B[j + k][i + 5] = v1;
                    B[j + k][i + 6] = v2;
                    B[j + k][i + 7] = v3;
                    B[j + k + 4][i + 0] = v4;
                    B[j + k + 4][i + 1] = v5;
                    B[j + k + 4][i + 2] = v6;
                    B[j + k + 4][i + 3] = v7;
                }
                for (k = 0; k < 4; k++) {
                    v0 = A[i + 4 + k][j + 4];
                    v1 = A[i + 4 + k][j + 5];
                    v2 = A[i + 4 + k][j + 6];
                    v3 = A[i + 4 + k][j + 7];
                    B[j + 4][i + 4 + k] = v0;
                    B[j + 5][i + 4 + k] = v1;
                    B[j + 6][i + 4 + k] = v2;
                    B[j + 7][i + 4 + k] = v3;
                }
            }
        }
        return;
    }

    /*
     * 61x67: the row length is not a multiple of 8, so rows slide against
     * the sets and conflicts are rare. 16x16 tiles with bounds checks are
     * enough. Note M and N differ: i walks the rows (N), j the columns (M).
     */
    for (i = 0; i < N; i += 16) {
        for (j = 0; j < M; j += 16) {
            for (k = i; k < i + 16 && k < N; k++) {
                for (l = j; l < j + 16 && l < M; l++)
                    B[l][k] = A[k][l];
            }
        }
    }
}

/*
 * trans - A simple baseline transpose function, not optimized for the cache.
 */
char trans_desc[] = "Simple row-wise scan transpose";
void trans(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; j++) {
            tmp = A[i][j];
            B[j][i] = tmp;
        }
    }

}

/*
 * registerFunctions - This function registers your transpose
 *     functions with the driver.  At runtime, the driver will
 *     evaluate each of the registered functions and summarize their
 *     performance. This is a handy way to experiment with different
 *     transpose strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerTransFunction(transpose_submit, transpose_submit_desc);

    /* Register any additional transpose functions */
    registerTransFunction(trans, trans_desc);

}

/*
 * is_transpose - This helper function checks if B is the transpose of
 *     A. You can check the correctness of your transpose by calling
 *     it before returning from the transpose function.
 */
int is_transpose(int M, int N, int A[N][M], int B[M][N])
{
    int i, j;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; ++j) {
            if (A[i][j] != B[j][i]) {
                return 0;
            }
        }
    }
    return 1;
}
