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

# Export functions
export plot_transient_voltages, plot_transient_comparison, plot_multiple_nodes
