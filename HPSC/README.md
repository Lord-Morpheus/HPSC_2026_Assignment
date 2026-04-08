# HPSC_2026_Assignment - DEM Simulator with Parallel Analysis

High Performance Scientific Computing assignment implementing a Discrete Element Method (DEM) simulator with both serial and parallelized versions for particle dynamics simulation.

## Table of Contents
- [Prerequisites](#prerequisites)
- [Installation & Setup](#installation--setup)
- [Quick Start](#quick-start)
- [Makefile Targets](#makefile-targets)
- [Output Locations](#output-locations)
- [Project Structure](#project-structure)
- [Troubleshooting](#troubleshooting)

## Prerequisites

Before running the code, ensure you have the following installed:

- **C++ Compiler**: g++ with C++17 support and OpenMP
  - **Windows (MinGW)**: Download from [MinGW-w64](https://www.mingw-w64.org/)
  - **Linux**: Install via package manager (e.g., `apt-get install build-essential`)
  - **macOS**: Install via Homebrew (`brew install gcc`)

- **Python 3.7+** with the following packages:
  - `matplotlib`
  - `numpy`

  Install Python dependencies:
  ```bash
  pip install matplotlib numpy
  ```

- **Make**: Build tool
  - **Windows**: Included with MinGW or install via [GNU Make](https://www.gnu.org/software/make/)
  - **Linux**: `apt-get install make`
  - **macOS**: Included with Xcode Command Line Tools

### Verify Installation

```bash
g++ --version
python --version
make --version
```

## Installation & Setup

### 1. Clone the Repository

```bash
git clone <repository-url>
cd HPSC
```

Or extract the project archive if you have a zip file.

### 2. Navigate to Project Directory

```bash
cd d:\MTP\HPSC  # Windows
# or
cd /path/to/HPSC  # Linux/macOS
```

### 3. Verify Test Cases Exist

The project requires test case files in the `testcases/` directory:
- `verification_test1_single_particle.txt`
- `verification_test2_single_particle.txt`
- `verification_test3_single_particle.txt`
- `verification_random_N200.txt`
- `verification_random_N1000.txt`
- `verification_random_N5000.txt`

These should already be present in the cloned repository.

## Quick Start

The simplest way to run everything is:

```bash
make
```

This will:
1. ✅ Compile both normal and parallelized simulators
2. ✅ Run the normal (serial) simulator
3. ✅ Run the parallelized simulator
4. ✅ Generate comparison plots for both versions
5. ✅ Perform speedup and efficiency analysis with different thread counts

**Estimated runtime**: 5-15 minutes depending on your system

## Makefile Targets

### Main Targets

| Target | Description |
|--------|-------------|
| `make` / `make all` | **[DEFAULT]** Run complete workflow (compile, simulate, plot, analyze) |
| `make compile` | Compile both simulators only |
| `make run-normal` | Run normal serial simulator only |
| `make run-parallel` | Run parallelized simulator only |
| `make run-plots` | Generate plots from simulation results |
| `make run-speedup` | Run speedup/efficiency analysis (8 threads) |
| `make clean` | Remove all compiled executables and results |
| `make help` | Display all available targets |

### Usage Examples

**Run everything (recommended for first run):**
```bash
make
```

**Clean previous results and start fresh:**
```bash
make clean
make
```

**Run only compilation:**
```bash
make compile
```

**Run only the normal simulator:**
```bash
make run-normal
```

**Run only the parallel simulator:**
```bash
make run-parallel
```

**Generate plots (requires results already present):**
```bash
make run-plots
```

**Run speedup analysis:**
```bash
make run-speedup
```

**Get help with available targets:**
```bash
make help
```

## Output Locations

After running the Makefile, results will be organized in the following directories:

### Simulation Results
- **Serial version**: `simulation_results/`
  - Simulation output files from normal simulator
  
- **Parallel version**: `parallelized_simulation_results/`
  - Simulation output files from parallelized simulator

### Profiling Data
- **Serial version**: `profiling_result/`
  - Performance profiling reports
  
- **Parallel version**: `parallelized_profiling_results/`
  - Performance profiling reports with thread details

### Plots & Visualizations
- **Serial plots**: `plots_single_particle/`
  - Trajectory plots, energy analysis, numerical vs analytical comparisons
  
- **Parallel plots**: `plots_parallel_results/`
  - Same analysis plots for parallel version results

### Speedup Analysis
- **Performance analysis**: `thread_scaling_analysis/`
  - Speedup curves, efficiency metrics
  - Comparison across different thread counts (1, 2, 4, 8, etc.)

## Project Structure

```
HPSC/
├── README.md                              # This file
├── Makefile                               # Build automation script
├── *.cpp, *.h                             # Source code
│   ├── Normal_simulator.cpp               # Serial DEM simulator
│   ├── parallelized_simulator.cpp         # OpenMP parallelized version
│   ├── DEM_solver.h                       # Solver definitions
│   └── ...
├── *.py                                   # Python analysis scripts
│   ├── create_plots.py                    # Plot generation
│   ├── run_speedup_efficiency_analysis.py # Performance analysis
│   └── ...
├── testcases/                             # Input test cases
│   ├── verification_test1_single_particle.txt
│   ├── verification_test2_single_particle.txt
│   ├── verification_test3_single_particle.txt
│   ├── verification_random_N200.txt
│   ├── verification_random_N1000.txt
│   └── verification_random_N5000.txt
├── simulation_results/                    # [Generated] Serial simulation output
├── parallelized_simulation_results/       # [Generated] Parallel simulation output
├── profiling_result/                      # [Generated] Serial profiling data
├── parallelized_profiling_results/        # [Generated] Parallel profiling data
├── plots_single_particle/                 # [Generated] Serial analysis plots
├── plots_parallel_results/                # [Generated] Parallel analysis plots
└── thread_scaling_analysis/               # [Generated] Speedup analysis results
```

## Troubleshooting

### Issue: "g++: command not found"
**Solution**: Ensure g++ is installed and added to your PATH. 
- On Windows, add MinGW `bin` directory to PATH
- On Linux, run: `sudo apt-get install build-essential`
- On macOS, run: `xcode-select --install`

### Issue: "make: command not found"
**Solution**: Install GNU Make
- Windows: Download from [GNU Make](https://www.gnu.org/software/make/) or use MinGW
- Linux: `sudo apt-get install make`
- macOS: `xcode-select --install`

### Issue: "python: command not found" or "No module named matplotlib"
**Solution**: 
```bash
# Ensure Python 3 is installed
python3 --version

# Install required packages
pip install matplotlib numpy
# or
pip3 install matplotlib numpy
```

### Issue: Missing test case files
**Solution**: Ensure `testcases/` directory and all `.txt` files are present. If missing, they need to be generated using `Create_input.cpp` or restored from the repository.

### Issue: Compilation errors
**Solution**: 
- Ensure C++17 is supported by your compiler
- Check that all `.cpp` and `.h` files are present
- Try cleaning and rebuilding: `make clean && make compile`

### Issue: Simulators run but produce no output
**Solution**:
- Check that `testcases/` directory exists and contains test files
- Verify write permissions in the output directories
- Try: `make clean` then `make` to clear any corrupted state

### Performance: Speedup analysis takes too long
**Solution**: Modify the Makefile's `run-speedup` target to reduce thread count or simulation time:
```makefile
# Change from:
$(PYTHON) run_speedup_efficiency_analysis.py --max-threads 8 --total-time 0.10
# To:
$(PYTHON) run_speedup_efficiency_analysis.py --max-threads 4 --total-time 0.05
```

## Development Notes

- **Compiler Flags**: The Makefile uses `-O3` optimization for maximum performance
- **OpenMP**: Parallelized version uses OpenMP directives (threads controlled via `OMP_NUM_THREADS`)
- **Cross-platform**: Makefile uses POSIX standards but also works on Windows with MinGW

## License

This is an educational assignment for HPSC course 2026.