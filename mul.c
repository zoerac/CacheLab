#include <stdio.h>
#include "cachelab.h"

int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);

/*
 * mul_submit - C = A * B, A is N x M, B is M x N, C is N x N.
 *
 * Cache: 32 sets, direct mapped, 32-byte block (8 ints).
 * A and C rows walk 4 blocks per row at N = 32, so A[i][k] and C[i][k]
 * share the same set when the k-block equals the j-block: keep the
 * accumulator row in 8 registers instead of in memory.
 * B[k][j] is a short row segment of 8 ints = one line, and the same line
 * is reused by every one of the 32 rows of C, so it is the loop we hoist.
 * Only 12 int locals are needed (2 x 8 arrays); the limit is 16.
 */
char mul_submit_desc[] = "Multiply submission";
void mul_submit(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, kk, jj;
    int a[8];
    int c[8];

    for (kk = 0; kk < M; kk += 8) {
        for (jj = 0; jj < N; jj += 8) {
            for (i = 0; i < N; i++) {
                for (k = 0; k < 8; k++)
                    a[k] = A[i][kk + k];
                for (j = 0; j < 8; j++)
                    c[j] = (kk == 0) ? 0 : C[i][jj + j];
                for (k = 0; k < 8; k++)
                    for (j = 0; j < 8; j++)
                        c[j] += a[k] * B[kk + k][jj + j];
                for (j = 0; j < 8; j++)
                    C[i][jj + j] = c[j];
            }
        }
    }
}

/*
 * mul - A simple baseline multiply function, not optimized for the cache.
 */
char mul_desc[] = "Simple i-j-k multiply";
void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            tmp = 0;
            for (k = 0; k < M; k++)
                tmp += A[i][k] * B[k][j];
            C[i][j] = tmp;
        }
    }
}

/*
 * registerFunctions - This function registers your multiply functions
 *     with the driver. At runtime, the driver will evaluate each of
 *     the registered functions and summarize their performance.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerMulFunction(mul_submit, mul_submit_desc);

    /* Register any additional multiply functions */
    registerMulFunction(mul, mul_desc);
}

/*
 * is_mul - This helper function checks if C is the product of A and B.
 *     You can check the correctness of your multiply by calling
 *     it before returning from the multiply function.
 */
int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, num;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            num = 0;
            for (k = 0; k < M; k++)
                num += A[i][k] * B[k][j];
            if (num != C[i][j])
                return 0;
        }
    }
    return 1;
}
