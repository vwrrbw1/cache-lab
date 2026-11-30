/*
 * mul.c - Matrix multiply C = A * B
 *
 * Each multiply function must have a prototype of the form:
 * void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);
 *
 * A multiply function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);

/*
 * mul_submit - This is the solution multiply function that you will be
 *     graded on for Part C of the assignment. Do not change the
 *     description string "Multiply submission", as the driver searches
 *     for that string to identify the multiply function to be graded.
 *     C starts out holding garbage, so every element of C must be written.
 */
char mul_submit_desc[] = "Multiply submission";
void mul_submit(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, ii, jj;
    int a0, a1, a2, a3, a4, a5, a6, a7;

    /* 8x8 blocked multiply, i-k-j order with an A row segment buffered in
       registers. For each (ii, jj): load A[ii][kk..kk+7] into 8 registers
       once, then accumulate over kk using B[kk][jj]. C is garbage at the
       start, so the first k-block (k == 0) ASSIGNS C, later blocks add. */
    for (i = 0; i < N; i += 8) {
        for (j = 0; j < N; j += 8) {
            for (k = 0; k < M; k += 8) {
                for (ii = i; ii < i + 8 && ii < N; ii++) {
                    /* buffer A[ii][k..k+7] */
                    a0 = A[ii][k];   a1 = A[ii][k+1]; a2 = A[ii][k+2]; a3 = A[ii][k+3];
                    a4 = A[ii][k+4]; a5 = A[ii][k+5]; a6 = A[ii][k+6]; a7 = A[ii][k+7];
                    for (jj = j; jj < j + 8 && jj < N; jj++) {
                        if (k == 0) {
                            C[ii][jj] = a0*B[k][jj] + a1*B[k+1][jj] + a2*B[k+2][jj]
                                      + a3*B[k+3][jj] + a4*B[k+4][jj] + a5*B[k+5][jj]
                                      + a6*B[k+6][jj] + a7*B[k+7][jj];
                        } else {
                            C[ii][jj] += a0*B[k][jj] + a1*B[k+1][jj] + a2*B[k+2][jj]
                                       + a3*B[k+3][jj] + a4*B[k+4][jj] + a5*B[k+5][jj]
                                       + a6*B[k+6][jj] + a7*B[k+7][jj];
                        }
                    }
                }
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
 *     with the driver. At runtime, the driver will evaluate each of the
 *     registered functions and summarize their performance. This is a
 *     handy way to experiment with different multiply strategies.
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
 *     You can check the correctness of your multiply by calling it
 *     before returning from the multiply function.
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
