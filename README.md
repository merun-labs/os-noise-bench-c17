# os-noise-bench-c17

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![DOI](https://zenodo.org/badge/DOI/10.5281/zenodo.25305914.svg)](https://doi.org/10.5281/zenodo.25305914)
[![Standard: ISO C17](https://img.shields.io/badge/Standard-ISO%20C17-00599C.svg)]()
[![ORCID](https://img.shields.io/badge/ORCID-0009--0009--8291--4263-A6CE39.svg)](https://orcid.org/0009-0009-8291-4263)
[![Bitcoin Prior Art](https://img.shields.io/badge/Bitcoin%20Block-%23980431-F7931A.svg)](proof/registrarobra/README.md)

**Reproducible artifact (`v1.2.0`, ACM/IEEE/USENIX empirical standard) for ZND-03:** *"Statistical Reproducibility Under OS Scheduler Noise: Quantifying Core Affinity, Tail Latencies (p50/p95/p99 vs. IQR), and Parametric Breakdown Across Windows and Linux"* (R. Morbeck, Merun Labs, Brasília, DF, Brazil).

## Overview

A zero-dependency ISO C17 artifact measuring how OS scheduler contention, core affinity, and parametric summaries distort sub-microsecond benchmarks across **Windows 11 (`AMD Ryzen 9 3950X`, `MSVC 19.50 /O2`)** and **bare-metal Ubuntu 26.04.1 LTS (`Intel Core Ultra 9 275HX` hybrid P/E-core, `GCC 15.2.0 -O2`)** (identical parity hash `0x00f82dc57fbe67b6`):
1. **Timer Granularity Probe (`10,000` calls):** Windows QPC shows `100.0 ns` ticks vs. bare-metal Linux `CLOCK_MONOTONIC` at `14.0–16.0 ns` (`7x` finer).
2. **Windows Core-0 DPC Tax vs. Linux IRQ Balancing:** On Windows 11, naive Core-0 pinning yields **`11.6x` higher `rIQR` at idle (`3.84%` vs. `0.33%`)** and **`66x` higher `rIQR` under 8-thread load (`5.30%` vs. `0.08%`)** compared to Core 2; Linux `irqbalance` removes the Core-0 anomaly (`0.42%` idle).
3. **Linux Hybrid P/E-Core Migration & Single-Quantum Parametric Collapse:** Unpinned execution on hybrid Intel Arrow Lake hits **`rIQR = 24.38%`** even at idle (`36.7%` median penalty); under 8-thread load on `CORE2_8T`, rare `1.205 ms` CFS preemption quanta (`p99/p50 = 261.94x`) corrupt parametric mean **`8.8x`** and explode **`CV = 504.49%`**, while non-parametric `p50` stays within `0.7%` of idle (`4,599.1 ns`, `rIQR = 3.79%`).
4. **Null-Hypothesis A/A Drift (`60` trials combined, `A === B`):** Sequential mean triggers `6.7%` false positives on Windows and **`33.3%` (`10/30`, `p95 = 74.10%`)** on Linux, whereas `ABBA + rIQR <= 5%` achieves **`0.0%` (`0/60`)** and cuts Linux `p95` error **`180.7x`** (`74.10% -> 0.41%`).

## Dual-OS Bare-Metal Matrix (`400` samples/regime, Parity `0x00f82dc57fbe67b6`)

| Regime | Win11 Mean (`ns`) | Win11 `CV` | Win11 `p50` | Win11 `rIQR` | Linux Mean (`ns`) | Linux `CV` | Linux `p50` | Linux `rIQR` | Linux `p99/p50` |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| `UNPINNED_IDLE` | `6,221.4` | `3.68%` | `6,145.0` | `0.24%` | `5,698.0` | `15.71%` | `6,242.2` | **`24.38%`** | `1.07x` |
| `PINNED_CORE0_IDLE` | `6,345.5` | `15.03%` | `6,245.0` | **`3.84%`** | `4,741.9` | `0.93%` | `4,724.3` | `0.42%` | `1.03x` |
| **`PINNED_CORE2_IDLE`** | `6,184.0` | `2.72%` | **`6,145.0`** | **`0.33%`** | `4,620.8` | `1.73%` | **`4,566.3`** | `3.74%` | `1.04x` |
| `UNPINNED_8T_LOAD` | `7,669.6` | **`102.77%`** | `6,620.0` | `8.10%` | `5,126.3` | **`152.09%`** | `4,735.5` | `0.50%` | `1.03x` |
| `PINNED_CORE0_8T_LOAD` | `6,633.0` | `14.27%` | `6,440.0` | **`5.30%`** | `4,853.8` | `0.99%` | `4,827.2` | `1.99%` | `1.03x` |
| **`PINNED_CORE2_8T_LOAD`** | `6,189.0` | `3.84%` | **`6,145.0`** | **`0.08%`** | **`40,629.7`** | **`504.49%`** | **`4,599.1`** | **`3.79%`** | **`261.94x`** |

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

- **Bilingual Preprints (`v1.1`, `CC BY 4.0`):** [`paper/ZND-03_OS_Scheduler_Noise_Affinity_Tail_C17_EN.pdf`](paper/ZND-03_OS_Scheduler_Noise_Affinity_Tail_C17_EN.pdf) (`EN`) · [`paper/ZND-03_Ruido_Escalonador_Afinidade_Caudas_C17_PT-BR.pdf`](paper/ZND-03_Ruido_Escalonador_Afinidade_Caudas_C17_PT-BR.pdf) (`PT-BR`).
- **Prior-Art Anchoring (Bitcoin Block `#980431`):** Independent Bitcoin mainnet timestamping via RegistrarObra in [`proof/registrarobra/`](proof/registrarobra/README.md) (`TX 649e5a3540511b4a08b392751b2f48c07128f000c3e2c7defbe2efbcd43c861f` — 8-language certificates + `.ots` OpenTimestamps proofs for the `v1.0` prior-art release).

## Methodology Note

*AI-Accelerated Research:* Conception, architecture, experimental hypotheses, engineering decisions, and full accountability belong to the human author (R. Morbeck, Merun Labs). AI coding and editorial assistants were used to accelerate drafting, typesetting, and bilingual editing; all benchmarks, disassembly audits, and verification runs were executed deterministically on real hardware and are independently reproducible with the build scripts above.

## License

Code is released under the **MIT License** (`LICENSE`). Accompanying bilingual preprints (`EN` and `PT-BR`) in `paper/` and on Zenodo are licensed under **CC BY 4.0**.
