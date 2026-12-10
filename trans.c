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
 
 enum { LINE_INTS = 8, CACHE_SETS = 32 };
 
 /*
  * Process a full tile when four consecutive rows of B have distinct set
  * indices but rows four apart compete for the same set. The right half of
  * each of the first four input rows is temporarily placed in B's upper
  * four rows. Swap it into its final place as those rows are completed.
  */
 static void transpose_split_tile(int M, int N, int A[N][M], int B[M][N],
                                  int row, int col)
 {
     for (int i = row; i < row + 4; i++) {
         int a0 = A[i][col],     a1 = A[i][col + 1];
         int a2 = A[i][col + 2], a3 = A[i][col + 3];
         int a4 = A[i][col + 4], a5 = A[i][col + 5];
         int a6 = A[i][col + 6], a7 = A[i][col + 7];
 
         B[col][i] = a0;
         B[col + 1][i] = a1;
         B[col + 2][i] = a2;
         B[col + 3][i] = a3;
         B[col][i + 4] = a4;
         B[col + 1][i + 4] = a5;
         B[col + 2][i + 4] = a6;
         B[col + 3][i + 4] = a7;
     }
 
     for (int j = col; j < col + 4; j++) {
         int a0 = A[row + 4][j], a1 = A[row + 5][j];
         int a2 = A[row + 6][j], a3 = A[row + 7][j];
         int b0 = B[j][row + 4], b1 = B[j][row + 5];
         int b2 = B[j][row + 6], b3 = B[j][row + 7];
 
         B[j][row + 4] = a0;
         B[j][row + 5] = a1;
         B[j][row + 6] = a2;
         B[j][row + 7] = a3;
         B[j + 4][row] = b0;
         B[j + 4][row + 1] = b1;
         B[j + 4][row + 2] = b2;
         B[j + 4][row + 3] = b3;
     }
 
     for (int i = row + 4; i < row + LINE_INTS; i++) {
         int a0 = A[i][col + 4], a1 = A[i][col + 5];
         int a2 = A[i][col + 6], a3 = A[i][col + 7];
 
         B[col + 4][i] = a0;
         B[col + 5][i] = a1;
         B[col + 6][i] = a2;
         B[col + 7][i] = a3;
     }
 }
 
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
     if (M % LINE_INTS == 0 && N % LINE_INTS == 0) {
         int stride = N / LINE_INTS;
 
         for (int row = 0; row < N; row += LINE_INTS) {
             for (int col = 0; col < M; col += LINE_INTS) {
                 if (stride % (CACHE_SETS / 2) == CACHE_SETS / 4) {
                     transpose_split_tile(M, N, A, B, row, col);
                     continue;
                 }
 
                 /* Finish reading the line of A before writes can evict it. */
                 for (int i = row; i < row + LINE_INTS; i++) {
                     int a0 = A[i][col],     a1 = A[i][col + 1];
                     int a2 = A[i][col + 2], a3 = A[i][col + 3];
                     int a4 = A[i][col + 4], a5 = A[i][col + 5];
                     int a6 = A[i][col + 6], a7 = A[i][col + 7];
 
                     B[col][i] = a0;
                     B[col + 1][i] = a1;
                     B[col + 2][i] = a2;
                     B[col + 3][i] = a3;
                     B[col + 4][i] = a4;
                     B[col + 5][i] = a5;
                     B[col + 6][i] = a6;
                     B[col + 7][i] = a7;
                 }
             }
         }
         return;
     }
 
     /* With unaligned strides, limit each tile to four active rows of B. */
     const int tile_rows = 2 * LINE_INTS;
     const int tile_cols = LINE_INTS / 2;
     for (int row = 0; row < N; row += tile_rows) {
         int row_end = (row + tile_rows < N) ? row + tile_rows : N;
         for (int col = 0; col < M; col += tile_cols) {
             int col_end = (col + tile_cols < M) ? col + tile_cols : M;
             for (int i = row; i < row_end; i++)
                 for (int j = col; j < col_end; j++)
                     B[j][i] = A[i][j];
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
 
 