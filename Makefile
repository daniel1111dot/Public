# Makefile for MPI Matrix-Vector Multiplication Driver
# Compiles with autogenRoutines.c using MPI
#
# Compilation:
#   make              - Build the executable
#   make clean        - Remove compiled files
#   make run          - Run on local machine (adjust np as needed)
#

CC = mpicc
CFLAGS = -O0 -Wall -Wextra -g
LDFLAGS = -lm
TARGET = mpi_matvec_driver
SOURCES = mpi_matvec_driver.c autogenRoutines.c
HEADERS = autogenRoutines.h
OBJECTS = $(SOURCES:.c=.o)

.PHONY: all clean run help

all: $(TARGET)

$(TARGET): $(OBJECTS)
	@echo "Linking $@ ..."
	$(CC) $(CFLAGS) -o $@ $(OBJECTS) $(LDFLAGS)
	@echo "Build complete: $@"

%.o: %.c $(HEADERS)
	@echo "Compiling $< ..."
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	@echo "Cleaning up..."
	rm -f $(OBJECTS) $(TARGET) data.txt
	@echo "Clean complete"

run: $(TARGET)
	@echo "Running MPI program on 4 processes..."
	mpirun -np 4 ./$(TARGET)

help:
	@echo "Available targets:"
	@echo "  all   - Build the executable (default)"
	@echo "  clean - Remove compiled files"
	@echo "  run   - Execute on local machine with 4 processes"
	@echo ""
	@echo "To run with different number of processes:"
	@echo "  mpirun -np <N> ./mpi_matvec_driver"
	@echo ""
	@echo "Compilation flags:"
	@echo "  -O0   : No optimization (for numerical consistency)"
	@echo "  -Wall : Enable all warnings"
	@echo "  -lm   : Link with math library"
