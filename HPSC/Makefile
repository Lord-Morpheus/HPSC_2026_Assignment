# Makefile for DEM Simulator - Orchestrates normal and parallel simulations with analysis
.PHONY: all clean compile run-normal run-parallel run-plots run-speedup help

# Compiler and flags
CXX := g++
CXXFLAGS := -std=c++17 -O3 -Wall
OPENMP_FLAGS := -fopenmp

# Executable names
NORMAL_EXE := Normal_simulator.exe
PARALLEL_EXE := parallelized_simulator.exe

# Source files
NORMAL_SRC := Normal_simulator.cpp
PARALLEL_SRC := parallelized_simulator.cpp

# Python interpreter
PYTHON := python

# Default target
all: compile run-normal run-parallel run-plots run-speedup
	@echo "=========================================="
	@echo "All tasks completed successfully!"
	@echo "=========================================="

# Compilation targets
.PHONY: compile
compile: $(NORMAL_EXE) $(PARALLEL_EXE)
	@echo "Compilation complete!"

$(NORMAL_EXE): $(NORMAL_SRC) DEM_solver.h
	@echo "Compiling Normal Simulator..."
	$(CXX) $(CXXFLAGS) -o $@ $<
	@echo "Normal simulator compiled: $@"

$(PARALLEL_EXE): $(PARALLEL_SRC) DEM_solver.h
	@echo "Compiling Parallelized Simulator..."
	$(CXX) $(CXXFLAGS) $(OPENMP_FLAGS) -o $@ $<
	@echo "Parallelized simulator compiled: $@"

# Run normal simulator
.PHONY: run-normal
run-normal: $(NORMAL_EXE)
	@echo "=========================================="
	@echo "Running Normal Serial Simulator..."
	@echo "=========================================="
	./$(NORMAL_EXE)
	@echo "Normal simulator completed!"
	@echo "Results saved to: simulation_results/"

# Run parallelized simulator
.PHONY: run-parallel
run-parallel: $(PARALLEL_EXE)
	@echo "=========================================="
	@echo "Running Parallelized Simulator..."
	@echo "=========================================="
	./$(PARALLEL_EXE)
	@echo "Parallelized simulator completed!"
	@echo "Results saved to: parallelized_simulation_results/"

# Create plots for both simulations
.PHONY: run-plots
run-plots: run-normal run-parallel
	@echo "=========================================="
	@echo "Generating plots for Normal Simulation..."
	@echo "=========================================="
	$(PYTHON) create_plots.py --results-dir simulation_results --plots-dir plots_single_particle
	@echo "Normal simulation plots created!"
	@echo ""
	@echo "=========================================="
	@echo "Generating plots for Parallelized Simulation..."
	@echo "=========================================="
	$(PYTHON) create_plots.py --results-dir parallelized_simulation_results --plots-dir plots_parallel_results
	@echo "Parallelized simulation plots created!"

# Run speedup and efficiency analysis
.PHONY: run-speedup
run-speedup: $(NORMAL_EXE) $(PARALLEL_EXE)
	@echo "=========================================="
	@echo "Running Speedup and Efficiency Analysis..."
	@echo "=========================================="
	$(PYTHON) run_speedup_efficiency_analysis.py --max-threads 8 --total-time 0.10
	@echo "Speedup analysis completed!"
	@echo "Results saved to: thread_scaling_analysis/"

# Clean build artifacts and results
.PHONY: clean
clean:
	@echo "Cleaning up..."
	@rm -f $(NORMAL_EXE) $(PARALLEL_EXE)
	@rm -rf simulation_results/*
	@rm -rf parallelized_simulation_results/*
	@rm -rf profiling_result/*
	@rm -rf parallelized_profiling_results/*
	@rm -rf plots_single_particle/*
	@rm -rf plots_parallel_results/*
	@rm -rf thread_scaling_analysis/*
	@echo "Cleanup complete!"

# Help target
help:
	@echo "DEM Simulator Makefile"
	@echo "====================="
	@echo ""
	@echo "Targets:"
	@echo "  all              - Run complete workflow (compile, simulate, plot, analyze)"
	@echo "  compile          - Compile both normal and parallelized simulators"
	@echo "  run-normal       - Run normal serial simulator"
	@echo "  run-parallel     - Run parallelized simulator"
	@echo "  run-plots        - Create plots from results of both simulators"
	@echo "  run-speedup      - Run speedup and efficiency analysis"
	@echo "  clean            - Remove all compiled executables and results"
	@echo "  help             - Display this help message"
	@echo ""
	@echo "Usage:"
	@echo "  make              # Run complete workflow"
	@echo "  make compile      # Just compile"
	@echo "  make clean        # Clean up"
