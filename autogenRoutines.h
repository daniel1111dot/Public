/*
 * Header file for autogenRoutines.c
 * Declares functions for reading data and auto-generating test data
 */

#ifndef AUTOGEN_ROUTINES_H
#define AUTOGEN_ROUTINES_H

#include <stdio.h>

/*
 * Read number of data points from file
 * Parameters:
 *   filePtr: FILE pointer to input data file
 * Returns:
 *   Total number of data points
 */
int get_num_data_points(FILE *filePtr);

/*
 * Read/generate vector and matrix data
 * Parameters:
 *   filePtr: FILE pointer (used by sequential version)
 *   totalNum: Number of data points (size of vector and matrix)
 *   vector: Output vector array of size totalNum
 *   matrix: Output matrix array of size totalNum*totalNum (stored as 1D)
 * Returns:
 *   Number of data points processed
 */
int read_data(FILE *filePtr, int totalNum, double *vector, double *matrix);

#endif /* AUTOGEN_ROUTINES_H */
