# os-noise-bench-c17

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![Standard: ISO C17](https://img.shields.io/badge/Standard-ISO%20C17-00599C.svg)]()
[![ORCID](https://img.shields.io/badge/ORCID-0009--0009--8291--4263-A6CE39.svg)](https://orcid.org/0009-0009-8291-4263)

**Reproducible artifact for ZND-03:** *"Statistical Reproducibility Under OS Scheduler Noise: Quantifying Core Affinity, Tail Latencies (p50/p95/p99 vs. IQR), and Parametric Breakdown"* (R. Morbeck, Merun Labs, Brasília, DF, Brazil).

## Overview

A zero-dependency ISO C17 artifact measuring how OS scheduler contention, thread affinity, and parametric summaries distort sub-microsecond benchmarks (Windows QPC & Linux `CLOCK_MONOTONIC`):
1. **Timer Floor Probe (`10,000` QPC calls):** `min_nonzero = 100.0 ns`, establishing `>= 100 us` sample blocks (`> 1,000` ticks) as the `< 0.1%` quantization floor.
2. **Parametric Breakdown Under 8-Thread Load:** `UNPINNED_8T_LOAD` exhibits `133,470 ns` spikes (`p99/p50 = 3.78x`), blowing parametric `CV` to **`102.77%`** while shifting the mean by `+24.8%`.
3. **The Windows Core-0 DPC/Interrupt Tax:** pinning blindly to Core `0` (`mask = 1`) yields **`11.6x` higher `rIQR` at idle (`3.84%` vs. `0.33%`)** and **`66x` higher `rIQR` under load (`5.30%` vs. `0.08%`)** compared to Core `2`.
4. **Null-Drift Cancellation (`30` trials, `A === B`):** `ABBA + rIQR <= 5%` cuts median error **`8.2x` (`0.41% -> 0.05%`)** and false positives from **`6.7%` to `0.0%` (`0/30`)**.

## Reference Results (`MSVC 18 x64 /O2`, `400` samples/regime, Parity `0x00f82dc57fbe67b6`)

| Regime | Mean (`ns`) | `CV` | `p50` (`ns`) | `rIQR` | `p99` (`ns`) | `p99 / p50` |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| `UNPINNED_IDLE` | `6,221.4` | `3.68%` | `6,145.0` | `0.24%` | `7,505.4` | `1.22x` |
| `PINNED_CORE0_IDLE` | `6,345.5` | `15.03%` | `6,245.0` | **`3.84%`** | `7,422.0` | `1.19x` |
| **`PINNED_CORE2_IDLE`** | **`6,184.0`** | **`2.72%`** | **`6,145.0`** | **`0.33%`** | **`6,595.6`** | **`1.07x`** |
| `UNPINNED_8T_LOAD` | `7,669.6` | **`102.77%`** | `6,620.0` | `8.10%` | `25,003.8` | `3.78x` |
| `PINNED_CORE0_8T_LOAD` | `6,633.0` | `14.27%` | `6,440.0` | **`5.30%`** | `10,080.1` | `1.57x` |
| **`PINNED_CORE2_8T_LOAD`** | **`6,189.0`** | **`3.84%`** | **`6,145.0`** | **`0.08%`** | **`6,615.4`** | **`1.08x`** |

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

- **Bilingual Preprints (`CC BY 4.0`):** `paper/ZND-03_OS_Scheduler_Noise_Affinity_Tail_C17_EN.pdf` (`EN`) · `paper/ZND-03_Ruido_Escalonador_Afinidade_Caudas_C17_PT-BR.pdf` (`PT-BR`) *(attached upon Zenodo release after Bitcoin prior-art confirmation)*.
- **Prior-Art Anchoring:** Independent Bitcoin blockchain timestamping via RegistrarObra (`proof/registrarobra/`, added upon block confirmation prior to public release).

## Methodology Note

*AI-Accelerated Research:* Conception, architecture, experimental hypotheses, engineering decisions, and full accountability belong to the human author (R. Morbeck, Merun Labs). AI coding and editorial assistants were used to accelerate drafting, typesetting, and bilingual editing; all benchmarks, disassembly audits, and verification runs were executed deterministically on real hardware and are independently reproducible with the build scripts above.

## License

Code is released under the **MIT License** (`LICENSE`). Accompanying bilingual preprints (`EN` and `PT-BR`) in `paper/` and on Zenodo are licensed under **CC BY 4.0**.
