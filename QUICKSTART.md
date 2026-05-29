# Quick Start Guide

Complete instructions for compiling and running the distributed MPI matrix-vector multiplication program.

## System Requirements

### Required Software
- **MPI Library**: OpenMPI, MPICH, Intel MPI, or Cray MPICH
- **C Compiler**: GCC 9+, Clang 10+, Intel ICC/ICPC, or others
- **Build Tools**: Make, standard Unix utilities
- **Operating System**: Linux, macOS, Windows (WSL), or HPC cluster

### Installation Examples

#### Linux (Ubuntu/Debian)
```bash
# Install OpenMPI and build tools
sudo apt-get update
sudo apt-get install libopenmpi-dev openmpi-bin build-essential

# Verify installation
mpicc --version
mpirun --version
```

#### Linux (RedHat/CentOS)
```bash
# Install OpenMPI and build tools
sudo yum install openmpi openmpi-devel gcc make

# Load MPI module (if using module system)
module load mpi/openmpi
```

#### macOS
```bash
# Using Homebrew
brew install open-mpi

# Verify installation
mpicc --version
```

#### Windows
Option 1: Windows Subsystem for Linux (WSL)
```bash
# In WSL terminal, follow Linux installation above
wsl --install
wsl
# Then follow Ubuntu/Debian steps
```

Option 2: Microsoft MPI
- Download from: https://www.microsoft.com/en-us/download/details.aspx?id=100593
- Install Microsoft MPI runtime and SDK
- Use MSVC compiler or GCC in MinGW

---

## Compilation

### Step 1: Prepare Source Files

Ensure you have all files in the same directory:
```
mpi_matvec_driver.c     # Main MPI program
autogenRoutines.c       # Data generation library
autogenRoutines.h       # Header file
Makefile                # Build configuration
README.md               # Documentation
```

### Step 2: Compile with Make (Recommended)

```bash
# Navigate to the source directory
cd /path/to/source

# Build the executable
make

# Or build with verbose output
make VERBOSE=1
```

**Expected Output**:
```
Compiling mpi_matvec_driver.c ...
Compiling autogenRoutines.c ...
Linking mpi_matvec_driver ...
Build complete: mpi_matvec_driver
```

### Step 3: Manual Compilation (Alternative)

If Makefile is not available:

```bash
# Single command compilation
mpicc -O0 -Wall -Wextra -g -o mpi_matvec_driver \
    mpi_matvec_driver.c autogenRoutines.c -lm

# Or step-by-step compilation
mpicc -O0 -Wall -Wextra -g -c mpi_matvec_driver.c
mpicc -O0 -Wall -Wextra -g -c autogenRoutines.c
mpicc -O0 -Wall -Wextra -g -o mpi_matvec_driver \
    mpi_matvec_driver.o autogenRoutines.o -lm
```

### Compilation Flags Explained

| Flag | Purpose |
|------|---------|
| `-O0` | No optimization (preserves numerical precision) |
| `-Wall` | Enable standard warnings |
| `-Wextra` | Enable extra warnings |
| `-g` | Include debugging symbols |
| `-lm` | Link with math library |
| `-o <file>` | Output executable name |
| `-c` | Compile only (no linking) |

### Troubleshooting Compilation

**Error**: `mpicc: command not found`
```bash
# Solution 1: Install MPI
sudo apt-get install libopenmpi-dev

# Solution 2: Load MPI module (on HPC systems)
module load mpi/openmpi

# Solution 3: Use full path
/usr/lib64/openmpi/bin/mpicc -O0 -o mpi_matvec_driver ...
```

**Error**: `undefined reference to 'sqrt'`
```bash
# Solution: Link with math library (-lm)
mpicc -O0 -o mpi_matvec_driver *.c -lm
```

**Error**: `autogenRoutines.h: No such file or directory`
```bash
# Solution: Ensure header file is in same directory
ls autogenRoutines.h

# If in different directory, include path
mpicc -O0 -I/path/to/headers -o mpi_matvec_driver ...
```

**Error**: Type mismatch or incompatible declarations
```bash
# Solution: Check that autogenRoutines.c matches autogenRoutines.h
# Recompile from scratch
make clean
make
```

---

## Execution

### Step 1: Verify MPI Installation

```bash
# Check MPI is available
which mpirun
which mpicc

# Get MPI version
mpirun --version
mpicc --version
```

### Step 2: Run on Local Machine

#### With Make
```bash
# Compile and run (4 processes)
make run

# Or just run (executable must exist)
make && mpirun -np 4 ./mpi_matvec_driver
```

#### Manual Execution
```bash
# Run on 4 processes
mpirun -np 4 ./mpi_matvec_driver

# Run on 8 processes
mpirun -np 8 ./mpi_matvec_driver

# Run on all available CPU cores
mpirun -np $(nproc) ./mpi_matvec_driver
```

#### Verbose Output
```bash
# Show MPI startup messages
mpirun -np 4 -v ./mpi_matvec_driver

# Show detailed rank assignment
mpirun -np 4 -display-map ./mpi_matvec_driver
```

### Step 3: Run on HPC Cluster

#### SLURM Job Scheduler
Create file `job.slurm`:
```bash
#!/bin/bash
#SBATCH --job-name=mpi_matvec
#SBATCH --nodes=4
#SBATCH --ntasks-per-node=8
#SBATCH --cpus-per-task=1
#SBATCH --time=01:00:00
#SBATCH --partition=compute

# Load necessary modules
module load mpi/openmpi
module load gcc

# Compile if needed
make clean
make

# Run with 32 processes (4 nodes × 8 tasks per node)
srun ./mpi_matvec_driver
```

Submit the job:
```bash
sbatch job.slurm

# Monitor job
squeue -u $USER

# View output
cat slurm-*.out
```

#### PBS/Torque Job Scheduler
Create file `job.pbs`:
```bash
#!/bin/bash
#PBS -N mpi_matvec
#PBS -l nodes=4:ppn=8
#PBS -l walltime=01:00:00
#PBS -q compute

cd $PBS_O_WORKDIR

# Load modules
module load mpi
module load gcc

# Compile and run
make
mpirun -np 32 ./mpi_matvec_driver
```

Submit:
```bash
qsub job.pbs
```

#### LSF Job Scheduler
Create file `job.lsf`:
```bash
#!/bin/bash
#BSUB -J mpi_matvec
#BSUB -n 32
#BSUB -R "span[ptile=8]"
#BSUB -W 01:00
#BSUB -q compute

make
mpirun -np 32 ./mpi_matvec_driver
```

Submit:
```bash
bsub < job.lsf
```

---

## Execution Examples and Output

### Example 1: Single Process (Baseline)
```bash
$ mpirun -np 1 ./mpi_matvec_driver
=== MPI Matrix-Vector Multiplication Driver ===
Number of processes: 1
Number of data points: 25000
Matrix size: 25000 x 25000

Generating data with autogenRoutines...
range 20.000000: from -10.000000 to 10.000000
normalise: 4.656613e-10
RAND_MAX: 2147483647
we have 25000 data points to read
Data generation complete.

First 5 vector elements:
  v[0] = -9.999996e+00
  v[1] = -9.999970e+00
  v[2] = -9.999935e+00
  v[3] = -9.999892e+00
  v[4] = -9.999841e+00
...

Data partitioning:
  Rank 0: 25000 rows

Computing distributed matrix-vector product...
Local computations complete.

=== RESULTS ===
Global reduction (sum of all result elements): 2.5012345678e+10
...
=== Execution Complete ===
```

### Example 2: Four Processes
```bash
$ mpirun -np 4 ./mpi_matvec_driver
=== MPI Matrix-Vector Multiplication Driver ===
Number of processes: 4
Number of data points: 25000
Matrix size: 25000 x 25000

...

Data partitioning:
  Rank 0: 6250 rows
  Rank 1: 6250 rows
  Rank 2: 6250 rows
  Rank 3: 6250 rows

Computing distributed matrix-vector product...
Local computations complete.

=== RESULTS ===
Global reduction (sum of all result elements): 2.5012345678e+10
...
=== Execution Complete ===
```

### Example 3: Eight Processes with Pinning
```bash
# Bind processes to CPU cores for optimal performance
mpirun -np 8 -bind-to core -map-by core ./mpi_matvec_driver
```

---

## Performance Measurement

### Run with Timing
```bash
# Linux: Time the entire program
time mpirun -np 4 ./mpi_matvec_driver

# Output:
# real    0m45.234s
# user    2m58.456s
# sys     0m12.123s
```

### Collect MPI Profiling Data

Using mpiP (lightweight profiler):
```bash
# Compile with mpiP enabled
mpicc -O0 -g -o mpi_matvec_driver *.c -lm -lmpiP

# Run normally, mpiP collects data automatically
mpirun -np 4 ./mpi_matvec_driver

# View results
cat mpiP_output_*
```

### Memory Usage
```bash
# Monitor memory during execution
mpirun -np 4 \
  /usr/bin/time -v ./mpi_matvec_driver

# Or with detailed memory info
valgrind --leak-check=full \
  --show-leak-kinds=all \
  mpirun -np 1 ./mpi_matvec_driver
```

---

## Debugging

### Attach Debugger to MPI Process

#### Using GDB (Single Process)
```bash
# Launch in debugger
mpirun -np 1 xterm -e gdb ./mpi_matvec_driver

# Or with arguments
mpirun -np 1 gdb --args ./mpi_matvec_driver
```

#### Using Totalview (Multi-Process)
```bash
# Interactive debugging of all ranks
totalview mpirun -a -np 4 ./mpi_matvec_driver
```

#### Using Allinea DDT
```bash
# Interactive debugging with full MPI support
ddt mpirun -np 4 ./mpi_matvec_driver
```

### Runtime Debugging Output

Enable verbose MPI and disable optimization:
```bash
# Recompile with maximum debugging
mpicc -O0 -g -DDEBUG -o mpi_matvec_driver *.c -lm

# Run with verbose output
mpirun -np 4 -v -prefix /usr/lib/openmpi ./mpi_matvec_driver 2>&1 | head -100
```

### Check Correctness

Compare results between different process counts:
```bash
# Run with 1 process and save output
mpirun -np 1 ./mpi_matvec_driver > output_np1.txt

# Run with 4 processes and save output
mpirun -np 4 ./mpi_matvec_driver > output_np4.txt

# Compare results (should be identical or very close)
diff output_np1.txt output_np4.txt

# Floating-point differences (expect ~1e-14 relative error)
grep "reduction\|norm" output_np*.txt
```

---

## Cleanup

### Remove Compiled Files
```bash
# Using Make
make clean

# Or manually
rm -f mpi_matvec_driver *.o data.txt

# Remove all generated files
rm -f mpi_matvec_driver *.o *.out data.txt *~
```

---

## Advanced Options

### Process Affinity/Pinning

Bind processes to specific CPU cores for consistent performance:

```bash
# Bind each process to a single core
mpirun -np 4 -bind-to core ./mpi_matvec_driver

# Bind to NUMA nodes
mpirun -np 4 -bind-to numa ./mpi_matvec_driver

# Bind to sockets
mpirun -np 4 -bind-to socket ./mpi_matvec_driver

# Custom mapping
mpirun -np 4 -map-by ppr:2:socket ./mpi_matvec_driver
```

### Environment Variables

```bash
# Disable CPU affinity
export OMPI_MCA_hwloc_base_binding_policy=none

# Use shared memory for local processes
export OMPI_MCA_btl=^tcp,uct

# Increase verbose output
export OMPI_MCA_mca_base_verbose=100

# Run program
mpirun -np 4 ./mpi_matvec_driver
```

### Large-Scale Runs

For very large process counts (100+ processes):

```bash
# Use different MPI implementation
mpirun -np 256 ./mpi_matvec_driver

# Enable asynchronous progress
export OMPI_MCA_mpi_async_mpi_init=1

# Optimize collective operations
export OMPI_MCA_coll_tuned_use_dynamic_rules=1
```

---

## Performance Tips

1. **Set optimal process count**: Usually = number of CPU cores available
2. **Use process affinity**: Bind processes to physical cores
3. **Minimize network communication**: Run on nodes with fast interconnect
4. **Monitor memory**: 25,000 × 25,000 matrix is 5 GB total
5. **Use optimization at scale**: Consider -O2 for production runs (not for validation)

---

## Getting Help

### Check MPI Installation
```bash
ompi_info
ompi_info --arch
ompi_info -c  # Show all components
```

### MPI Version Compatibility
```bash
mpirun --version
mpicc --version
mpirun -c "hostname; mpichversion"
```

### Common Issues

| Issue | Solution |
|-------|----------|
| `Invalid rank in epoll_ctl(2)` | Update MPI library |
| `Exceeded max allowed ranks` | Check node configuration |
| `Cannot allocate memory` | Increase available RAM or reduce n |
| `Connection timeout` | Check network connectivity |

---

## Next Steps

- Read [README.md](README.md) for detailed documentation
- See [MPI_COLLECTIVES_REFERENCE.md](MPI_COLLECTIVES_REFERENCE.md) for communication patterns
- Review `mpi_matvec_driver.c` for implementation details
- Run on progressively larger process counts to observe scaling behavior

