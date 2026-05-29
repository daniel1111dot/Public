# Project Structure and File Summary

This document describes all files in the distributed MPI matrix-vector multiplication project.

## Source Code Files

### 1. `mpi_matvec_driver.c`
**Type**: Main Application  
**Purpose**: Core distributed-memory MPI program implementing matrix-vector multiplication  
**Key Functions**:
- `broadcast_global_data()`: Distribute vector to all processes
- `scatter_matrix_rows()`: Use MPI_Scatterv to partition matrix rows
- `compute_local_matvec()`: Perform matrix-vector product on local rows
- `gather_results()`: Use MPI_Gatherv to collect results
- `compute_global_reduction()`: Sum all results globally with MPI_Reduce
- `main()`: Driver orchestrating distributed computation

**Key Features**:
- Reads/generates 25,000 data points
- Partitions uniformly across worker processes
- Uses collective MPI communications
- Preserves double-precision numerical accuracy
- Compiled with -O0 flag (no optimization)

**Compilation**: `mpicc -O0 mpi_matvec_driver.c autogenRoutines.c -o mpi_matvec_driver -lm`

---

### 2. `autogenRoutines.c`
**Type**: Data Generation Library  
**Purpose**: Auto-generates test data simulating real airport datasets  
**Key Functions**:
- `get_num_data_points(FILE *filePtr)`: Read n from file
- `read_data(FILE *filePtr, int totalNum, double *vector, double *matrix)`: Generate random vector and matrix with diagonal dominance

**Key Features**:
- Generates n-element vector with random values in [-10, 10]
- Generates n×n matrix stored as 1D array in column-major order
- Ensures diagonal dominance for numerical stability
- Reproducible with fixed random seed
- Typical output: 25,000 points generates 625 million matrix elements

**Author**: mkbane (Jan 2026)  
**License**: As specified by original author

---

### 3. `autogenRoutines.h`
**Type**: Header File  
**Purpose**: Function declarations for autogenRoutines.c  

**Exports**:
```c
int get_num_data_points(FILE *filePtr);
int read_data(FILE *filePtr, int totalNum, double *vector, double *matrix);
```

---

## Build System

### 4. `Makefile`
**Type**: Build Automation  
**Purpose**: Automated compilation and linking  

**Targets**:
- `make` / `make all`: Build the executable
- `make clean`: Remove compiled files and generated data
- `make run`: Compile and run on 4 processes
- `make help`: Display available targets

**Compiler**: `mpicc` (MPI C compiler wrapper)  
**Flags**: `-O0 -Wall -Wextra -g -lm`

**Key Line**:
```makefile
$(CC) $(CFLAGS) -o $(TARGET) $(OBJECTS) $(LDFLAGS)
```

---

## Documentation

### 5. `README.md`
**Type**: Comprehensive Documentation  
**Audience**: Users and developers  

**Contents**:
- Overview of the project and key features
- Master-worker architecture explanation
- Collective communications details
- Data partitioning strategy
- Numerical precision preservation
- Program flow and execution steps
- Compilation prerequisites and instructions
- Execution examples (local and cluster)
- Expected output samples
- Design decisions and rationale
- Performance characteristics
- Memory requirements
- Debugging and profiling information
- Platform portability notes
- References to MPI standards

**Length**: ~500 lines  
**Recommended Reading**: Start here for comprehensive understanding

---

### 6. `MPI_COLLECTIVES_REFERENCE.md`
**Type**: Technical Reference  
**Audience**: Developers and researchers  

**Contents**:
- Detailed explanation of each MPI collective used:
  1. MPI_Bcast (broadcast)
  2. MPI_Scatterv (distribute with variable counts)
  3. MPI_Gatherv (collect with variable counts)
  4. MPI_Reduce (global reduction)
  5. MPI_Barrier (synchronization)
- Function signatures and parameters
- Usage examples from the code
- Data flow diagrams
- Performance analysis
- Timeline of communication pattern
- Troubleshooting collective operations
- MPI operation reference table

**Length**: ~400 lines  
**Recommended Reading**: For understanding distributed communication patterns

---

### 7. `QUICKSTART.md`
**Type**: Quick Reference Guide  
**Audience**: New users wanting to compile and run immediately  

**Contents**:
- System requirements checklist
- Installation instructions (Linux, macOS, Windows)
- Step-by-step compilation guide
- Compilation flags explanation
- Compilation troubleshooting
- Step-by-step execution guide
- Local machine execution examples
- HPC cluster execution (SLURM, PBS, LSF)
- Expected output examples
- Performance measurement techniques
- Debugging instructions
- Cleanup procedures
- Advanced options (affinity, environment variables)
- Performance optimization tips
- Common issues and solutions

**Length**: ~450 lines  
**Recommended Reading**: Start here if you want to compile and run quickly

---

### 8. `PROJECT_FILES.md` (This File)
**Type**: Meta Documentation  
**Purpose**: Describe all files in the project and their relationships  

---

## File Organization

```
Project Root/
├── Source Code
│   ├── mpi_matvec_driver.c      (Main MPI driver)
│   ├── autogenRoutines.c         (Data generation library)
│   └── autogenRoutines.h         (Header file)
│
├── Build System
│   └── Makefile                  (Compilation automation)
│
├── Documentation
│   ├── README.md                 (Comprehensive guide)
│   ├── QUICKSTART.md             (Quick reference)
│   ├── MPI_COLLECTIVES_REFERENCE.md  (Technical reference)
│   └── PROJECT_FILES.md          (This file)
│
├── Generated During Build/Run
│   ├── mpi_matvec_driver         (Compiled executable)
│   ├── *.o                       (Object files)
│   └── data.txt                  (Input file with n)
│
└── Optional
    └── job.slurm/job.pbs         (HPC job submission scripts)
```

---

## Compilation Dependencies

### Header File Dependencies
```
mpi_matvec_driver.c
├── <stdio.h>          (Standard I/O)
├── <stdlib.h>         (Memory management)
├── <string.h>         (String operations)
├── <math.h>           (sqrt for norm calculation)
├── <mpi.h>            (MPI library - from OpenMPI/MPICH)
└── "autogenRoutines.h" (Local header)

autogenRoutines.c
├── <stdio.h>
├── <stdlib.h>
├── <string.h>
├── <omp.h>            (Optional - for OpenMP)
└── <math.h>
```

### Library Dependencies
- **libm** (math library) - for `sqrt()` function
- **MPI library** - OpenMPI, MPICH, Intel MPI, or equivalent

---

## Compilation Output

When you run `make`, the following files are created:

```
mpi_matvec_driver.o      (Object file: compiled mpi_matvec_driver.c)
autogenRoutines.o        (Object file: compiled autogenRoutines.c)
mpi_matvec_driver        (Final executable: linked from object files)
```

When you run the executable:
```
data.txt                 (Input file: contains the value n)
```

---

## File Sizes (Approximate)

| File | Size | Type |
|------|------|------|
| mpi_matvec_driver.c | 14 KB | Source |
| autogenRoutines.c | 1.5 KB | Source |
| autogenRoutines.h | 1 KB | Header |
| Makefile | 0.5 KB | Build |
| README.md | 25 KB | Documentation |
| QUICKSTART.md | 20 KB | Documentation |
| MPI_COLLECTIVES_REFERENCE.md | 22 KB | Documentation |
| **Total Source** | **~17 KB** | - |
| **Total Documentation** | **~67 KB** | - |
| mpi_matvec_driver (executable) | 100-300 KB | Compiled |

---

## Execution Sequence

### Compilation Phase
```
1. User runs: make
2. Makefile invokes: mpicc -O0 -c mpi_matvec_driver.c
3. Produces: mpi_matvec_driver.o
4. Makefile invokes: mpicc -O0 -c autogenRoutines.c
5. Produces: autogenRoutines.o
6. Makefile invokes: mpicc -O0 -o mpi_matvec_driver *.o -lm
7. Produces: mpi_matvec_driver (executable)
```

### Runtime Phase
```
1. User runs: mpirun -np 4 ./mpi_matvec_driver
2. MPI runtime launches 4 processes
3. All processes: MPI_Init()
4. Rank 0: Creates data.txt and generates data
5. All processes: MPI_Bcast (receive vector)
6. All processes: MPI_Bcast (receive matrix)
7. All processes: MPI_Scatterv (receive matrix rows)
8. All processes: Compute local matrix-vector product
9. All processes: MPI_Gatherv (send results to rank 0)
10. All processes: MPI_Reduce (contribute to global sum)
11. Rank 0: Display results
12. All processes: MPI_Finalize()
```

---

## Editing and Modification

### To Modify Data Size
Edit `mpi_matvec_driver.c`, line ~38:
```c
#define NUM_DATA_POINTS 25000    // Change this value
```
Recompile: `make clean && make`

### To Modify Compilation Flags
Edit `Makefile`, line ~6:
```makefile
CFLAGS = -O0 -Wall -Wextra -g    # Modify flags here
```
Recompile: `make clean && make`

### To Change Input File Name
Edit `mpi_matvec_driver.c`, line ~40:
```c
#define INPUT_FILE "data.txt"    // Change filename
```
Recompile: `make clean && make`

### To Add Custom Reduction Operation
Modify `compute_global_reduction()` function in `mpi_matvec_driver.c` to use different MPI_Op values:
- `MPI_SUM`: Sum all values
- `MPI_PROD`: Multiply all values
- `MPI_MAX`: Find maximum
- `MPI_MIN`: Find minimum

---

## Version Control Recommendations

### Files to Track
- mpi_matvec_driver.c
- autogenRoutines.c
- autogenRoutines.h
- Makefile
- README.md
- QUICKSTART.md
- MPI_COLLECTIVES_REFERENCE.md
- PROJECT_FILES.md

### Files to Ignore (`.gitignore`)
```
# Compiled objects
*.o
*.a
*.so

# Executables
mpi_matvec_driver
mpi_matvec_driver.exe

# Generated data
data.txt
*.out
mpiP_output*

# Editor/IDE files
.vscode/
.idea/
*.swp
*.swo
*~

# Build artifacts
.deps/
.dirstamp
```

---

## Testing and Validation

### Recommended Test Sequence
1. **Compilation test**: `make clean && make`
2. **Single process**: `mpirun -np 1 ./mpi_matvec_driver`
3. **Multi-process (local)**: `mpirun -np 4 ./mpi_matvec_driver`
4. **Scaling test**: Try -np 2, 4, 8, 16 (if available)
5. **Correctness check**: Results should be identical across different -np values
6. **Memory check**: Monitor system memory during execution
7. **Performance**: Time execution with different -np values

### Expected Behavior
- Program should always produce identical numerical results regardless of process count
- Small floating-point differences (< 1e-14 relative) may occur due to reduction order
- Execution time should decrease as process count increases (up to available cores)
- Memory per process should stay constant or decrease with more processes

---

## File Dependencies Graph

```
         Makefile
            |
    +-------+--------+
    |                |
mpi_matvec_driver.c  autogenRoutines.c
    |                |
    +---+------+-----+
        |      |
      <mpi.h> <stdio.h>, <math.h>
            |
    autogenRoutines.h
            |
        <stdio.h>
```

---

## Troubleshooting File Issues

| Issue | Solution |
|-------|----------|
| `Makefile not found` | Create Makefile in source directory |
| `autogenRoutines.h not found` | Check file is in same directory as source |
| `undefined reference` | Missing linking (-lm for math, MPI libs) |
| `No rule to make target` | Check Makefile syntax and file names |
| `Permission denied` | Make executable: `chmod +x mpi_matvec_driver` |

---

## Distribution

All files needed to compile and run:
- 3 source files (.c, .h)
- 1 Makefile
- 4 documentation files (.md)

To share the project:
```bash
tar -czf mpi_matvec.tar.gz \
  mpi_matvec_driver.c \
  autogenRoutines.c autogenRoutines.h \
  Makefile \
  README.md QUICKSTART.md \
  MPI_COLLECTIVES_REFERENCE.md \
  PROJECT_FILES.md

# Recipient extracts and builds:
tar -xzf mpi_matvec.tar.gz
cd mpi_matvec
make
mpirun -np 4 ./mpi_matvec_driver
```

---

## Last Updated
Created: May 2026  
Project Version: 1.0

