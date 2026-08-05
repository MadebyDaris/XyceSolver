# XyceSolver

**IDIRENE Daris**


A C++ project for exploring and learning Xyce circuit simulation and analysis workflows.

## Overview

This project relies on [Xyce](https://xyce.sandia.gov/), Sandia National Laboratories' parallel circuit simulator. The goal is to learn and experiment with Xyce's capabilities for analog and mixed-signal circuit studies.

### Why Xyce?

Xyce is a truly parallel simulation code, designed and written from the ground up to support large-scale parallel computing architectures because of the nature of the problem, studying how giant neuromorphic structures suffer from los, because of numerous parameters. As Sandia National Laboratoiries has used Xyce to model electronics with rigourous physical modelling, I felt it would be the perfect way to study these components and how they work.

### Features

- **Xyce C++ Integration**: Works with installed Xyce package files for shared or static linking
- **Simple Wrapper Class**: Easy-to-use `XyceSimulator` interface
- **Netlist Support**: Load SPICE netlists from files or strings
- **Example Circuits**: Includes amplifier and op-amp examples
- **Extensible Models**: Structured for custom compact model integration

## Prerequisites

- **CMake** >= 3.13
- **C++ Compiler** with C++14 support (GCC, Clang, etc.)
- **Xyce** - Sandia's Circuit Simulator
- **Trilinos** - Xyce's dependency framework (v12.12.1)

## Quick Start

### Option 1: Build Without Xyce (Basic Compilation)

The project compiles without Xyce support for development/testing:

```bash
mkdir build && cd build
cmake ..
make
./XyceSolver
```

### Option 2: Build With Xyce Support (Recommended)

#### Step 1: Build Trilinos (Xyce dependency)

```bash
./scripts/build_trilinos.sh /path/to/Trilinos $HOME/XyceLibs/Serial shared
```

See [Building Xyce Guide](docs/build.md) for detailed Trilinos setup.

#### Step 2: Build Xyce

```bash
./scripts/build_xyce.sh /path/to/Xyce $HOME/XyceInstall/Serial shared $HOME/XyceLibs/Serial
```

This builds Xyce with:
- `--enable-shared`: Dynamic library support (`.so` files)
- `--enable-xyce-shareable`: Shareable executable
- Full API access for C++ integration

This is also the required baseline for custom Verilog-A models loaded via plugin.
Reference article: [Build Xyce from Source for ADMS Verilog-A Model Integration](https://knowm.org/build-xyce-from-source-for-adms-verilog-a-model-integration/).

#### Step 3: Build the Project

You can use the provided build script for a zero-configuration automated build. By default, it looks for Xyce and Trilinos in `$HOME/XyceInstall/Serial` and `$HOME/XyceLibs/Serial`.

```bash
./build.sh
```

If your Xyce/Trilinos paths are different, you can export them first:

```bash
export XYCE_ROOT=/custom/path/to/Xyce
export TRILINOS_ROOT=/custom/path/to/Trilinos
./build.sh
```

Alternatively, you can build it manually with CMake:

```bash
mkdir build && cd build
cmake -DXYCE_ROOT=$HOME/XyceInstall/Serial -DTRILINOS_ROOT=$HOME/XyceLibs/Serial ..
make -j$(nproc)
```

For a static install, build both dependencies with `static` and configure the project manually with `-DXYCE_LINK_STATIC=ON`.

#### Step 4: Run Examples

```bash
# Set library path (add to ~/.bashrc for persistence)
export LD_LIBRARY_PATH=$HOME/XyceInstall/Serial/lib:$LD_LIBRARY_PATH

# Run examples
./XyceSolver
./XyceSolver ../assets/xyce_cir/cs_amplifier.cir
```

### Custom Verilog-A Workflow (Plugin-Based)

Xyce does not directly import `.va` models from a netlist at runtime. Verilog-A models must be converted and compiled into a plugin (`.so`) first, then loaded with `-plugin`.

Example flow:

```bash
# Build plugin from Verilog-A files (tool is installed with ADMS-capable Xyce)
buildxyceplugin -o mymodels *.va /path/to/plugins

# Run a circuit using that plugin
./XyceSolver --netlist ../assets/xyce_cir/my_circuit.cir \
    --plugin /path/to/plugins/mymodels.so
```

For batch mode, plugin paths can be supplied in JSON under `plugin_paths`.

See an end-to-end batch example at:
- `assets/xyce_cir/batch_plugin_example.json`

Run it with:

```bash
./XyceSolver --batch ../assets/xyce_cir/batch_plugin_example.json
```

Update the placeholder plugin `.so` paths in that file before running.

### Simple Joglekar Memristor Example

The project includes a simple Joglekar-style memristor circuit in:
- `assets/xyce_cir/jogglekar_memristor.cir`

Run and export results:

```bash
./XyceSolver --netlist ../assets/xyce_cir/jogglekar_memristor.cir --outdir .
```

Generate transient + I-V plots:

```bash
julia --project=../graphic ../graphic/graphic.jl --outdir=./plots ./run_*.prn
```

## Project Structure

```
XyceSolver/
├── scripts/
│   ├── build_trilinos.sh    # Trilinos build helper
│   ├── build_xyce.sh        # Xyce build helper (with --enable-shared)
│   └── test_workflow.sh     # Test complete workflow
├── include/
│   ├── main.h               # Main header
│   └── XyceSimulator.h      # Xyce wrapper class
├── src/
│   ├── main.cpp             # Main entry point with examples
│   └── XyceSimulator.cpp    # Xyce wrapper implementation
├── assets/xyce_cir/         # Example netlist files
│   ├── cs_amplifier.cir
│   ├── opamp_inverting.cir
│   └── programmatic_circuit.cir
├── graphic/                 # Julia plotting scripts
│   ├── data_reader.jl       # CSV data reading utilities
│   ├── plot_transient.jl    # Transient analysis plotting
│   ├── plot_ac_analysis.jl  # AC/frequency analysis plotting
│   ├── example_transient_plot.jl
│   ├── example_ac_plot.jl
│   ├── quick_plot.jl        # Quick auto-plotting script
│   └── README.md            # Julia scripts documentation
├── docs/
│   ├── BUILDING_XYCE.md     # Detailed build instructions
│   └── simulation_output_guide.md  # Output & plotting guide
├── lib/                     # External libraries (if needed)
└── reading/                 # Reference materials
```

## Using the Xyce API

The project provides a simplified `XyceSimulator` wrapper around Xyce's C++ interface (`N_CIR_Xyce.h`):

```cpp
#include "XyceSimulator.h"

// Create simulator
XyceSolver::XyceSimulator sim(/*verbose=*/true);

// Load netlist from string
std::string netlist = R"(
* Simple RC Circuit
vin in 0 DC 5
r1 in out 1k
c1 out 0 1u
.tran 1u 10m
.end
)";
sim.loadNetlistFromString(netlist);

// Or load from file
sim.loadNetlistFromFile("circuit.cir");

// Set simulation options
sim.setOption("TEMP", "27");
sim.setOutputFileSuffix("_results");

// Run simulation
auto result = sim.run();

if (result.success) {
    std::cout << "Simulation completed!\n";
    
    // Export to CSV for Julia plotting
    sim.exportToCSV("", "my_results.csv");
}
```

## Simulation Output and Julia Plotting

The project now includes comprehensive support for exporting simulation results and generating publication-quality plots with Julia.

### Quick Workflow

1. **Run Simulation (C++):**
```bash
./XyceSolver assets/xyce_cir/rc_filter_transient.cir
# Generates: circuit_results.csv
```

2. **Plot Results (Julia):**
```bash
cd graphic/
julia quick_plot.jl ../circuit_results.csv
# Generates: circuit_results_transient.png
```

### Features

- **Automatic CSV Export**: Convert Xyce's native `.prn` output to CSV
- **Transient Analysis Plotting**: Time-domain waveforms, comparisons, subplots
- **AC Analysis Plotting**: Bode plots (magnitude + phase), frequency response
- **Flexible Output**: PNG, PDF, SVG, EPS formats
- **Easy Customization**: Full control over styling, labels, etc.

### Julia Plotting Examples

```julia
# Quick auto-plot
julia quick_plot.jl results.csv

# Transient analysis
julia example_transient_plot.jl amplifier_results.csv

# AC/Bode plot
julia example_ac_plot.jl rc_filter_ac.csv
```

For complete documentation, see:
- [Simulation Output Guide](docs/simulation_output_guide.md)
- [Julia Plotting Scripts README](graphic/README.md)

## Build Configuration

### Build Types

```bash
# Debug build
cmake -DCMAKE_BUILD_TYPE=Debug ..

# Release build (default)
cmake -DCMAKE_BUILD_TYPE=Release ..
```

### Shared vs Static Libraries

By default, the project prefers shared libraries. To use static linking with an installed Xyce package:

```bash
cmake -DXYCE_ROOT=$HOME/XyceInstall/Serial -DTRILINOS_ROOT=$HOME/XyceLibs/Serial -DXYCE_LINK_STATIC=ON ..
```

### CxxWrap Module (Julia Bridge)

The build now produces a reusable shared library:
- `libxycesolver_core.so`

You can also request an optional CxxWrap module target:

```bash
cmake \
    -DXYCE_ROOT=$HOME/XyceInstall/Serial \
    -DTRILINOS_ROOT=$HOME/XyceLibs/Serial \
    -DBUILD_CXXWRAP_MODULE=ON \
    ..
make -j$(nproc)
```

If `JlCxx` is found, CMake builds:
- `xycesolver_julia` (module target from `bindings/cpp/jl_xyce_module.cpp`)

If `JlCxx` is missing, the core library and CLI still build and CMake prints a warning.

## Installing Xyce

Refer to the detailed [Building Xyce Guide](docs/build.md) for:
- Complete dependency installation
- Building Trilinos
- Building Xyce with shared/static libraries
- MPI/parallel build options
- Troubleshooting

Or visit the [Xyce Official Documentation](https://xyce.sandia.gov/documentation.html)
