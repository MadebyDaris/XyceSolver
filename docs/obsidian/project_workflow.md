---
title: XyceSolver Project Workflow
tags: [xyce, memristor, cpp, julia, verilog-a, obsidian]
created: 2026-04-11
---

# XyceSolver Project Workflow

## What This Project Does

`XyceSolver` is a C++ wrapper around Xyce for running circuit simulations, exporting results (`.prn` -> `.csv`), and generating plots with Julia.

Core use case:
- Run SPICE netlists (single or batch)
- Support parameter overrides and sweeps
- Optionally load custom Verilog-A plugins (`.so`)
- Post-process results into transient/AC/I-V plots

---

## Mental Model (End-to-End)

1. **Input**: `.cir` netlist (and optionally plugin `.so`)
2. **Simulation**: C++ invokes Xyce
3. **Raw output**: `.prn` from Xyce
4. **Export**: `.csv` via C++ exporter
5. **Visualization**: Julia reads `.prn/.csv` and writes PNG plots

Pipeline:

```text
Netlist (.cir)
  -> XyceSolver (C++)
  -> Xyce simulation
  -> .prn
  -> CSV export
  -> Julia plotting (graphic/graphic.jl)
  -> transient / AC / I-V PNG files
```

---

## Key Project Areas

### C++ Runtime
- `src/main.cpp`: CLI entry and mode dispatch (`--netlist`, `--batch`, `--plugin`)
- `src/SimulationManager.cpp`: orchestration of single/batch runs, metadata, path handling
- `src/XyceSimulator.cpp`: Xyce wrapper and CSV export
- `src/SimulationConfig.cpp`: JSON batch config parsing (`jobs`, `plugin_paths`, sweeps)

### Netlists and Examples
- `assets/xyce_cir/`: simulation decks and examples
- `assets/xyce_cir/jogglekar_memristor.cir`: standalone Joglekar memristor model deck
- `assets/xyce_cir/batch_plugin_example.json`: plugin-enabled batch example

### Plotting
- `graphic/graphic.jl`: CLI plotting entrypoint
- `graphic/data_reader.jl`: robust `.csv/.prn` parsing
- `graphic/plot_transient.jl`: transient + I-V plotting
- `graphic/plot_ac_analysis.jl`: AC/frequency plotting

### Build Docs
- `README.md`: quick start + plugin workflow
- `docs/build.md`: full build guide
- `docs/simulation_output_guide.md`: output and plotting guide

---

## Primary CLI Commands

### Build

```bash
mkdir -p build
cd build
cmake -DXYCE_ROOT=$HOME/XyceInstall/Serial -DTRILINOS_ROOT=$HOME/XyceLibs/Serial ..
make -j$(nproc)
```

### Single Netlist Run

```bash
/home/daris/Documents/workspace/memristor_proj/mmrstor/build/XyceSolver \
  --netlist /home/daris/Documents/workspace/memristor_proj/mmrstor/assets/xyce_cir/jogglekar_memristor.cir \
  --outdir /home/daris/Documents/workspace/memristor_proj/mmrstor/build
```

### Batch Run

```bash
/home/daris/Documents/workspace/memristor_proj/mmrstor/build/XyceSolver \
  --batch /home/daris/Documents/workspace/memristor_proj/mmrstor/assets/xyce_cir/batch_plugin_example.json
```

### Plugin Run (Single)

```bash
/home/daris/Documents/workspace/memristor_proj/mmrstor/build/XyceSolver \
  --netlist /home/daris/Documents/workspace/memristor_proj/mmrstor/assets/xyce_cir/voltage_divider.cir \
  --plugin /home/daris/Documents/workspace/memristor_proj/mmrstor/build/plugins/local_build/librlcplugin.so
```

---

## Batch JSON Schema (Current)

Root-level:
- `output_dir`: where run artifacts are written
- `plugin_paths`: default plugins for all jobs
- `jobs`: list of job objects

Per job:
- `name`
- `netlist`
- `output_prefix`
- `analysis`: `auto|transient|ac|dc`
- `parameters`: key/value substitutions
- `plugin_paths`: optional job-level plugin override
- `sweep`: optional parameter sweep `{ param, values[] }`

---

## Julia Plotting Workflow

Recommended invocation (absolute paths):

```bash
julia --project=/home/daris/Documents/workspace/memristor_proj/mmrstor/graphic \
  /home/daris/Documents/workspace/memristor_proj/mmrstor/graphic/graphic.jl \
  --outdir=/tmp/mmr_plots \
  /home/daris/Documents/workspace/memristor_proj/mmrstor/assets/xyce_cir/memristor_subckt_demo.cir.prn
```

`graphic.jl` supports:
- input as `.prn`/`.csv` file(s)
- input as a **directory** (all `.prn/.csv` in that folder)
- input as `.cir` (tries to discover nearby generated outputs)

Generated transient outputs commonly include:
- `*_transient_all.png`
- `*_transient_pair.png`
- `*_transient_current.png` (if `I(...)` columns exist)
- `*_iv.png`

---

## Verilog-A Plugin Flow

1. Prepare Verilog-A sources (`.va`)
2. Build plugin (`.so`) with Xyce plugin tooling
3. Pass plugin path via:
   - CLI: `--plugin path/to/lib.so`
   - Batch JSON: `plugin_paths`

Note:
- Xyce does not import `.va` directly at runtime; plugin `.so` is required.

---

## Known Path Pitfalls

1. **Relative path sensitivity**
   - If commands are run from different working directories, netlist and output path resolution can differ.
   - Prefer absolute paths for `--netlist`, `--batch`, and Julia inputs.

2. **Mixed output roots in batch**
   - Depending on how job netlist paths are written, outputs may appear under different base directories.
   - Use explicit, consistent paths in batch JSON to avoid split output locations.

3. **Plot visibility issue**
   - Voltage and current on one axis can hide current traces.
   - Use generated `*_transient_current.png` for current clarity.

---

## Daily Operator Checklist

1. Build or rebuild `build/XyceSolver`
2. Run one known-good netlist from `assets/xyce_cir/`
3. Confirm `.prn`, `.csv`, `.meta.txt` generation
4. Run Julia plotting with absolute input path
5. If plugin needed, verify `.so` exists and is readable

---

## Internal Links

- [[README]]
- [[docs/build]]
- [[docs/simulation_output_guide]]
- [[graphic/README]]
