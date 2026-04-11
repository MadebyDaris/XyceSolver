# Julia Plotting Scripts for Xyce Simulation Results

This directory contains Julia scripts for reading and visualizing simulation data exported from the C++ Xyce simulator.

## Overview

The workflow is:
1. **Run C++ simulation** → generates `.prn` files (Xyce native format)
2. **Export to CSV** → C++ code exports to `.csv` files
3. **Plot with Julia** → Julia scripts read CSV and generate publication-quality figures

## Directory Structure

```
graphic/
├── data_reader.jl           # CSV data reading utilities
├── plot_transient.jl        # Transient analysis plotting functions
├── plot_ac_analysis.jl      # AC/frequency analysis plotting functions
├── example_transient_plot.jl # Example: plot transient results
├── example_ac_plot.jl       # Example: plot AC analysis results
└── README.md                # This file
```

## Prerequisites

Install required Julia packages:

```julia
using Pkg
Pkg.add(["Plots", "DataFrames", "CSV", "GR"])
```

Or use this directory as a Julia project (recommended):

```bash
cd graphic/
julia --project=. -e 'using Pkg; Pkg.instantiate()'
```

## Quick Start

### 1. Run Simulation (C++)

```bash
# From build directory
./XyceSolver assets/xyce_cir/rc_filter_transient.cir

# This will generate:
# - rc_filter_transient_output.prn (Xyce native format)
# - circuit_results.csv (CSV format for Julia)
```

### 2. Plot Transient Results (Julia)

```bash
cd graphic/

# Plot amplifier transient results
julia example_transient_plot.jl ../amplifier_results.csv

# Or plot RC filter results
julia example_transient_plot.jl ../circuit_results.csv
```

### 2b. Use Structured Batch Runner

`graphic.jl` now supports multiple CSV inputs and writes plots to a dedicated output folder:

```bash
cd graphic/
julia --project=. graphic.jl --outdir=../build/plots ../build/rc_filter_transient_results.csv ../build/programmatic_circuit_ac_results.csv
```

Behavior:
- Detects transient vs AC by column names (`TIME`, `FREQ`, etc.)
- Transient: creates all-signals and signal-pair plots
- Transient: also creates current-only traces (`*_transient_current.png`) when `I(...)` columns exist
- AC: creates Bode and frequency-response plots
- Unknown: attempts both plot families

Input handling:
- You can pass one or more `.prn`/`.csv` files
- You can pass a directory (all `.prn`/`.csv` files in that directory are processed)
- If you pass a netlist (`.cir`), the script tries to discover nearby generated outputs and errors with guidance if none are found

### 3. Plot AC Analysis Results (Julia)

```bash
cd graphic/

# Plot AC/Bode results
julia example_ac_plot.jl ../rc_filter_ac.csv
```

## Available Functions

### Data Reading (`data_reader.jl`)

```julia
# Read simulation data
data = read_simulation_data("results.csv")

# Get signal names
signals = get_signal_names(data)

# Get time vector
time = get_time_vector(data)

# Get voltage for specific node
voltage = get_voltage(data, "V(out)")

# Print data summary
print_data_summary(data)
```

### Transient Plotting (`plot_transient.jl`)

```julia
# Plot all voltages
plot_transient_voltages("results.csv", 
                       output_file="transient.png")

# Plot specific nodes
plot_transient_voltages("results.csv",
                       nodes=["V(in)", "V(out)"],
                       output_file="comparison.png")

# Compare multiple simulations
plot_transient_comparison(["sim1.csv", "sim2.csv"],
                         ["Case 1", "Case 2"],
                         "V(out)",
                         output_file="comparison.png")

# Multiple subplots
plot_multiple_nodes("results.csv",
                   [["V(in)"], ["V(out)", "V(node1)"]],
                   output_file="multi.png")
```

### AC Analysis Plotting (`plot_ac_analysis.jl`)

```julia
# Create Bode plot
plot_bode("ac_results.csv",
         node="V(output)",
         output_file="bode.png")

# Plot frequency response
plot_frequency_response("ac_results.csv",
                       output_file="freq_resp.png")

# Compare multiple AC analyses
plot_ac_comparison(["ac1.csv", "ac2.csv"],
                   ["Circuit 1", "Circuit 2"],
                   "V(out)",
                   output_file="ac_comparison.png")
```

## Customization

All plotting functions accept standard Plots.jl keyword arguments:

- `title::String` - Plot title
- `xlabel::String` - X-axis label  
- `ylabel::String` - Y-axis label
- `linewidth::Int` - Line width
- `legend::Symbol` - Legend position (`:best`, `:topright`, etc.)
- `size::Tuple` - Figure size `(width, height)`

### Example: Custom Styling

```julia
plot_transient_voltages("results.csv",
                       nodes=["V(out)"],
                       output_file="custom.png",
                       title="My Custom Plot",
                       xlabel="Time (milliseconds)",
                       ylabel="Voltage (mV)",
                       linewidth=3)
```

## Output Formats

Supported output formats (determined by file extension):
- PNG: `output_file="plot.png"`
- PDF: `output_file="plot.pdf"`
- SVG: `output_file="plot.svg"`
- EPS: `output_file="plot.eps"`

## Advanced Usage

### Custom Plot Script

Create your own script by combining functions:

```julia
#!/usr/bin/env julia

using Plots
gr()

include("data_reader.jl")
include("plot_transient.jl")

# Read data
data = read_simulation_data("../my_simulation.csv")

# Create custom plot
p = plot(get_time_vector(data), 
         get_voltage(data, "V(out)"),
         label="Output",
         linewidth=2,
         xlabel="Time (s)",
         ylabel="Voltage (V)",
         title="My Simulation")

# Save
savefig(p, "my_plot.png")
```

### Batch Processing

Process multiple CSV files:

```julia
csv_files = filter(f -> endswith(f, ".csv"), readdir())

for csv_file in csv_files
    output_name = replace(csv_file, ".csv" => ".png")
    plot_transient_voltages(csv_file, output_file=output_name)
end
```

## Troubleshooting

### Issue: "CSV file not found"
- Make sure the C++ simulation has run successfully
- Check that CSV files were exported (look for `.csv` files)
- Verify file paths are correct

### Issue: "Node not found in data"
- Use `get_signal_names(data)` to see available signals
- Signal names must match exactly (case-sensitive)

### Issue: Plots not displaying
- Make sure you have a Plots backend installed (e.g., `GR.jl`)
- Try: `using Pkg; Pkg.add("GR")`

## Integration with C++ Code

The C++ code automatically exports CSV files. In your C++ code:

```cpp
// Run simulation
auto result = sim.run();

// Export to CSV
if (result.success) {
    sim.exportToCSV("", "my_results.csv");
}
```

Then plot in Julia:

```julia
include("graphic/plot_transient.jl")
plot_transient_voltages("my_results.csv", output_file="my_plot.png")
```

## License

These scripts are part of the XyceSolver project for Xyce simulation study.
