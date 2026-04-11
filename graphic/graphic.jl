#!/usr/bin/env julia

using Plots

include("data_reader.jl")
include("plot_ac_analysis.jl")
include("plot_transient.jl")

gr()

function is_data_file(path::AbstractString)
    ext = lowercase(splitext(path)[2])
    return ext == ".csv" || ext == ".prn"
end

function discover_data_files_in_dir(dir_path::AbstractString)
    files = String[]
    for entry in readdir(dir_path)
        full = joinpath(dir_path, entry)
        if isfile(full) && is_data_file(full)
            push!(files, abspath(full))
        end
    end
    sort!(files)
    return files
end

function resolve_data_inputs(raw_inputs::Vector{String})
    resolved = String[]

    for input_path in raw_inputs
        abs_input = abspath(input_path)

        if isdir(abs_input)
            discovered = discover_data_files_in_dir(abs_input)
            if isempty(discovered)
                @warn "No .prn/.csv files found in directory: $input_path"
            else
                append!(resolved, discovered)
            end
            continue
        end

        if isfile(abs_input)
            if is_data_file(abs_input)
                push!(resolved, abs_input)
                continue
            end

            ext = lowercase(splitext(abs_input)[2])
            if ext == ".cir" || ext == ".sp" || ext == ".spice"
                stem = splitext(basename(abs_input))[1]
                parent = dirname(abs_input)
                candidates = String[
                    joinpath(parent, stem * ".prn"),
                    joinpath(parent, stem * ".csv"),
                    joinpath(parent, "build", stem * ".prn"),
                    joinpath(parent, "build", stem * ".csv"),
                    joinpath(parent, "build", "batch_plugin_results"),
                    joinpath(dirname(parent), "build")
                ]

                found = String[]
                for c in candidates
                    if isdir(c)
                        append!(found, discover_data_files_in_dir(c))
                    elseif isfile(c) && is_data_file(c)
                        push!(found, abspath(c))
                    end
                end

                if isempty(found)
                    error("Input appears to be a netlist ($input_path), but no matching .prn/.csv was found. Pass the generated .prn/.csv path or a directory containing outputs.")
                end

                append!(resolved, unique(found))
                continue
            end
        end

        error("Input not found or unsupported: $input_path")
    end

    return unique(resolved)
end

function usage()
    println("Usage: julia graphic.jl [--outdir=DIR] <data_file1> [data_file2 ...]")
    println("Supported input formats: .csv, .prn")
    println("Example: julia graphic.jl --outdir=plots ../build/circuit_output.prn")
end

function sanitize_name(name::AbstractString)
    return replace(name, r"[^A-Za-z0-9_\-]" => "_")
end

function detect_analysis_type(data)
    cols = uppercase.(get_signal_names(data))
    if any(c -> c == "TIME" || c == "T", cols)
        return :transient
    elseif any(c -> c == "FREQ" || c == "FREQUENCY" || occursin("HZ", c), cols)
        return :ac
    else
        return :unknown
    end
end

function plot_transient_set(csv_file::AbstractString, data, out_dir::AbstractString, base_name::AbstractString)
    println("  Analysis: transient")
    all_signals = get_plot_signals(data)

    if isempty(all_signals)
        println("  Warning: no transient signals found to plot")
        return
    end

    all_plot = joinpath(out_dir, "$(base_name)_transient_all.png")
    plot_transient_voltages(csv_file, output_file=all_plot, title="Transient - All Signals")

    if length(all_signals) >= 2
        io_plot = joinpath(out_dir, "$(base_name)_transient_pair.png")
        plot_transient_voltages(
            csv_file,
            nodes=all_signals[1:2],
            output_file=io_plot,
            title="Transient - Signal Pair"
        )
    end

    current_signals = filter(s -> startswith(uppercase(s), "I("), all_signals)
    if !isempty(current_signals)
        current_plot = joinpath(out_dir, "$(base_name)_transient_current.png")
        plot_transient_voltages(
            csv_file,
            nodes=current_signals,
            output_file=current_plot,
            title="Transient - Current Signals",
            ylabel="Current (A)"
        )
    end

    iv_plot = joinpath(out_dir, "$(base_name)_iv.png")
    try
        plot_iv_characteristic(
            csv_file,
            output_file=iv_plot,
            title="I-V Characteristic (First Cycle)",
            cycle_selection=:first,
            cycle_overlay=false
        )
    catch e
        @warn "I-V plotting failed for $csv_file: $e"
    end
end

function plot_ac_set(csv_file::AbstractString, data, out_dir::AbstractString, base_name::AbstractString)
    println("  Analysis: AC/frequency")
    all_signals = get_plot_signals(data)

    if isempty(all_signals)
        println("  Warning: no AC signals found to plot")
        return
    end

    bode_plot = joinpath(out_dir, "$(base_name)_bode.png")
    plot_bode(csv_file, output_file=bode_plot, title="Bode Plot")

    response_plot = joinpath(out_dir, "$(base_name)_frequency_response.png")
    plot_frequency_response(
        csv_file,
        output_file=response_plot,
        title="Frequency Response",
        magnitude_only=false
    )
end

function process_data_file(data_file::AbstractString, out_dir::AbstractString)
    if !isfile(data_file)
        error("Data file not found: $data_file")
    end

    println("\nProcessing: $data_file")
    data = read_simulation_data(data_file)
    print_data_summary(data)

    file_base = sanitize_name(splitext(basename(data_file))[1])
    analysis = detect_analysis_type(data)

    if analysis == :transient
        plot_transient_set(data_file, data, out_dir, file_base)
    elseif analysis == :ac
        plot_ac_set(data_file, data, out_dir, file_base)
    else
        println("  Analysis: unknown (trying both transient and AC plots)")
        try
            plot_transient_set(data_file, data, out_dir, file_base)
        catch e
            @warn "Transient plotting failed for $data_file: $e"
        end
        try
            plot_ac_set(data_file, data, out_dir, file_base)
        catch e
            @warn "AC plotting failed for $data_file: $e"
        end
    end
end

function main()
    if isempty(ARGS)
        usage()
        return
    end

    out_dir = "plots"
    data_files = String[]

    for arg in ARGS
        if startswith(arg, "--outdir=")
            out_dir = split(arg, "=", limit=2)[2]
        else
            push!(data_files, arg)
        end
    end

    if isempty(data_files)
        usage()
        return
    end

    data_files = resolve_data_inputs(data_files)
    if isempty(data_files)
        error("No input data files to process.")
    end

    out_dir = abspath(out_dir)
    mkpath(out_dir)
    println("Output directory: $out_dir")
    println("Input files: $(length(data_files))")

    failed = 0
    for data_file in data_files
        try
            process_data_file(data_file, out_dir)
        catch e
            @warn "Failed to process $data_file: $e"
            failed += 1
        end
    end

    println("\nDone. Generated plots in: $out_dir")
    if failed > 0
        error("$failed input file(s) failed to process")
    end
end

main()