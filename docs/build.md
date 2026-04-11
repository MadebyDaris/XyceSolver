# Building Xyce from Source

This guide explains how to build Xyce and integrate it into the XyceSolver project.

## Overview

Xyce uses **Autotools** (configure/make) for its build system, not CMake. The helper scripts below can build either a shared or static Xyce installation.

For additional background on ADMS and plugin-based Verilog-A integration, see:
- https://knowm.org/build-xyce-from-source-for-adms-verilog-a-model-integration/

## Prerequisites

### System Dependencies (Ubuntu/Debian)

```bash
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    g++ gfortran \
    cmake \
    libblas-dev liblapack-dev \
    bison flex \
    libfftw3-dev \
    libsuitesparse-dev \
    autoconf automake libtool \
    git
```

### Download Dependencies

1. **Trilinos v12.12.1** (required by Xyce):
   ```bash
   wget https://github.com/trilinos/Trilinos/archive/refs/tags/trilinos-release-12-12-1.tar.gz
   tar xzf trilinos-release-12-12-1.tar.gz
   mv trilinos-release-12-12-1 Trilinos
   ```

2. **Xyce** (if not already downloaded):
   ```bash
   # Download from Sandia National Labs or clone from GitHub
   git clone https://github.com/Xyce/Xyce.git
   ```

## Step 1: Build Trilinos

Trilinos **must** be built from source before building Xyce.

```bash
cd /path/to/XyceSolver
./scripts/build_trilinos.sh /path/to/Trilinos $HOME/XyceLibs/Serial
```

**What this does:**
- Configures Trilinos with CMake
- Enables required packages: NOX, Epetra, Amesos, Ifpack, AztecOO, Belos, Sacado, Stokhos
- Installs to `$HOME/XyceLibs/Serial`
- Takes ~20-60 minutes depending on your system

**Manual build (alternative):**

```bash
mkdir trilinos_build && cd trilinos_build

cmake \
    -DCMAKE_INSTALL_PREFIX=$HOME/XyceLibs/Serial \
    -DCMAKE_C_COMPILER=gcc \
    -DCMAKE_CXX_COMPILER=g++ \
    -DCMAKE_Fortran_COMPILER=gfortran \
    -DCMAKE_CXX_FLAGS="-O3 -fPIC" \
    -DCMAKE_C_FLAGS="-O3 -fPIC" \
    -DTrilinos_ENABLE_CXX11=ON \
    -DTrilinos_ENABLE_NOX=ON \
    -DTrilinos_ENABLE_Epetra=ON \
    -DTrilinos_ENABLE_Amesos=ON \
    -DTrilinos_ENABLE_Ifpack=ON \
    -DTrilinos_ENABLE_AztecOO=ON \
    -DTrilinos_ENABLE_Belos=ON \
    -DTrilinos_ENABLE_Sacado=ON \
    -DTrilinos_ENABLE_Stokhos=ON \
    -DTrilinos_ENABLE_Zoltan=ON \
    -DTrilinos_ENABLE_Amesos2=ON \
    -DTPL_ENABLE_MPI=OFF \
    /path/to/Trilinos

make -j$(nproc)
make install
```

#### Step 2: Build Xyce

```bash
cd /path/to/XyceSolver
./scripts/build_xyce.sh /path/to/Xyce $HOME/XyceInstall/Serial shared $HOME/XyceLibs/Serial
```

**Key configuration flags used:**
- `--enable-shared`: Builds shared libraries (`.so` files)
- `--enable-xyce-shareable`: Makes Xyce executable use shared libraries
- `--enable-stokhos`: Enables Stokhos package
- `--enable-amesos2`: Enables Amesos2 package
- `CXXFLAGS="-O3 -fPIC"`: Position-independent code (required for shared libs)

These shared/shareable options are required when you want to load custom Verilog-A model plugins with `Xyce -plugin <plugin.so>`.

**What this does:**
- Configures Xyce with shared library support
- Builds Xyce (takes ~10-30 minutes)
- Installs to `$HOME/XyceInstall/Serial`
- Creates `libxyce.so` and related shared libraries
- Uses `$HOME/XyceLibs/Serial` as Trilinos `ARCHDIR` so `teuchoscore` and related Trilinos libraries are found

**Manual build (alternative):**

```bash
mkdir xyce_build && cd xyce_build

/path/to/Xyce/configure \
    CXXFLAGS="-O3 -fPIC" \
    ARCHDIR=$HOME/XyceInstall/Serial \
    --enable-shared \
    --enable-xyce-shareable \
    --enable-stokhos \
    --enable-amesos2 \
    --prefix=$HOME/XyceInstall/Serial

make -j$(nproc) ADMS_CXXFLAGS="-O1"
make install
```

## Step 3: Set Environment Variables

For runtime shared library loading:

```bash
# Add to ~/.bashrc for persistence
export LD_LIBRARY_PATH=$HOME/XyceInstall/Serial/lib:$LD_LIBRARY_PATH
```

## Step 4: Build the XyceSolver Project

```bash
cd /path/to/XyceSolver
mkdir -p build && cd build

# Configure with Xyce paths
cmake \
    -DXYCE_ROOT=$HOME/XyceInstall/Serial \
    -DTRILINOS_ROOT=$HOME/XyceLibs/Serial \
    ..

# Build
make -j$(nproc)
```

**Expected output during configuration:**

```
-- ================================
-- Project: XyceSolver
-- Build type: Release
-- C++ Standard: 14
-- Xyce Include: /home/user/XyceInstall/Serial/include
-- Xyce Library: /home/user/XyceInstall/Serial/lib/libxyce.so
-- Xyce Shared: ON
-- ✓ Xyce support: ENABLED
--   Runtime: export LD_LIBRARY_PATH=/home/user/XyceInstall/Serial/lib:$LD_LIBRARY_PATH
-- ================================
```

## Step 5: Run the Examples

```bash
# Run built-in examples
./XyceSolver

# Run with a netlist file
./XyceSolver ../assets/xyce_cir/cs_amplifier.cir
```

## Build Options

### Static vs Shared Libraries

If you prefer **static linking** (larger binary, no runtime dependencies):

```bash
./scripts/build_trilinos.sh /path/to/Trilinos $HOME/XyceLibs/Serial static
./scripts/build_xyce.sh /path/to/Xyce $HOME/XyceInstall/Serial static $HOME/XyceLibs/Serial

# Configure the project against the installed package
cmake \
    -DXYCE_ROOT=$HOME/XyceInstall/Serial \
    -DTRILINOS_ROOT=$HOME/XyceLibs/Serial \
    -DXYCE_LINK_STATIC=ON \
    ..
```

### Parallel Build (MPI)

For parallel simulation support:

```bash
# Install MPI
sudo apt-get install libopenmpi-dev openmpi-bin

# Build Trilinos with MPI
cmake ... -DTPL_ENABLE_MPI=ON -DCMAKE_C_COMPILER=mpicc -DCMAKE_CXX_COMPILER=mpicxx ...

# Build Xyce with MPI
/path/to/Xyce/configure \
    CXX=mpicxx CC=mpicc F77=mpif77 \
    --enable-mpi \
    --enable-shared \
    ...
```

## Troubleshooting

### "Xyce library not found" during CMake

**Solution:** Verify the installation path and ensure libraries exist:

```bash
ls -la $HOME/XyceInstall/Serial/lib/libxyce*
```

If missing, rebuild Xyce with the scripts.

### Static link failures

If the final link fails with unresolved Trilinos symbols, verify that both Xyce and Trilinos were built with `static` mode and that the project was configured with `-DXYCE_LINK_STATIC=ON`.

### Shared library loading error at runtime

**Error:** `error while loading shared libraries: libxyce.so`

**Solution:** Set `LD_LIBRARY_PATH`:

```bash
export LD_LIBRARY_PATH=$HOME/XyceInstall/Serial/lib:$LD_LIBRARY_PATH
```

### Build fails in ADMS module

**Solution:** The ADMS module can be memory-intensive. Build it with reduced optimization:

```bash
make -j1 ADMS_CXXFLAGS="-O1"
```

### Verilog-A plugin tooling missing (`buildxyceplugin` not found)

If `buildxyceplugin` is missing after install, verify:
- Xyce was built with `--enable-shared` and `--enable-xyce-shareable`
- ADMS toolchain is available (`admsXml` in `PATH`)
- install step completed successfully (`make install`)

Quick checks:

```bash
command -v admsXml
command -v buildxyceplugin
Xyce -h | grep -i plugin
```

### Batch JSON plugin configuration

`XyceSolver --batch` supports plugin paths at two levels:
- root-level `plugin_paths`: defaults used by every job
- per-job `plugin_paths`: optional override for that specific job

Example file:
- `assets/xyce_cir/batch_plugin_example.json`

Run:

```bash
./XyceSolver --batch ../assets/xyce_cir/batch_plugin_example.json
```

Before running, replace placeholder `.so` paths with real plugin outputs from `buildxyceplugin`.

### Trilinos version mismatch

Xyce requires **Trilinos v12.12.1** specifically. Newer versions may not be compatible.

## Project Structure

```
XyceSolver/
├── scripts/
│   ├── build_trilinos.sh    # Trilinos build helper
│   └── build_xyce.sh        # Xyce build helper
├── include/
│   ├── main.h               # Main header
│   └── XyceSimulator.h      # Xyce wrapper class
├── src/
│   ├── main.cpp             # Main entry point with examples
│   └── XyceSimulator.cpp    # Xyce wrapper implementation
├── assets/xyce_cir/         # Example netlist files
└── CMakeLists.txt           # Build configuration
```

## Using XyceSimulator API

The `XyceSolver::XyceSimulator` class provides a simplified interface to Xyce:

```cpp
#include "XyceSimulator.h"

// Create simulator
XyceSolver::XyceSimulator sim(/*verbose=*/true);

// Load netlist from string
sim.loadNetlistFromString(netlist_content);

// Or load from file
sim.loadNetlistFromFile("circuit.cir");

// Set options
sim.setOption("TEMP", "27");
sim.setOption("RELTOL", "1e-6");

// Run simulation
auto result = sim.run();

if (result.success) {
    std::cout << "Simulation succeeded!\n";
} else {
    std::cerr << "Error: " << result.error_message << "\n";
}
```

## Next Steps

1. Experiment with the example netlists in `assets/xyce_cir/`
2. Create your own SPICE netlists
3. Add custom device models using the `.model` directive
4. Explore Xyce's analysis options (`.TRAN`, `.AC`, `.DC`, `.NOISE`)

## References

- [Xyce Official Website](https://xyce.sandia.gov/)
- [Xyce Users Guide](https://xyce.sandia.gov/documentation.html)
- [Xyce GitHub Repository](https://github.com/Xyce/Xyce)
- [Trilinos Website](https://trilinos.github.io/)
