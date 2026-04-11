---
title: XyceSolver Development Operations
tags: [development, xyce, cpp, julia, plugins]
created: 2026-04-11
---

# XyceSolver Development Operations

## Purpose

This note is the practical operations guide for developing and running XyceSolver.

## Core Build Loop

```bash
cd /home/daris/Documents/workspace/memristor_proj/mmrstor
mkdir -p build
cd build
cmake -DXYCE_ROOT=$HOME/XyceInstall/Serial -DTRILINOS_ROOT=$HOME/XyceLibs/Serial ..
make -j$(nproc)
```

## Run Loop

Single netlist:

```bash
/home/daris/Documents/workspace/memristor_proj/mmrstor/build/XyceSolver \
  --netlist /home/daris/Documents/workspace/memristor_proj/mmrstor/assets/xyce_cir/jogglekar_memristor.cir \
  --outdir /home/daris/Documents/workspace/memristor_proj/mmrstor/build
```

Batch:

```bash
/home/daris/Documents/workspace/memristor_proj/mmrstor/build/XyceSolver \
  --batch /home/daris/Documents/workspace/memristor_proj/mmrstor/assets/xyce_cir/batch_plugin_example.json
```

## Plugin Workflow

1. Build plugin `.so` from Verilog-A.
2. Inject plugin path via CLI `--plugin` or batch `plugin_paths`.
3. Validate preflight path resolution before long runs.

## Plot Workflow

```bash
julia --project=/home/daris/Documents/workspace/memristor_proj/mmrstor/graphic \
  /home/daris/Documents/workspace/memristor_proj/mmrstor/graphic/graphic.jl \
  --outdir=/tmp/mmr_plots \
  /home/daris/Documents/workspace/memristor_proj/mmrstor/assets/xyce_cir/memristor_subckt_demo.cir.prn
```

Expected outputs:
- `*_transient_all.png`
- `*_transient_pair.png`
- `*_transient_current.png`
- `*_iv.png`

## Common Failure Modes

- Relative path mismatch between build/run/plot steps.
- Passing `.cir` to plot command instead of `.prn/.csv`.
- Plugin `.so` path exists but not readable from runner cwd.

## Quick Triage

```bash
# Check produced outputs
find /home/daris/Documents/workspace/memristor_proj/mmrstor/build -maxdepth 2 -type f | head

# Check XyceSolver location
ls -la /home/daris/Documents/workspace/memristor_proj/mmrstor/build/XyceSolver

# Check plugin exists
ls -la /home/daris/Documents/workspace/memristor_proj/mmrstor/build/plugins/local_build/librlcplugin.so
```
