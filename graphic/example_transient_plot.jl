#!/usr/bin/env julia

"""
    example_transient_plot.jl

Example script to plot transient analysis results from Xyce simulation.

Usage:
    julia example_transient_plot.jl [csv_file]

If csv_file is not provided, uses "amplifier_results.csv" by default.
"""

using Plots
using Statistics

gr()  # Use GR backend for better performance

# Include our custom modules
include("data_reader.jl")
include("plot_transient.jl")

# Parse command line arguments
csv_file = length(ARGS) > 0 ? ARGS[1] : "amplifier_results.csv"

println("="^60)
println("Transient Analysis Plotting Script")
println("="^60)

# Check if file exists
if !isfile(csv_file)
    @warn "CSV file not found: $csv_file"
    println("\nAvailable CSV files in current directory:")
    for file in filter(f -> endswith(f, ".csv"), readdir())
        println("  - $file")
    end
    exit(1)
end

# Read and display data summary
data = read_simulation_data(csv_file)
println("\nLoaded simulation data:")
print_data_summary(data)

# Plot all voltages
output_plot = "transient_all_voltages.png"
println("Generating plot: $output_plot")

plot_transient_voltages(csv_file, 
                       output_file=output_plot,
                       title="Transient Analysis - All Nodes")

# Plot specific nodes if they exist
signal_names = get_signal_names(data)
println("\nAvailable signals: $signal_names")

# Example: Plot specific nodes (modify these based on your data)
if "V(out)" in signal_names && "V(in)" in signal_names
    output_specific = "transient_input_output.png"
    println("Generating plot: $output_specific")
    
    plot_transient_voltages(csv_file,
                           nodes=["V(in)", "V(out)"],
                           output_file=output_specific,
                           title="Input vs Output Waveform",
                           xlabel="Time (s)",
                           ylabel="Voltage (V)")
end

println("\n" * "="^60)
println("Plotting complete!")
println("="^60)
