# MPI Collective Communications Reference

This document explains the MPI collective communication patterns used in the distributed matrix-vector multiplication driver.

## Overview of Collectives Used

### 1. MPI_Bcast (Broadcast)

**Purpose**: Send data from one process to all processes in a communicator

**Signature**:
```c
int MPI_Bcast(void *buffer, int count, MPI_Datatype datatype,
              int root, MPI_Comm comm)
```

**Usage in Program**:
```c
// Send vector from rank 0 to all ranks
MPI_Bcast(global_vector, n, MPI_DOUBLE, 0, MPI_COMM_WORLD);

// Send complete matrix from rank 0 to all ranks
MPI_Bcast(global_matrix, n * n, MPI_DOUBLE, 0, MPI_COMM_WORLD);
```

**Timing**: 
- Root process (rank 0): Sends n doubles
- All other processes: Receive n doubles
- **Communication pattern**: Tree-based (fan-out)
- **Complexity**: O(log P) where P = number of processes

**Data Flow**:
```
Rank 0 [vector: 25000 doubles]
   |
   +---> Rank 1 [vector]
   |
   +---> Rank 2 [vector]
   |
   +---> Rank 3 [vector]
```

---

### 2. MPI_Scatterv (Scatter with Variable Counts)

**Purpose**: Distribute different amounts of data from one process to all processes

**Signature**:
```c
int MPI_Scatterv(const void *sendbuf, const int sendcounts[],
                 const int displs[], MPI_Datatype sendtype,
                 void *recvbuf, int recvcount, MPI_Datatype recvtype,
                 int root, MPI_Comm comm)
```

**Usage in Program**:
```c
int *sendcounts = (int *)malloc(num_procs * sizeof(int));
int *displs = (int *)malloc(num_procs * sizeof(int));

// Calculate how many elements each process receives
for (int i = 0; i < num_procs; i++) {
    int rows_for_rank = base_rows + (i < remainder ? 1 : 0);
    sendcounts[i] = rows_for_rank * n;  // number of doubles per rank
    displs[i] = offset;                  // starting position in send buffer
    offset += rows_for_rank * n;
}

MPI_Scatterv(global_matrix, sendcounts, displs, MPI_DOUBLE,
             local_matrix_rows, local_rows * n, MPI_DOUBLE,
             0, MPI_COMM_WORLD);
```

**Example with 25,000 rows, 4 processes**:
```
Send side (Rank 0):
  sendcounts[] = [6250*25000, 6250*25000, 6250*25000, 6250*25000]
  displs[]     = [0, 156250000, 312500000, 468750000]

Recv side:
  Rank 0: Receives 156,250,000 doubles (6,250 rows × 25,000 columns)
  Rank 1: Receives 156,250,000 doubles (6,250 rows × 25,000 columns)
  Rank 2: Receives 156,250,000 doubles (6,250 rows × 25,000 columns)
  Rank 3: Receives 156,250,000 doubles (6,250 rows × 25,000 columns)
```

**Why MPI_Scatterv over MPI_Scatter**:
- Uniform distribution may leave remainder rows unallocated
- MPI_Scatterv handles non-uniform distribution elegantly
- Example: 25,001 rows ÷ 4 = 6,250 + 1 remainder
  - Rank 0: 6,251 rows
  - Rank 1-3: 6,250 rows each

**Communication Pattern**:
```
Rank 0 [Global Matrix]
   |
   +---> Rank 1 [Rows 6250-12499]
   |
   +---> Rank 2 [Rows 12500-18749]
   |
   +---> Rank 3 [Rows 18750-24999]
```

---

### 3. MPI_Gatherv (Gather with Variable Counts)

**Purpose**: Collect variable amounts of data from all processes to one process

**Signature**:
```c
int MPI_Gatherv(const void *sendbuf, int sendcount, MPI_Datatype sendtype,
                void *recvbuf, const int recvcounts[], const int displs[],
                MPI_Datatype recvtype, int root, MPI_Comm comm)
```

**Usage in Program**:
```c
int *recvcounts = (int *)malloc(num_procs * sizeof(int));
int *displs = (int *)malloc(num_procs * sizeof(int));

// Calculate how many elements each process is sending
int base_rows = n / num_procs;
int remainder = n % num_procs;
int offset = 0;

for (int i = 0; i < num_procs; i++) {
    int rows_for_rank = base_rows + (i < remainder ? 1 : 0);
    recvcounts[i] = rows_for_rank;      // number of results per rank
    displs[i] = offset;                  // placement in receive buffer
    offset += rows_for_rank;
}

MPI_Gatherv(local_result, local_rows, MPI_DOUBLE,
            global_result, recvcounts, displs, MPI_DOUBLE,
            0, MPI_COMM_WORLD);
```

**Data Flow**:
```
Rank 0 [6250 results]
   |
Rank 1 [6250 results]  ----+
   |                       |
Rank 2 [6250 results]  ----+---> Rank 0 [Complete result vector]
   |                       |
Rank 3 [6250 results]  ----+
```

**Inverse of Scatterv**: Complements the distribution performed by MPI_Scatterv

---

### 4. MPI_Reduce (Global Reduction)

**Purpose**: Combine data from all processes using a reduction operation and store on root

**Signature**:
```c
int MPI_Reduce(const void *sendbuf, void *recvbuf, int count,
               MPI_Datatype datatype, MPI_Op op, int root,
               MPI_Comm comm)
```

**Usage in Program**:
```c
double local_sum = 0.0;
// Calculate sum of local results
for (int i = 0; i < local_rows; i++) {
    local_sum += local_result[i];
}

// Combine all local sums into global_sum on rank 0
double global_sum = 0.0;
MPI_Reduce(&local_sum, &global_sum, 1, MPI_DOUBLE, 
           MPI_SUM, 0, MPI_COMM_WORLD);
```

**Reduction Operation**: MPI_SUM
- Combines all local values using addition
- All processes send one value
- Result collected on rank 0

**Data Flow**:
```
Rank 0 [sum: x₀] \
Rank 1 [sum: x₁]  \
Rank 2 [sum: x₂]  +---> MPI_SUM ---> Rank 0 [global_sum = x₀+x₁+x₂+x₃]
Rank 3 [sum: x₃]  /
```

**Common MPI Operations**:
- `MPI_SUM`: Addition
- `MPI_PROD`: Multiplication
- `MPI_MAX`: Maximum value
- `MPI_MIN`: Minimum value
- `MPI_MAXLOC`: Maximum + location
- `MPI_MINLOC`: Minimum + location

---

### 5. MPI_Barrier (Synchronization)

**Purpose**: Block all processes until all processes reach this point

**Signature**:
```c
int MPI_Barrier(MPI_Comm comm)
```

**Usage in Program**:
```c
// All processes wait here before starting computation
MPI_Barrier(MPI_COMM_WORLD);
```

**Purpose in Code**:
- Ensures all data distribution is complete before computation begins
- Prevents faster processes from starting before slower processes finish data receipt
- Improves load balancing for timing measurements

**Barrier Behavior**:
```
Time →
Rank 0: [Work] [Barrier] [Wait] [Work] ──→
Rank 1: [Work] [Barrier] [Work] [Work] ──→
Rank 2: [Work] [Barrier] [Wait] [Wait] [Work] ──→
Rank 3: [Work] [Barrier] [Wait] [Work] ──→
                    ↑
            All processes synchronized here
```

---

## Communication Pattern Timeline

```
┌─────────────────────────────────────────────────────────────┐
│ Time Progress: Sequential Flow of MPI Communications        │
└─────────────────────────────────────────────────────────────┘

1. MPI_Init()
   └─→ Initialize MPI environment

2. Rank 0: Data Generation
   └─→ allocate global_vector[25000]
   └─→ allocate global_matrix[25000×25000]
   └─→ call read_data() with autogenRoutines
   └─→ output verification data

3. MPI_Bcast(global_vector, n)
   ├─→ Rank 0: SEND vector to all
   ├─→ Rank 1: RECV vector
   ├─→ Rank 2: RECV vector
   └─→ Rank 3: RECV vector

4. MPI_Bcast(global_matrix, n×n)
   ├─→ Rank 0: SEND matrix to all
   ├─→ Rank 1: RECV matrix
   ├─→ Rank 2: RECV matrix
   └─→ Rank 3: RECV matrix

5. MPI_Scatterv(global_matrix)
   ├─→ Rank 0: SEND rows [0:6249] to Rank 0
   ├─→ Rank 0: SEND rows [6250:12499] to Rank 1
   ├─→ Rank 0: SEND rows [12500:18749] to Rank 2
   └─→ Rank 0: SEND rows [18750:24999] to Rank 3

6. MPI_Barrier()
   └─→ All ranks wait until all receive data distributions complete

7. All Ranks: Parallel Computation
   ├─→ Rank 0: result[0:6249] = matrix_rows[0:6249] × vector
   ├─→ Rank 1: result[6250:12499] = matrix_rows[0:6249] × vector
   ├─→ Rank 2: result[12500:18749] = matrix_rows[0:6249] × vector
   └─→ Rank 3: result[18750:24999] = matrix_rows[0:6249] × vector

8. MPI_Gatherv(local_result)
   ├─→ Rank 0: SEND local results [6250 values]
   ├─→ Rank 1: SEND local results [6250 values] to Rank 0
   ├─→ Rank 2: SEND local results [6250 values] to Rank 0
   ├─→ Rank 3: SEND local results [6250 values] to Rank 0
   └─→ Rank 0: RECV all results in correct order

9. MPI_Reduce(local_sum, MPI_SUM)
   ├─→ All Ranks: Calculate local_sum (sum of local results)
   ├─→ Rank 0: Receive sum from Rank 1 → global_sum += sum
   ├─→ Rank 0: Receive sum from Rank 2 → global_sum += sum
   └─→ Rank 0: Receive sum from Rank 3 → global_sum += sum

10. Rank 0: Output Results & Cleanup
    ├─→ Print complete result vector
    ├─→ Print global reduction (sum)
    ├─→ Calculate Euclidean norm
    └─→ Free all allocated memory

11. MPI_Finalize()
    └─→ Terminate MPI environment
```

---

## Performance Analysis

### Communication Volume (for n = 25,000, P = 4)

| Operation | Direction | Size | Count |
|-----------|-----------|------|-------|
| Bcast (vector) | Master→All | 25,000 doubles | 200 KB |
| Bcast (matrix) | Master→All | 625,000,000 doubles | 5 GB |
| Scatterv (matrix rows) | Master→All | 625,000,000 doubles | 5 GB (distributed) |
| Gatherv (results) | All→Master | 25,000 doubles | 200 KB |
| Reduce (sum) | All→Master | 1 double | 8 B |

### Key Observations

1. **Bandwidth-dominated**: Matrix broadcast and scatter dominate communication
2. **Tree structure**: Bcast and Reduce use efficient tree patterns for O(log P) steps
3. **Load balanced**: Uniform row distribution ensures computation time equality
4. **Synchronization**: Barrier prevents timing skew before computational phase

### Optimization Opportunities

- **Ring-based communication**: For very large matrices, ring patterns may reduce contention
- **Overlapping**: Computation and communication could overlap with non-blocking operations
- **Locality**: Process mapping to physical proximity on network topology
- **Compression**: Data compression for wide-area networks

---

## Troubleshooting Collective Communications

### Issue: MPI_Bcast Hangs
**Cause**: Rank 0 not reaching bcast, or type mismatch  
**Solution**:
```c
// Ensure all ranks call bcast with same parameters
MPI_Bcast(global_vector, n, MPI_DOUBLE, 0, MPI_COMM_WORLD);  // ✓ Correct
MPI_Bcast(global_vector, n, MPI_FLOAT, 0, MPI_COMM_WORLD);   // ✗ Type mismatch
```

### Issue: MPI_Scatterv Data Corruption
**Cause**: Incorrect sendcounts or displs array  
**Solution**:
```c
// Verify sendcounts and displs are correct
int total = 0;
for (int i = 0; i < num_procs; i++) {
    printf("Rank %d: send %d elements from position %d\n", 
           i, sendcounts[i], displs[i]);
    total += sendcounts[i];
}
assert(total == n * n);  // Total should equal matrix size
```

### Issue: MPI_Gatherv Missing Data
**Cause**: Mismatched sendcount and recvcount  
**Solution**: Ensure `MPI_Scatterv` sendcounts match `MPI_Gatherv` recvcounts exactly

### Issue: MPI_Reduce Wrong Result
**Cause**: Different reduction operations or operation not commutative  
**Solution**:
```c
// Use associative, commutative operations
MPI_Reduce(..., MPI_SUM, ...);     // ✓ Correct
MPI_Reduce(..., MPI_PROD, ...);    // ✓ Correct
// Custom ops must be commutative for portable results
```

---

## References

- MPI 3.1 Specification, Chapter 3: Communicators and Groups
- MPI 3.1 Specification, Chapter 5: Collective Communication
- https://www.mpi-forum.org/docs/
- OpenMPI Manual: mpirun, mpicc, collective operations
