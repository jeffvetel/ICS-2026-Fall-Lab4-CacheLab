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
 * transpose_submit - This is the solution transpose function that you
 *     will be graded on for Part B of the assignment. Do not change
 *     the description string "Transpose submission", as the driver
 *     searches for that string to identify the transpose function to
 *     be graded.
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    int ii, jj, k;
    int v0, v1, v2, v3, v4, v5, v6, v7;

    if (M == 32 && N == 32) {
        for (ii = 0; ii < 32; ii += 8) {
            for (jj = 0; jj < 32; jj += 8) {
                for (k = ii; k < ii + 8; k++) {
                    v0 = A[k][jj];
                    v1 = A[k][jj + 1];
                    v2 = A[k][jj + 2];
                    v3 = A[k][jj + 3];
                    v4 = A[k][jj + 4];
                    v5 = A[k][jj + 5];
                    v6 = A[k][jj + 6];
                    v7 = A[k][jj + 7];

                    B[jj][k] = v0;
                    B[jj + 1][k] = v1;
                    B[jj + 2][k] = v2;
                    B[jj + 3][k] = v3;
                    B[jj + 4][k] = v4;
                    B[jj + 5][k] = v5;
                    B[jj + 6][k] = v6;
                    B[jj + 7][k] = v7;
                }
            }
        }
    } else if (M == 64 && N == 64) {
        for (ii = 0; ii < 64; ii += 8) {
            for (jj = 0; jj < 64; jj += 8) {
                /* Step 1: Transpose top-left 4x4 directly and stash top-right 4x4 in B's top-right */
                for (k = 0; k < 4; k++) {
                    v0 = A[ii + k][jj];
                    v1 = A[ii + k][jj + 1];
                    v2 = A[ii + k][jj + 2];
                    v3 = A[ii + k][jj + 3];
                    v4 = A[ii + k][jj + 4];
                    v5 = A[ii + k][jj + 5];
                    v6 = A[ii + k][jj + 6];
                    v7 = A[ii + k][jj + 7];

                    B[jj][ii + k] = v0;
                    B[jj + 1][ii + k] = v1;
                    B[jj + 2][ii + k] = v2;
                    B[jj + 3][ii + k] = v3;
                    B[jj][ii + 4 + k] = v4;
                    B[jj + 1][ii + 4 + k] = v5;
                    B[jj + 2][ii + 4 + k] = v6;
                    B[jj + 3][ii + 4 + k] = v7;
                }
                /* Step 2: Move bottom-left of A into B's top-right and stashed rows into B's bottom-left */
                for (k = 0; k < 4; k++) {
                    v0 = A[ii + 4][jj + k];
                    v1 = A[ii + 5][jj + k];
                    v2 = A[ii + 6][jj + k];
                    v3 = A[ii + 7][jj + k];

                    v4 = B[jj + k][ii + 4];
                    v5 = B[jj + k][ii + 5];
                    v6 = B[jj + k][ii + 6];
                    v7 = B[jj + k][ii + 7];

                    B[jj + k][ii + 4] = v0;
                    B[jj + k][ii + 5] = v1;
                    B[jj + k][ii + 6] = v2;
                    B[jj + k][ii + 7] = v3;

                    B[jj + 4 + k][ii] = v4;
                    B[jj + 4 + k][ii + 1] = v5;
                    B[jj + 4 + k][ii + 2] = v6;
                    B[jj + 4 + k][ii + 3] = v7;
                }
                /* Step 3: Transpose bottom-right 4x4 (lines already hot for off-diagonal blocks) */
                for (k = 4; k < 8; k++) {
                    v0 = A[ii + k][jj + 4];
                    v1 = A[ii + k][jj + 5];
                    v2 = A[ii + k][jj + 6];
                    v3 = A[ii + k][jj + 7];

                    B[jj + 4][ii + k] = v0;
                    B[jj + 5][ii + k] = v1;
                    B[jj + 6][ii + k] = v2;
                    B[jj + 7][ii + k] = v3;
                }
            }
        }
    } else {
        /* General blocked transpose (works cleanly for 61x67 and arbitrary M x N) */
        for (ii = 0; ii < N; ii += 23) {
            for (jj = 0; jj < M; jj += 23) {
                for (k = ii; k < ii + 23 && k < N; k++) {
                    for (v0 = jj; v0 < jj + 23 && v0 < M; v0++) {
                        B[v0][k] = A[k][v0];
                    }
                }
            }
        }
    }
}

/*
 * You can define additional transpose functions below. We've defined
 * a simple one below to help you get started.
 */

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

