"""
    plot_ac_analysis.jl

Plotting functions for AC (frequency domain) analysis results from Xyce simulations.
"""

using Plots
using DataFrames
include("data_reader.jl")

"""
    plot_bode(csv_file::AbstractString; 
             node::AbstractString="",
             output_file::AbstractString="",
             title::AbstractString="Bode Plot")

Create Bode plot (magnitude and phase) from AC analysis.

# Arguments
- `csv_file`: Path to CSV file with AC analysis results
- `node`: Node name to plot (default: first voltage node)
- `output_file`: Output file path (e.g., "bode.png" or "bode.pdf")
- `title`: Plot title

# Example
```julia
plot_bode("rc_filter_ac.csv", node="V(output)", output_file="bode_plot.png")
```
"""
function plot_bode(csv_file::AbstractString; 
                  node::AbstractString="",
                  output_file::AbstractString="",
                  title::AbstractString="Bode Plot")
    
    data = read_simulation_data(csv_file)
    
    freq = get_frequency_vector(data)
    
    # Find magnitude and phase columns
    all_nodes = get_plot_signals(data)

    if isempty(all_nodes)
        error("No AC signal columns found in $csv_file")
    end
    
    # Check if we have magnitude and phase data
    # Xyce typically outputs VDB (dB) and VP (phase) for AC
    mag_col = ""
    phase_col = ""
    
    for col in all_nodes
        if occursin("VDB", col) || occursin("MAG", col)
            mag_col = col
        elseif occursin("VP", col) || occursin("PHA", col)
            phase_col = col
        end
    end
    
    # If no VDB/VP found, assume the node itself is magnitude
    if isempty(mag_col)
        if !isempty(node) && (node in all_nodes)
            mag_col = node
        else
            mag_col = all_nodes[1]
        end
    end
    if isempty(phase_col)
        # Create dummy phase if not available
        phase_col = ""
    end
    
    # Create Bode plot with two subplots
    p1 = plot(freq, data[:, Symbol(mag_col)],
              xscale=:log10,
              label=mag_col,
              linewidth=2,
              xlabel="Frequency (Hz)",
              ylabel="Magnitude (dB)",
              title=title,
              grid=true,
              legend=:best)
    
    if !isempty(phase_col) && phase_col != mag_col
        p2 = plot(freq, data[:, Symbol(phase_col)],
                  xscale=:log10,
                  label=phase_col,
                  linewidth=2,
                  xlabel="Frequency (Hz)",
                  ylabel="Phase (deg)",
                  grid=true,
                  legend=:best)
        
        p = plot(p1, p2, layout=(2, 1), size=(800, 600))
    else
        p = p1
    end
    
    if !isempty(output_file)
        savefig(p, output_file)
        println("Bode plot saved to: $output_file")
    else
        display(p)
    end
    
    return p
end

"""
    plot_frequency_response(csv_file::AbstractString; 
                           nodes::Vector{String}=String[],
                           output_file::AbstractString="",
                           title::AbstractString="Frequency Response",
                           magnitude_only::Bool=false)

Plot frequency response for multiple nodes.

# Arguments
- `csv_file`: Path to CSV file
- `nodes`: List of nodes to plot
- `output_file`: Output file path
- `title`: Plot title
- `magnitude_only`: If true, only show magnitude
"""
function plot_frequency_response(csv_file::AbstractString; 
                                nodes::Vector{String}=String[],
                                output_file::AbstractString="",
                                title::AbstractString="Frequency Response",
                                magnitude_only::Bool=false)
    
    data = read_simulation_data(csv_file)
    freq = get_frequency_vector(data)
    
    all_nodes = get_plot_signals(data)
    if isempty(nodes)
        nodes = all_nodes
    end

    if isempty(nodes)
        error("No AC signal columns found in $csv_file")
    end
    
    if magnitude_only
        p = plot(xlabel="Frequency (Hz)", ylabel="Magnitude (dB)",
                 title=title, grid=true, legend=:best, linewidth=2,
                 xscale=:log10)
        
        for node in nodes
            plot!(p, freq, data[:, Symbol(node)], label=node)
        end
    else
        # Plot magnitude and phase separately
        p_mag = plot(xlabel="Frequency (Hz)", ylabel="Magnitude (dB)",
                     title=title, grid=true, legend=:best, linewidth=2,
                     xscale=:log10)
        
        phase_nodes = [n for n in nodes if occursin("VP", uppercase(n)) || occursin("PHA", uppercase(n))]
        mag_nodes = [n for n in nodes if !(n in phase_nodes)]

        if isempty(mag_nodes)
            mag_nodes = nodes
        end
        
        for node in mag_nodes
            plot!(p_mag, freq, data[:, Symbol(node)], label=node)
        end

        if isempty(phase_nodes)
            p = p_mag
        else
            p_phase = plot(xlabel="Frequency (Hz)", ylabel="Phase (deg)",
                           grid=true, legend=:best, linewidth=2,
                           xscale=:log10)
            for node in phase_nodes
                plot!(p_phase, freq, data[:, Symbol(node)], label=node)
            end
            p = plot(p_mag, p_phase, layout=(2, 1), size=(800, 600))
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

"""
    plot_ac_comparison(csv_files::Vector{String}, 
                      labels::Vector{String},
                      node::AbstractString;
                      output_file::AbstractString="",
                      title::AbstractString="AC Comparison")

Compare AC response across multiple simulations.
"""
function plot_ac_comparison(csv_files::Vector{String}, 
                           labels::Vector{String},
                           node::AbstractString;
                           output_file::AbstractString="",
                           title::AbstractString="AC Comparison")
    
    if length(csv_files) != length(labels)
        error("Number of CSV files must match number of labels")
    end
    
    p_mag = plot(xlabel="Frequency (Hz)", ylabel="Magnitude (dB)",
                 title=title, grid=true, legend=:best, linewidth=2,
                 xscale=:log10)
    
    for (csv_file, label) in zip(csv_files, labels)
        data = read_simulation_data(csv_file)
        freq = get_frequency_vector(data)
        mag = get_voltage(data, node)
        
        plot!(p_mag, freq, mag, label=label)
    end
    
    if !isempty(output_file)
        savefig(p_mag, output_file)
        println("Plot saved to: $output_file")
    else
        display(p_mag)
    end
    
    return p_mag
end

# Export functions
export plot_bode, plot_frequency_response, plot_ac_comparison
