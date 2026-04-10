# Simulation Output and Julia Plotting Guide

This guide explains how to export simulation results and generate publication-quality plots using Julia.

## Overview

The complete workflow is:

```
C++ Simulation (Xyce) → .prn files → CSV export → Julia plotting → Figures
```

## Part 1: C++ Simulation Output

### Running Simulations

```bash
# Build the project
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)

# Run simulation with circuit file
./XyceSolver ../assets/xyce_cir/rc_filter_transient.cir
```

### Output Methods

The `XyceSimulator` class provides several output methods:

#### Method 1: Basic run() with automatic export

```cpp
XyceSolver::XyceSimulator sim(/*verbose=*/true);
sim.loadNetlistFromFile("circuit.cir");
sim.setOutputFileSuffix("_results");

auto result = sim.run();

if (result.success) {
    // Export to CSV for Julia
    sim.exportToCSV("", "my_results.csv");
}
```

#### Method 2: Run with specific output file

```cpp
std::string output_file = "simulation_output.prn";
auto result = sim.run_output(output_file);

if (result.success) {
    // Export the .prn file to CSV
    sim.exportToCSV(output_file, "results.csv");
}
```

### Available Output Functions

#### `exportToCSV(prn_file, csv_file)`

Export Xyce's .prn output to CSV format.

```cpp
// Auto-detect .prn file
sim.exportToCSV("", "output.csv");

// Specify .prn file explicitly
sim.exportToCSV("simulation.prn", "output.csv");
```

**Parameters:**
- `prn_file`: Path to .prn file (empty string = auto-detect)
- `csv_file`: Path to output CSV file

**Returns:** `true` if successful, `false` otherwise

#### `getPrnFilePath()`

Get the path to the last generated .prn file.

```cpp
std::string prn_path = sim.getPrnFilePath();
std::cout << "Output file: " << prn_path << std::endl;
```

#### `setOutputFileSuffix(suffix)`

Set suffix for Xyce's native output file name.

```cpp
sim.setOutputFileSuffix("_my_sim");
// Output will be: circuit_name_my_sim.prn
```

### CSV Format

The exported CSV files have the following structure:

```
time,V(input),V(output),I(R1)
0.0,0.0,0.0,0.0
1e-06,0.1,0.05,0.0001
2e-06,0.2,0.1,0.0002
...
```

- First column: Time (for transient) or Frequency (for AC)
- Remaining columns: Node voltages, currents, etc.
- Column names match Xyce's output format

## Part 2: Julia Plotting

### Installation

Install required Julia packages:

```julia
using Pkg
Pkg.add(["Plots", "DataFrames", "CSV", "GR"])
```

### Quick Start

#### Option 1: Quick plot (automatic)

```bash
cd graphic/
julia quick_plot.jl ../circuit_results.csv
```

This automatically detects the analysis type and creates appropriate plots.

#### Option 2: Use example scripts

```bash
# For transient analysis
julia example_transient_plot.jl ../amplifier_results.csv

# For AC analysis
julia example_ac_plot.jl ../rc_filter_ac.csv
```

#### Option 3: Create custom script

```julia
#!/usr/bin/env julia

using Plots
gr()

include("data_reader.jl")
include("plot_transient.jl")

# Read data
data = read_simulation_data("../my_results.csv")

# Plot specific nodes
plot_transient_voltages("../my_results.csv",
                       nodes=["V(in)", "V(out)"],
                       output_file="my_plot.png",
                       title="My Circuit Response")
```

### Plotting Functions

#### Data Reading

```julia
# Load CSV data
data = read_simulation_data("results.csv")

# Get metadata
signals = get_signal_names(data)
time = get_time_vector(data)
voltage = get_voltage(data, "V(out)")

# Print summary
print_data_summary(data)
```

#### Transient Analysis Plots

```julia
# Plot all voltages
plot_transient_voltages("results.csv",
                       output_file="transient.png")

# Plot specific nodes
plot_transient_voltages("results.csv",
                       nodes=["V(in)", "V(out)"],
                       output_file="waveforms.png")

# Compare multiple simulations
plot_transient_comparison(["sim1.csv", "sim2.csv"],
                         ["Case 1", "Case 2"],
                         "V(out)",
                         output_file="comparison.png")

# Create subplots
plot_multiple_nodes("results.csv",
                   [["V(in)"], ["V(out)", "V(node1)"]],
                   output_file="subplots.png")
```

#### AC Analysis (Bode) Plots

```julia
# Create Bode plot (magnitude + phase)
plot_bode("ac_results.csv",
         node="V(output)",
         output_file="bode.png")

# Plot frequency response
plot_frequency_response("ac_results.csv",
                       output_file="freq_resp.png")

# Compare multiple AC analyses
plot_ac_comparison(["ac1.csv", "ac2.csv"],
                   ["Filter 1", "Filter 2"],
                   "V(out)",
                   output_file="ac_comparison.png")
```

### Customization

All plotting functions accept Plots.jl keyword arguments:

```julia
plot_transient_voltages("results.csv",
                       output_file="custom.png",
                       title="Custom Title",
                       xlabel="Time (ms)",
                       ylabel="Voltage (V)",
                       linewidth=3,
                       legend=:topright)
```

### Output Formats

Specify output format by file extension:

- PNG: `output_file="plot.png"` (raster)
- PDF: `output_file="plot.pdf"` (vector, recommended for papers)
- SVG: `output_file="plot.svg"` (vector, web-friendly)
- EPS: `output_file="plot.eps"` (vector, LaTeX)

## Examples

### Example 1: RC Filter Transient Response

**C++ Code:**
```cpp
XyceSolver::XyceSimulator sim(true);
sim.loadNetlistFromFile("rc_filter_transient.cir");
sim.setOutputFileSuffix("_transient");

auto result = sim.run();
if (result.success) {
    sim.exportToCSV("", "rc_transient.csv");
}
```

**Julia Code:**
```julia
include("graphic/plot_transient.jl")

plot_transient_voltages("rc_transient.csv",
                       nodes=["V(input)", "V(output)"],
                       output_file="rc_step_response.png",
                       title="RC Filter Step Response",
                       xlabel="Time (s)",
                       ylabel="Voltage (V)")
```

### Example 2: RC Filter Frequency Response

**C++ Code:**
```cpp
XyceSolver::XyceSimulator sim(true);
sim.loadNetlistFromFile("rc_filter_ac.cir");
sim.setOutputFileSuffix("_ac");

auto result = sim.run();
if (result.success) {
    sim.exportToCSV("", "rc_ac.csv");
}
```

**Julia Code:**
```julia
include("graphic/plot_ac_analysis.jl")

plot_bode("rc_ac.csv",
         node="V(output)",
         output_file="rc_bode.png",
         title="RC Low-Pass Filter Bode Plot")
```

### Example 3: Parameter Sweep Comparison

Run multiple simulations with different parameters:

**C++ Code:**
```cpp
std::vector<double> resistances = {1e3, 2e3, 5e3};

for (size_t i = 0; i < resistances.size(); ++i) {
    std::string netlist = R"(
Vin input 0 AC 1
R1 input output )" + std::to_string(resistances[i]) + R"(
C1 output 0 1u
.AC DEC 10 1 1MEG
.PRINT AC V(output) VP(output)
.END
)";
    
    XyceSolver::XyceSimulator sim(true);
    sim.loadNetlistFromString(netlist);
    sim.setOutputFileSuffix("_r" + std::to_string(i));
    
    auto result = sim.run();
    if (result.success) {
        sim.exportToCSV("", "rc_ac_r" + std::to_string(i) + ".csv");
    }
}
```

**Julia Code:**
```julia
include("graphic/plot_ac_analysis.jl")

csv_files = ["rc_ac_r0.csv", "rc_ac_r1.csv", "rc_ac_r2.csv"]
labels = ["R=1kΩ", "R=2kΩ", "R=5kΩ"]

plot_ac_comparison(csv_files, labels, "V(output)",
                  output_file="rc_comparison.png",
                  title="RC Filter - Different R Values")
```

## Troubleshooting

### Problem: No CSV files generated

**Solution:**
1. Check that Xyce is properly installed and linked
2. Verify simulation ran successfully (look for "completed successfully" message)
3. Check that `.prn` files were created by Xyce
4. Ensure `exportToCSV()` is called after `run()`

### Problem: Julia package errors

**Solution:**
```julia
# Reset and reinstall packages
using Pkg
Pkg.rm("Plots")
Pkg.add("Plots")
Pkg.build("Plots")

# Check installation
Pkg.status()
```

### Problem: Node names don't match

**Solution:**
```julia
# Check available signals
data = read_simulation_data("results.csv")
println(get_signal_names(data))

# Use exact names from output
plot_transient_voltages("results.csv",
                       nodes=["V(out)", "V(in)"])  # Match exactly!
```

### Problem: Plots not showing

**Solution:**
```julia
# Try different backend
using Plots
plotly()  # Instead of gr()

# Or save to file instead of displaying
savefig(p, "output.png")
```

## Best Practices

1. **Use descriptive file names:**
   - `rc_filter_transient_R1k.csv` instead of `results.csv`
   - `rc_filter_bode.pdf` instead of `plot.png`

2. **Organize output files:**
   ```
   results/
   ├── transient/
   │   ├── rc_step.csv
   │   └── rc_step.png
   ├── ac/
   │   ├── rc_bode.csv
   │   └── rc_bode.pdf
   └── dc/
       └── ...
   ```

3. **Use vector formats for publications:**
   - PDF or SVG for papers/reports
   - PNG for quick previews

4. **Batch process multiple files:**
   ```julia
   for csv_file in readdir("results/")
       if endswith(csv_file, ".csv")
           output = replace(csv_file, ".csv" => ".pdf")
           plot_transient_voltages(csv_file, output_file=output)
       end
   end
   ```

5. **Version control your plotting scripts** but not the generated CSV/PNG files

## API Reference

### C++ API

```cpp
class XyceSimulator {
    bool loadNetlistFromFile(const std::string& filepath);
    bool loadNetlistFromString(const std::string& netlist_content);
    void setOutputFileSuffix(const std::string& suffix);
    SimulationResult run();
    SimulationResult run_output(std::string output_file);
    bool exportToCSV(const std::string& prn_file, const std::string& csv_file);
    std::string getPrnFilePath() const;
};
```

### Julia API

```julia
# Data reading
read_simulation_data(csv_file::String) -> DataFrame
get_signal_names(data::DataFrame) -> Vector{String}
get_time_vector(data::DataFrame) -> Vector{Float64}
get_voltage(data::DataFrame, node_name::String) -> Vector{Float64}
print_data_summary(data::DataFrame)

# Transient plotting
plot_transient_voltages(csv_file; nodes, output_file, title, xlabel, ylabel)
plot_transient_comparison(csv_files, labels, node; output_file, title)
plot_multiple_nodes(csv_file, node_groups; output_file, title)

# AC plotting
plot_bode(csv_file; node, output_file, title)
plot_frequency_response(csv_file; nodes, output_file, title)
plot_ac_comparison(csv_files, labels, node; output_file, title)
```

## Additional Resources

- [Plots.jl Documentation](https://docs.juliaplots.org/)
- [DataFrames.jl Documentation](https://dataframes.juliadata.org/)
- [Xyce Reference Guide](https://xyce.sandia.gov/documentation/)
- Example circuits in `assets/xyce_cir/`
