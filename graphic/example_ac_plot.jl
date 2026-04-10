#!/usr/bin/env julia

"""
    example_ac_plot.jl

Example script to plot AC (frequency domain) analysis results from Xyce simulation.

Usage:
    julia example_ac_plot.jl [csv_file]

If csv_file is not provided, uses "rc_filter_ac.csv" by default.
"""

using Plots
gr()  # Use GR backend

# Include our custom modules
include("data_reader.jl")
include("plot_ac_analysis.jl")

# Parse command line arguments
csv_file = length(ARGS) > 0 ? ARGS[1] : "rc_filter_ac.csv"

println("="^60)
println("AC Analysis Plotting Script")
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

# Create Bode plot
output_bode = "bode_plot.png"
println("\nGenerating Bode plot: $output_bode")

signal_names = get_signal_names(data)
println("Available signals: $signal_names")

# Try to create Bode plot
try
    plot_bode(csv_file, 
             output_file=output_bode,
             title="Bode Plot - AC Analysis")
catch e
    @warn "Failed to create Bode plot: $e"
    println("Trying generic frequency response plot instead...")
    
    # Fallback to generic plot
    plot_frequency_response(csv_file,
                           output_file="frequency_response.png",
                           title="Frequency Response")
end

println("\n" * "="^60)
println("Plotting complete!")
println("="^60)
