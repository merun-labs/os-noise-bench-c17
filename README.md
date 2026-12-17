# os-noise-bench-c17

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![DOI](https://zenodo.org/badge/DOI/10.5281/zenodo.25305914.svg)](https://doi.org/10.5281/zenodo.25305914)
[![Standard: ISO C17](https://img.shields.io/badge/Standard-ISO%20C17-00599C.svg)]()
[![ORCID](https://img.shields.io/badge/ORCID-0009--0009--8291--4263-A6CE39.svg)](https://orcid.org/0009-0009-8291-4263)
[![Bitcoin Prior Art](https://img.shields.io/badge/Bitcoin%20Block-%23980431-F7931A.svg)](proof/registrarobra/README.md)

**Reproducible artifact (`v1.2.0`) for ZND-03:** *"Statistical Reproducibility Under OS Scheduler Noise: Quantifying Core Affinity, Tail Latencies (p50/p99 vs. IQR), and Parametric Breakdown Across Windows and Linux"* (R. Morbeck, Merun Labs, Brasília, DF, Brazil).

## Overview

A zero-dependency ISO C17 artifact measuring how OS scheduler contention, core affinity, and parametric summaries distort sub-microsecond benchmarks across **Windows 11 (`AMD Ryzen 9 3950X`, `MSVC 19.50 /O2`)** and **bare-metal Ubuntu 26.04.1 LTS (`Intel Core Ultra 9 275HX` hybrid P/E-core, EEVDF scheduler, `GCC 15.2.0 -O2`)** (identical checksum `0x00f82dc57fbe67b6`):
1. **Timer Probe (`10,000` calls):** Windows QPC shows `100.0 ns` tick quantum vs. bare-metal Linux `CLOCK_MONOTONIC` vDSO call-pair overhead of `~15.0 ns` (`14.0–16.0 ns`).
2. **Windows Core-0 DPC Tax (Windows-Specific Guidance):** On Windows 11, Core-0 pinning yields **`11.6x` higher `rIQR` at idle (`3.84%` vs. `0.33%`)** and **`5.30%` under 8-thread load** while Core 2 sits at the `1`-tick QPC floor (`<= 0.33%`; `v1.2` raises Windows batching to `200 iters/sample` >= `1.2 ms`).
3. **Linux Hybrid P/E-Core Migration & Causal Contention Proof:** Kernel topology confirms P-cores `0–7`, E-cores `8–23`, and `irqbalance` inactive (`results/env_linux.txt`). Unpinned execution hits `rIQR = 7.73%–24.38%` at idle; under v1.1 Linux 9-thread same-core affinity inheritance on `CORE2_8T`, ~12 stalls of ~24 ms corrupt parametric mean **`8.83x`** and explode **`CV = 504.49%`** while `p50` stays within `0.7%` (`4,599.1 ns`), whereas fixing worker affinity in **v1.2** drops Linux `CORE2_8T` CV to **`2.78%`** (`p99/p50 = 1.03x`, `results/linux_arrow_lake_v12.txt`).
4. **Controlled A/A Drift (`60` trials combined, `A === B`, deterministic Phase-B bursts on `tr % 3 == 0`):** Sequential mean triggers `6.7%` false positives on Windows (`2/30`) and **`40.0%` (`12/30`, `p95_err = 58.70%`)** on bare-metal Linux v1.2, whereas `ABBA + rIQR <= 5%` achieves **`0.0%` raw and gated false positives (`0/60`, Linux `p95_err = 0.14%`, `419x` tighter)**.

## Dual-OS Bare-Metal Matrix (`400` samples/regime, Parity `0x00f82dc57fbe67b6`)

| Regime | Win11 v1.1 Mean (`ns`) | Win11 `CV` | Win11 `p50` | Win11 `rIQR` | Linux v1.2 Mean (`ns`) | Linux `CV` | Linux `p50` | Linux `rIQR` | Linux `p99/p50` |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| `UNPINNED_IDLE` | `6,221.4` | `3.68%` | `6,145.0` | `0.24%` | `4,862.6` | `7.18%` | `4,738.8` | **`7.73%`** | `1.32x` |
| `PINNED_CORE0_IDLE` | `6,345.5` | `15.03%` | `6,245.0` | **`3.84%`** | `4,659.6` | `0.56%` | `4,650.7` | `0.43%` | `1.02x` |
| **`PINNED_CORE2_IDLE`** | `6,184.0` | `2.72%` | **`6,145.0`** | **`0.33%`** | `4,594.8` | `1.29%` | **`4,568.7`** | `1.21%` | `1.04x` |
| `UNPINNED_8T_LOAD` | `7,669.6` | **`102.77%`** | `6,620.0` | `8.10%` | `6,390.7` | `7.25%` | `6,640.7` | `2.69%` | `1.00x` |
| `PINNED_CORE0_8T_LOAD` | `6,633.0` | `14.27%` | `6,440.0` | **`5.30%`** | `6,564.2` | `1.40%` | `6,569.6` | `2.69%` | `1.02x` |
| **`PINNED_CORE2_8T_LOAD` (v1.2)** | `6,189.0` | `3.84%` | **`6,145.0`** | **`0.08%`** | `6,452.6` | **`2.78%`** | `6,466.4` | `5.17%` | **`1.03x`** |
| `PINNED_CORE2_8T_LOAD` (v1.1*) | — | — | — | — | **`40,629.7`** | **`504.49%`** | **`4,599.1`** | **`3.79%`** | **`261.94x`** |

*\*v1.1 controlled same-core affinity-inheritance contrast (9 threads on CPU 2). Raw v1.2 Linux log archived in [`results/linux_arrow_lake_v12.txt`](results/linux_arrow_lake_v12.txt).*

## Quick Reproduction

### Linux / macOS (GCC or Clang)
```bash
make test
```

### Windows (MSVC x64 Developer Command Prompt)
```bat
build_msvc.bat
```

## Companion Papers & Provenance

- **Bilingual Preprints (`v1.2`, `CC BY 4.0`):** [`paper/ZND-03_OS_Scheduler_Noise_Affinity_Tail_C17_EN.pdf`](paper/ZND-03_OS_Scheduler_Noise_Affinity_Tail_C17_EN.pdf) (`EN`) · [`paper/ZND-03_Ruido_Escalonador_Afinidade_Caudas_C17_PT-BR.pdf`](paper/ZND-03_Ruido_Escalonador_Afinidade_Caudas_C17_PT-BR.pdf) (`PT-BR`).
- **Prior-Art Anchoring (Bitcoin Block `#980431`):** Independent Bitcoin mainnet timestamping via RegistrarObra in [`proof/registrarobra/`](proof/registrarobra/README.md) (`TX 649e5a3540511b4a08b392751b2f48c07128f000c3e2c7defbe2efbcd43c861f` — 8-language certificates + `.ots` OpenTimestamps proofs for the `v1.0` prior-art release).

## Methodology Note

*AI-Accelerated Research:* Conception, architecture, experimental hypotheses, engineering decisions, and full accountability belong to the human author (R. Morbeck, Merun Labs). AI coding and editorial assistants were used to accelerate drafting, typesetting, and bilingual editing; all benchmarks, disassembly audits, and verification runs were executed deterministically on real hardware and are independently reproducible with the build scripts above.

## License

Code is released under the **MIT License** (`LICENSE`). Accompanying bilingual preprints (`EN` and `PT-BR`) in `paper/` and on Zenodo are licensed under **CC BY 4.0**.
