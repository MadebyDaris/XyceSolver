"""
    data_reader.jl

Utility functions for reading simulation CSV data exported from C++/Xyce.
"""

using DataFrames
using CSV
using Statistics

function _find_column_name(data::DataFrame, candidates::Vector{String})
    name_map = Dict(uppercase(string(col)) => string(col) for col in names(data))
    for candidate in candidates
        key = uppercase(candidate)
        if haskey(name_map, key)
            return name_map[key]
        end
    end

    for col in names(data)
        col_str = string(col)
        up = uppercase(col_str)
        for candidate in candidates
            if occursin(uppercase(candidate), up)
                return col_str
            end
        end
    end

    return ""
end

# Convert supported numeric-like values to Float64, otherwise return missing.
function _to_float_or_missing(x)
    if x isa Missing
        return missing
    elseif x isa Number
        return Float64(x)
    elseif x isa AbstractString
        v = tryparse(Float64, strip(x))
        return isnothing(v) ? missing : v
    else
        return missing
    end
end

"""
    read_simulation_data(csv_file::AbstractString) -> DataFrame

Read simulation data from a CSV file exported by XyceSimulator.

# Arguments
- `csv_file`: Path to the CSV file containing simulation results

# Returns
- DataFrame with simulation data (time, voltages, currents, etc.)

# Example
```julia
data = read_simulation_data("amplifier_results.csv")
println(first(data, 10))
```
"""
function read_simulation_data(csv_file::AbstractString)::DataFrame
    if !isfile(csv_file)
        error("CSV file not found: $csv_file")
    end

    # Read CSV file as-is first, then coerce to numeric to tolerate Xyce footer rows.
    raw_df = CSV.read(csv_file, DataFrame)

    if nrow(raw_df) == 0
        error("CSV file is empty: $csv_file")
    end

    colnames = names(raw_df)
    parsed_cols = Dict{Any, Vector{Union{Missing, Float64}}}()
    for col in colnames
        parsed_cols[col] = _to_float_or_missing.(raw_df[:, col])
    end

    # Keep only rows where all columns parsed as numeric.
    valid_rows = trues(nrow(raw_df))
    for col in colnames
        valid_rows .&= .!ismissing.(parsed_cols[col])
    end

    if !any(valid_rows)
        error("No numeric data rows found in CSV: $csv_file")
    end

    dropped = count(.!valid_rows)
    if dropped > 0
        println("Note: ignored $dropped non-numeric row(s) in $csv_file")
    end

    clean_df = DataFrame()
    for col in colnames
        clean_df[!, col] = Float64.(parsed_cols[col][valid_rows])
    end

    return clean_df
end

"""
    get_signal_names(data::DataFrame) -> Vector{String}

Extract signal names from the simulation data DataFrame.

# Arguments
- `data`: DataFrame containing simulation results

# Returns
- Vector of column names (signal names)
"""
function get_signal_names(data::DataFrame)::Vector{String}
    return string.(names(data))
end

"""
    get_time_vector(data::DataFrame) -> Vector{Float64}

Extract time vector from transient analysis data.

# Arguments
- `data`: DataFrame with transient analysis results

# Returns
- Time vector (assumes first column is time)
"""
function get_time_vector(data::DataFrame)::Vector{Float64}
    time_col = _find_column_name(data, ["TIME", "T"])
    if isempty(time_col)
        return Float64.(data[:, 1])
    end
    return Float64.(data[:, Symbol(time_col)])
end

"""
    get_frequency_vector(data::DataFrame) -> Vector{Float64}

Extract frequency vector from AC/frequency analysis data.

# Arguments
- `data`: DataFrame with AC/frequency analysis results

# Returns
- Frequency vector (prefers FREQ/FREQUENCY columns; falls back to first column)
"""
function get_frequency_vector(data::DataFrame)::Vector{Float64}
    freq_col = _find_column_name(data, ["FREQ", "FREQUENCY", "HZ"])
    if isempty(freq_col)
        return Float64.(data[:, 1])
    end
    return Float64.(data[:, Symbol(freq_col)])
end

"""
    get_plot_signals(data::DataFrame; exclude::Vector{String}=String[]) -> Vector{String}

Return signal columns typically useful for plotting, excluding index/time/frequency columns.
"""
function get_plot_signals(data::DataFrame; exclude::Vector{String}=String[])::Vector{String}
    default_exclude = ["INDEX", "TIME", "T", "FREQ", "FREQUENCY", "HZ"]
    exclude_set = Set(vcat(default_exclude, uppercase.(exclude)))

    signals = String[]
    for col in names(data)
        col_str = string(col)
        if !(uppercase(col_str) in exclude_set)
            push!(signals, col_str)
        end
    end
    return signals
end

"""
    get_voltage(data::DataFrame, node_name::AbstractString) -> Vector{Float64}

Extract voltage data for a specific node.

# Arguments
- `data`: DataFrame containing simulation results
- `node_name`: Name of the node (column name)

# Returns
- Voltage vector for the specified node
"""
function get_voltage(data::DataFrame, node_name::AbstractString)::Vector{Float64}
    if !hasproperty(data, Symbol(node_name))
        error("Node '$node_name' not found in data. Available nodes: $(string.(names(data)))")
    end
    return Float64.(data[:, Symbol(node_name)])
end

"""
    print_data_summary(data::DataFrame)

Print a summary of the simulation data.

# Arguments
- `data`: DataFrame containing simulation results
"""
function print_data_summary(data::DataFrame)
    println("Simulation Data Summary:")
    println("  Number of samples: $(nrow(data))")
    println("  Signals: $(string.(names(data)))")
    println()
    
    for col in names(data)
        col_data = data[:, Symbol(col)]
        println("  $col:")
        println("    Min: $(minimum(col_data))")
        println("    Max: $(maximum(col_data))")
        println("    Mean: $(mean(col_data))")
        println()
    end
end

# Export functions
export read_simulation_data, get_signal_names, get_time_vector, get_voltage, print_data_summary
export get_frequency_vector, get_plot_signals
