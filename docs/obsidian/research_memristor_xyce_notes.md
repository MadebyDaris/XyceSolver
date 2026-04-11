---
title: Memristor Research Notes for Xyce Workflow
tags: [research, memristor, xyce, joglekar, neuromorphic]
created: 2026-04-11
---

# Memristor Research Notes for Xyce Workflow

## Research Aim

Evaluate memristor behavior under Xyce with reproducible simulation and plotting steps, then compare regimes where hysteresis appears vs near-linear behavior.

## Reference Decks

- `assets/xyce_cir/jogglekar_memristor.cir`
- `assets/xyce_cir/memristor_subckt_demo.cir`
- `assets/xyce_cir/memristor.sub`

## Model Notes

The project uses Joglekar-style windowed drift formulation. Observed behavior depends strongly on:
- drive amplitude/frequency
- simulation span and step
- load topology
- parameter set (`Ron`, `Roff`, `uv`, `p`, `Rinit`)

## Reproducible Experimental Loop

1. Run baseline deck with fixed output directory.
2. Export `.prn` and `.csv`.
3. Plot transient + I-V with Julia.
4. Record resistance/loop shape regime.
5. Sweep one variable at a time.

## Plot Commands

```bash
julia --project=/home/daris/Documents/workspace/memristor_proj/mmrstor/graphic \
  /home/daris/Documents/workspace/memristor_proj/mmrstor/graphic/graphic.jl \
  --outdir=/tmp/mmr_research_plots \
  /home/daris/Documents/workspace/memristor_proj/mmrstor/assets/xyce_cir/memristor_subckt_demo.cir.prn
```

## Interpretation Checklist

- Is I-V pinched near origin?
- Is loop area changing with frequency as expected?
- Are current traces visible independently from voltage scale?
- Are outputs coming from the intended run directory?

## Known Practical Caveat

Path resolution can shift between workspace root and netlist-relative paths in some batch modes. Use absolute paths for rigorous reproducibility logs.

## Follow-up Research Tasks

1. Parameter sensitivity map (`uv`, `p`, `Rinit`) across frequency bins.
2. Compare direct-source and loaded configurations.
3. Build Verilog-A plugin variants and benchmark consistency.
4. Add automated summary extraction from `.prn/.csv` to markdown tables.
