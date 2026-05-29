/*
 * Distributed-Memory MPI Matrix-Vector Multiplication Driver
 * 
 * Purpose: Translates sequential matrix-vector logic into distributed-memory
 *          C program using Message Passing Interface (MPI) standard.
 *          Dynamically links with autogenRoutines.c for data generation.
 *
 * Key Features:
 *   - Rank 0 handles file operations and data initialization
 *   - Uniform data partitioning across worker ranks via MPI_Scatter
 *   - Collective communications for global reductions (MPI_Reduce)
 *   - Preserves numerical precision with double-precision floats
 *   - No optimization flags for numerical consistency
 *
 * (c) 2026
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <mpi.h>
#include "autogenRoutines.h"

/* Configuration */
#define NUM_DATA_POINTS 25000
#define INPUT_FILE "data.txt"

/*
 * Broadcast global data from rank 0 to all ranks
 * Distributes vector to all ranks, matrix rows to designated ranks
 */
void broadcast_global_data(int n, double *global_vector, 
                          double *matrix, double **local_matrix,
                          int rank, int num_procs)
{
    /* Broadcast vector to all processes */
    MPI_Bcast(global_vector, n, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    
    if (rank != 0) {
        *local_matrix = (double *)malloc(sizeof(double));
    }
    MPI_Bcast(matrix, n * n, MPI_DOUBLE, 0, MPI_COMM_WORLD);
}

/*
 * Scatter rows of matrix to worker processes
 * Each process receives its share of rows to work with
 */
void scatter_matrix_rows(int n, double *global_matrix, 
                         double **local_matrix_rows, 
                         int *local_rows, int rank, int num_procs)
{
    int base_rows = n / num_procs;
    int remainder = n % num_procs;
    
    /* Calculate local_rows for each process */
    *local_rows = base_rows + (rank < remainder ? 1 : 0);
    
    /* Allocate local matrix storage */
    *local_matrix_rows = (double *)malloc((*local_rows) * n * sizeof(double));
    
    if (*local_matrix_rows == NULL) {
        fprintf(stderr, "Rank %d: Memory allocation failed\n", rank);
        MPI_Finalize();
        exit(EXIT_FAILURE);
    }
    
    /* Use MPI_Scatterv for non-uniform distribution */
    int *sendcounts = (int *)malloc(num_procs * sizeof(int));
    int *displs = (int *)malloc(num_procs * sizeof(int));
    
    int offset = 0;
    for (int i = 0; i < num_procs; i++) {
        int rows_for_rank = base_rows + (i < remainder ? 1 : 0);
        sendcounts[i] = rows_for_rank * n;
        displs[i] = offset;
        offset += rows_for_rank * n;
    }
    
    MPI_Scatterv(global_matrix, sendcounts, displs, MPI_DOUBLE,
                 *local_matrix_rows, (*local_rows) * n, MPI_DOUBLE,
                 0, MPI_COMM_WORLD);
    
    free(sendcounts);
    free(displs);
}

/*
 * Compute local matrix-vector product
 * result[i] = sum of (local_matrix[i][j] * vector[j]) for all j
 */
void compute_local_matvec(int local_rows, int n, 
                          double *local_matrix, double *vector,
                          double *local_result)
{
    for (int i = 0; i < local_rows; i++) {
        local_result[i] = 0.0;
        for (int j = 0; j < n; j++) {
            local_result[i] += local_matrix[i * n + j] * vector[j];
        }
    }
}

/*
 * Gather distributed results back to rank 0 using MPI_Gatherv
 */
void gather_results(int n, double *local_result, int local_rows,
                    double *global_result, int rank, int num_procs)
{
    int *recvcounts = (int *)malloc(num_procs * sizeof(int));
    int *displs = (int *)malloc(num_procs * sizeof(int));
    
    int base_rows = n / num_procs;
    int remainder = n % num_procs;
    int offset = 0;
    
    for (int i = 0; i < num_procs; i++) {
        int rows_for_rank = base_rows + (i < remainder ? 1 : 0);
        recvcounts[i] = rows_for_rank;
        displs[i] = offset;
        offset += rows_for_rank;
    }
    
    MPI_Gatherv(local_result, local_rows, MPI_DOUBLE,
                global_result, recvcounts, displs, MPI_DOUBLE,
                0, MPI_COMM_WORLD);
    
    free(recvcounts);
    free(displs);
}

/*
 * Compute global reduction (sum of all elements in result vector)
 */
double compute_global_reduction(double *local_result, int local_rows)
{
    double local_sum = 0.0;
    for (int i = 0; i < local_rows; i++) {
        local_sum += local_result[i];
    }
    
    double global_sum = 0.0;
    MPI_Reduce(&local_sum, &global_sum, 1, MPI_DOUBLE, 
               MPI_SUM, 0, MPI_COMM_WORLD);
    
    return global_sum;
}

/*
 * Main driver function
 */
int main(int argc, char *argv[])
{
    int rank, num_procs;
    int n = NUM_DATA_POINTS;
    
    /* Initialize MPI environment */
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &num_procs);
    
    /* Rank 0: Initialize data */
    double *global_vector = NULL;
    double *global_matrix = NULL;
    
    if (rank == 0) {
        printf("=== MPI Matrix-Vector Multiplication Driver ===\n");
        printf("Number of processes: %d\n", num_procs);
        printf("Number of data points: %d\n", n);
        printf("Matrix size: %d x %d\n\n", n, n);
        
        /* Allocate global data structures on rank 0 */
        global_vector = (double *)malloc(n * sizeof(double));
        global_matrix = (double *)malloc(n * n * sizeof(double));
        
        if (!global_vector || !global_matrix) {
            fprintf(stderr, "Memory allocation failed on rank 0\n");
            MPI_Finalize();
            exit(EXIT_FAILURE);
        }
        
        /* Initialize RNG seed for reproducible results */
        srand(42);
        
        /* Generate data using autogenRoutines */
        printf("Generating data with autogenRoutines...\n");
        FILE *dummy_file = fopen(INPUT_FILE, "w");
        if (dummy_file) {
            fprintf(dummy_file, "%d\n", n);
            fclose(dummy_file);
        }
        
        FILE *filePtr = fopen(INPUT_FILE, "r");
        if (filePtr == NULL) {
            fprintf(stderr, "Error: Cannot open file %s\n", INPUT_FILE);
            MPI_Finalize();
            exit(EXIT_FAILURE);
        }
        
        int data_points_read = read_data(filePtr, n, global_vector, global_matrix);
        fclose(filePtr);
        
        if (data_points_read != n) {
            fprintf(stderr, "Warning: Expected %d points, got %d\n", n, data_points_read);
        }
        printf("Data generation complete.\n\n");
        
        /* Display first few elements for verification */
        printf("First 5 vector elements:\n");
        for (int i = 0; i < 5; i++) {
            printf("  v[%d] = %.6e\n", i, global_vector[i]);
        }
        printf("Matrix diagonal (first 5 elements):\n");
        for (int i = 0; i < 5; i++) {
            int pos = i + i * n;
            printf("  m[%d][%d] = %.6e\n", i, i, global_matrix[pos]);
        }
        printf("\n");
    }
    
    /* Broadcast vector to all processes */
    if (rank != 0) {
        global_vector = (double *)malloc(n * sizeof(double));
    }
    MPI_Bcast(global_vector, n, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    
    /* Scatter matrix rows across processes */
    double *local_matrix_rows = NULL;
    int local_rows = 0;
    
    if (rank == 0) {
        global_matrix = (double *)realloc(global_matrix, n * n * sizeof(double));
    } else {
        global_matrix = (double *)malloc(n * n * sizeof(double));
    }
    
    if (rank == 0) {
        /* Matrix already allocated, no action needed */
    } else {
        /* Non-rank-0 processes need full matrix for scatterv */
        global_matrix = (double *)malloc(n * n * sizeof(double));
    }
    
    MPI_Bcast(global_matrix, n * n, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    
    /* Scatter rows to processes */
    scatter_matrix_rows(n, global_matrix, &local_matrix_rows, &local_rows, 
                        rank, num_procs);
    
    if (rank == 0) {
        printf("Data partitioning:\n");
        int base_rows = n / num_procs;
        int remainder = n % num_procs;
        for (int i = 0; i < num_procs; i++) {
            int rows_for_rank = base_rows + (i < remainder ? 1 : 0);
            printf("  Rank %d: %d rows\n", i, rows_for_rank);
        }
        printf("\n");
    }
    
    /* Synchronization barrier */
    MPI_Barrier(MPI_COMM_WORLD);
    
    if (rank == 0) {
        printf("Computing distributed matrix-vector product...\n");
    }
    
    /* Compute local matrix-vector product */
    double *local_result = (double *)malloc(local_rows * sizeof(double));
    compute_local_matvec(local_rows, n, local_matrix_rows, global_vector, 
                         local_result);
    
    if (rank == 0) {
        printf("Local computations complete.\n\n");
    }
    
    /* Gather results back to rank 0 */
    double *global_result = NULL;
    if (rank == 0) {
        global_result = (double *)malloc(n * sizeof(double));
    }
    gather_results(n, local_result, local_rows, global_result, rank, num_procs);
    
    /* Compute global reduction: sum all elements */
    double global_sum = compute_global_reduction(local_result, local_rows);
    
    /* Rank 0: Output results */
    if (rank == 0) {
        printf("=== RESULTS ===\n");
        printf("Global reduction (sum of all result elements): %.10e\n\n", global_sum);
        
        printf("Result vector (first 10 elements):\n");
        for (int i = 0; i < 10 && i < n; i++) {
            printf("  result[%d] = %.10e\n", i, global_result[i]);
        }
        
        printf("\nResult vector (last 10 elements):\n");
        for (int i = n - 10; i < n; i++) {
            printf("  result[%d] = %.10e\n", i, global_result[i]);
        }
        
        /* Compute norm of result vector */
        double result_norm = 0.0;
        for (int i = 0; i < n; i++) {
            result_norm += global_result[i] * global_result[i];
        }
        result_norm = sqrt(result_norm);
        printf("\nEuclidean norm of result vector: %.10e\n", result_norm);
        printf("\n=== Execution Complete ===\n");
    }
    
    /* Cleanup */
    free(global_vector);
    free(global_matrix);
    free(local_matrix_rows);
    free(local_result);
    if (rank == 0) {
        free(global_result);
    }
    
    /* Finalize MPI */
    MPI_Finalize();
    
    return EXIT_SUCCESS;
}
