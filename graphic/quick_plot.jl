#!/usr/bin/env julia

"""
    quick_plot.jl

Quick and dirty plotting script - automatically plots all available data.

Usage:
    julia quick_plot.jl [csv_file1] [csv_file2] ...

Examples:
    julia quick_plot.jl amplifier_results.csv
    julia quick_plot.jl results1.csv results2.csv results3.csv
    julia quick_plot.jl  # plots all CSV files in current directory
"""

using Plots
gr()

include("data_reader.jl")

function main()
    println("="^70)
    println("Quick Plot Script - Auto-plot all simulation data")
    println("="^70)
    
    # Get CSV files
    csv_files = String[]
    
    if length(ARGS) > 0
        csv_files = collect(ARGS)
    else
        # Auto-detect CSV files
        csv_files = filter(f -> endswith(f, ".csv"), readdir())
        if isempty(csv_files)
            println("No CSV files found in current directory.")
            println("Usage: julia quick_plot.jl [file1.csv] [file2.csv] ...")
            exit(1)
        end
    end
    
    println("\nFound $(length(csv_files)) CSV file(s):")
    for (i, file) in enumerate(csv_files)
        println("  $i. $file")
    end
    
    # Process each file
    for (idx, csv_file) in enumerate(csv_files)
        println("\n" * "="^70)
        println("Processing file $idx/$length(csv_files): $csv_file")
        println("="^70)
        
        # Check if file exists
        if !isfile(csv_file)
            @warn "File not found: $csv_file - skipping"
            continue
        end
        
        try
            # Read data
            data = read_simulation_data(csv_file)
            signals = get_signal_names(data)
            
            println("  Signals: $(length(signals))")
            println("  Samples: $(nrow(data))")
            
            # Determine plot type based on data
            # If first column looks like time (small values, monotonically increasing)
            first_col = data[:, 1]
            is_transient = true
            
            if length(first_col) > 1
                for i in 2:min(10, length(first_col))
                    if first_col[i] < first_col[i-1]
                        is_transient = false
                        break
                    end
                end
            else
                is_transient = false
            end
            
            # Generate output filename
            base_name = replace(csv_file, ".csv" => "")
            
            if is_transient && length(signals) > 1
                # Transient analysis plot
                println("  Detected: Transient analysis")
                
                time = get_time_vector(data)
                
                p = plot(xlabel="Time (s)", 
                        ylabel="Voltage (V)",
                        title="$base_name - Transient Analysis",
                        grid=true, 
                        legend=:best,
                        linewidth=2)
                
                # Plot all voltage signals
                for signal in signals[2:end]
                    plot!(p, time, data[:, Symbol(signal)], label=signal)
                end
                
                output_file = base_name * "_transient.png"
                savefig(p, output_file)
                println("  ✓ Plot saved: $output_file")
                
            else
                # Generic plot (could be AC, DC, or other)
                println("  Detected: Generic analysis")
                
                if length(signals) == 1
                    # Single column - just plot it
                    p = histogram(data[:, 1],
                                 xlabel="Value",
                                 ylabel="Count",
                                 title="$base_name",
                                 grid=true)
                    
                    output_file = base_name * "_histogram.png"
                    savefig(p, output_file)
                    println("  ✓ Histogram saved: $output_file")
                    
                else
                    # Multiple columns
                    x_col = data[:, 1]
                    
                    p = plot(xlabel=signals[1],
                            ylabel="Value",
                            title="$base_name",
                            grid=true,
                            legend=:best,
                            linewidth=2)
                    
                    for signal in signals[2:end]
                        plot!(p, x_col, data[:, Symbol(signal)], label=signal)
                    end
                    
                    output_file = base_name * "_plot.png"
                    savefig(p, output_file)
                    println("  ✓ Plot saved: $output_file")
                end
            end
            
        catch e
            @warn "Failed to process $csv_file: $e"
            continue
        end
    end
    
    println("\n" * "="^70)
    println("Done! Generated $(length(csv_files)) plot(s)")
    println("="^70)
end

# Run main function
main()
