"""
    plot_transient.jl

Plotting functions for transient analysis results from Xyce simulations.
"""

using Plots
using DataFrames
include("data_reader.jl")

"""
    plot_transient_voltages(csv_file::AbstractString; 
                           nodes::Vector{String}=String[],
                           output_file::AbstractString="",
                           title::AbstractString="Transient Analysis",
                           xlabel::AbstractString="Time (s)",
                           ylabel::AbstractString="Voltage (V)")

Plot voltage waveforms from transient analysis.

# Arguments
- `csv_file`: Path to CSV file with simulation results
- `nodes`: List of node names to plot (default: all except first column)
- `output_file`: Output file path (default: show interactively)
- `title`: Plot title
- `xlabel`: X-axis label
- `ylabel`: Y-axis label

# Example
```julia
plot_transient_voltages("amplifier_results.csv", 
                       nodes=["V(out)", "V(in)"],
                       output_file="amplifier_waveform.png")
```
"""
function plot_transient_voltages(csv_file::AbstractString; 
                                nodes::Vector{String}=String[],
                                output_file::AbstractString="",
                                title::AbstractString="Transient Analysis",
                                xlabel::AbstractString="Time (s)",
                                ylabel::AbstractString="Voltage (V)")
    # Read data
    data = read_simulation_data(csv_file)
    time = get_time_vector(data)
    
    # Determine which nodes to plot.
    if isempty(nodes)
        nodes = get_plot_signals(data)
    end

    if isempty(nodes)
        error("No plottable transient signals found in $csv_file")
    end
    
    # Create plot
    p = plot(time, data[:, Symbol(nodes[1])], 
             label=nodes[1],
             linewidth=2,
             xlabel=xlabel,
             ylabel=ylabel,
             title=title,
             grid=true,
             legend=:best)
    
    # Add remaining nodes
    for node in nodes[2:end]
        plot!(p, time, data[:, Symbol(node)], 
              label=node,
              linewidth=2)
    end
    
    # Save or display
    if !isempty(output_file)
        savefig(p, output_file)
        println("Plot saved to: $output_file")
    else
        display(p)
    end
    
    return p
end

"""
    plot_transient_comparison(csv_files::Vector{String}, 
                             labels::Vector{String},
                             node::AbstractString;
                             output_file::AbstractString="",
                             title::AbstractString="Comparison",
                             xlabel::AbstractString="Time (s)",
                             ylabel::AbstractString="Voltage (V)")

Compare the same node across multiple simulation results.

# Arguments
- `csv_files`: Vector of CSV file paths
- `labels`: Labels for each simulation
- `node`: Node name to compare
- `output_file`: Output file path
- `title`: Plot title
- `xlabel`: X-axis label
- `ylabel`: Y-axis label
"""
function plot_transient_comparison(csv_files::Vector{String}, 
                                  labels::Vector{String},
                                  node::AbstractString;
                                  output_file::AbstractString="",
                                  title::AbstractString="Comparison",
                                  xlabel::AbstractString="Time (s)",
                                  ylabel::AbstractString="Voltage (V)")
    
    if length(csv_files) != length(labels)
        error("Number of CSV files must match number of labels")
    end
    
    p = plot(xlabel=xlabel, ylabel=ylabel, title=title, 
             grid=true, legend=:best, linewidth=2)
    
    for (csv_file, label) in zip(csv_files, labels)
        data = read_simulation_data(csv_file)
        time = get_time_vector(data)
        voltage = get_voltage(data, node)
        
        plot!(p, time, voltage, label=label)
    end
    
    if !isempty(output_file)
        savefig(p, output_file)
        println("Plot saved to: $output_file")
    else
        display(p)
    end
    
    return p
end

"""
    plot_multiple_nodes(csv_file::AbstractString, 
                       node_groups::Vector{Vector{String}};
                       output_file::AbstractString="",
                       title::AbstractString="Multiple Nodes",
                       xlabel::AbstractString="Time (s)",
                       ylabel::AbstractString="Voltage (V)")

Create subplots for different groups of nodes.

# Arguments
- `csv_file`: Path to CSV file
- `node_groups`: Vector of node groups (each group gets a subplot)
- `output_file`: Output file path
- `title`: Overall title
- `xlabel`: X-axis label
- `ylabel`: Y-axis label
"""
function plot_multiple_nodes(csv_file::AbstractString, 
                            node_groups::Vector{Vector{String}};
                            output_file::AbstractString="",
                            title::AbstractString="Multiple Nodes",
                            xlabel::AbstractString="Time (s)",
                            ylabel::AbstractString="Voltage (V)")
    
    data = read_simulation_data(csv_file)
    time = get_time_vector(data)
    
    n_groups = length(node_groups)
    
    # Create layout
    n_cols = ceil(Int, sqrt(n_groups))
    n_rows = ceil(Int, n_groups / n_cols)
    
    p = plot(layout=(n_rows, n_cols), size=(300*n_cols, 250*n_rows))
    
    for (i, nodes) in enumerate(node_groups)
        subplot_title = join(nodes, ", ")
        
        plot!(p[i], time, data[:, Symbol(nodes[1])], 
              label=nodes[1], linewidth=2,
              title=nodes[1],
              xlabel=xlabel, ylabel=ylabel,
              grid=true, legend=:best)
        
        for node in nodes[2:end]
            plot!(p[i], time, data[:, Symbol(node)], 
                  label=node, linewidth=2)
        end
    end
    
    if !isempty(output_file)
        savefig(p, output_file)
        println("Plot saved to: $output_file")
    else
        display(p)
    end
    
    return p
end

function plot_iv_characteristic(csv_file::AbstractString;
                                voltage_col::AbstractString="",
                                voltage_minus_col::AbstractString="",
                                current_col::AbstractString="",
                                output_file::AbstractString="",
                                title::AbstractString="I-V Characteristic",
                                cycle_overlay::Bool=true,
                                invert_current::Bool=true,
                                last_cycle_only::Bool=false,
                                cycle_selection::Symbol=:all)
    data = read_simulation_data(csv_file)

    resolved_voltage_col = voltage_col
    resolved_voltage_minus_col = voltage_minus_col
    resolved_current_col = current_col

    if isempty(resolved_voltage_col)
        # Prefer the memristor voltage drop V(in)-V(out) if available.
        in_col = _find_column_name(data, ["V(IN)", "V(INPUT)", "VIN", "V(N001)"])
        out_col = _find_column_name(data, ["V(OUT)", "V(OUTPUT)"])
        if !isempty(in_col) && !isempty(out_col)
            resolved_voltage_col = in_col
            resolved_voltage_minus_col = out_col
        else
            resolved_voltage_col = _find_column_name(data, ["V(IN,OUT)", "V(IN-OUT)", "V(IN)", "V(INPUT)", "V(N001)", "V(OUT)", "V(OUTPUT)"])
        end
    else
        resolved_voltage_col = _find_column_name(data, [resolved_voltage_col])
        if !isempty(resolved_voltage_minus_col)
            resolved_voltage_minus_col = _find_column_name(data, [resolved_voltage_minus_col])
        end
    end

    if isempty(resolved_current_col)
        resolved_current_col = _find_column_name(data, ["I(VSRC)", "I(VIN)", "I(V1)", "I(V)"])
    else
        resolved_current_col = _find_column_name(data, [resolved_current_col])
    end

    if isempty(resolved_voltage_col)
        error("Voltage column not found. Available: $(names(data))")
    end
    if isempty(resolved_current_col)
        error("Current column not found. Available: $(names(data))")
    end

    v = Float64.(data[:, Symbol(resolved_voltage_col)])
    if !isempty(resolved_voltage_minus_col)
        v .-= Float64.(data[:, Symbol(resolved_voltage_minus_col)])
    end

    i = Float64.(data[:, Symbol(resolved_current_col)])
    if invert_current
        i = .-i
    end

    selected_cycle = cycle_selection
    if last_cycle_only
        selected_cycle = :last
    end

    if selected_cycle != :all
        # Extract one full cycle using upward zero crossings on voltage.
        crossing_starts = Int[]
        for k in 1:(length(v) - 1)
            if v[k] <= 0.0 && v[k + 1] > 0.0
                push!(crossing_starts, k + 1)
            end
        end

        if length(crossing_starts) >= 2
            if selected_cycle == :first
                i0 = crossing_starts[1]
                i1 = crossing_starts[2] - 1
                v = v[i0:i1]
                i = i[i0:i1]
            elseif selected_cycle == :last
                i0 = crossing_starts[end - 1]
                i1 = crossing_starts[end] - 1
                v = v[i0:i1]
                i = i[i0:i1]
            end
        end
    end
    
    # Color by time to show loop direction
    n = length(v)
    
    if cycle_overlay
        # Split into cycles for overlay coloring
        p = plot(v, i,
                 line_z=1:n,
                 color=:plasma,
                 colorbar=false,
                 xlabel="Voltage (V)",
                 ylabel="Current (A)",
                 title=title,
                 linewidth=1.5,
                 label="",
                 grid=true)
        # Mark origin — hysteresis loop must pass through (0,0)
        scatter!(p, [0.0], [0.0], color=:red, markersize=5, label="origin")
    else
        p = plot(v, i,
                 xlabel="Voltage (V)",
                 ylabel="Current (A)",
                 title=title,
                 linewidth=1.5,
                 label="I-V",
                 grid=true)
    end
    
    if !isempty(output_file)
        savefig(p, output_file)
        println("I-V plot saved to: $output_file")
    else
        display(p)
    end
    
    return p
end

# Export functions
export plot_transient_voltages, plot_iv_characteristic, plot_transient_comparison, plot_multiple_nodes
