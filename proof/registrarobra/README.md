# Bitcoin Blockchain Provenance (RegistrarObra)

This directory contains independent prior-art proofs anchored in the **Bitcoin mainnet** via [RegistrarObra](https://registrarobra.com.br) (OpenTimestamps / Merkle root anchoring) for **`os-noise-bench-c17` (`ZND-03`)**.

> **Version Note (`v1.0` Prior-Art Anchor -> `v1.1` ACM/IEEE/USENIX Edition):** The SHA-256 hashes anchored in Bitcoin Block `#980431` below prove independent prior art for the initial `v1.0` twin preprints and `v1.0.0` source bundle. The repository's `paper/` directory and source code have since been expanded to **`v1.1.0`** with bare-metal Linux dual-silicon measurements, non-parametric inference, Threats to Validity, and ACM/USENIX Artifact Appendix.

## Bitcoin Mainnet Anchor Summary

| Field | Value |
| :--- | :--- |
| **Bitcoin Block** | `#980431` |
| **Block Timestamp** | `2026-12-16 16:11:14 UTC` (`16/12/2026 13:11:14 BRT`) |
| **Block Hash** | `0000000000000000000064c7885363f3b21fab4d062dfe08822c59845a798615` |
| **Bitcoin Transaction (TXID)** | [`649e5a3540511b4a08b392751b2f48c07128f000c3e2c7defbe2efbcd43c861f`](https://mempool.space/tx/649e5a3540511b4a08b392751b2f48c07128f000c3e2c7defbe2efbcd43c861f) |
| **Declared Author / Holder** | `R. Morbeck` (`Merun Labs Ltda · CNPJ 42.879.955/0001-00`) |

## Anchored Artifacts (`v1.0.0` Prior Art)

| Artifact | SHA-256 | Certificates | OpenTimestamps Proof |
| :--- | :--- | :--- | :--- |
| `ZND-03_OS_Scheduler_Noise_Affinity_Tail_C17_EN.pdf` *(v1.0 EN)* | `a1586f38f6cb37e89382359d513f24738126cd61eb2e3e4a1c490c591d524846` | [`paper-en/`](paper-en/) (8 languages: `pt-BR`, `en`, `es`, `fr`, `it`, `de`, `zh-CN`, `ja`) | [`ots/prova-blockchain-arquivo-647B1634.ots`](ots/prova-blockchain-arquivo-647B1634.ots) |
| `ZND-03_Ruido_Escalonador_Afinidade_Caudas_C17_PT-BR.pdf` *(v1.0 PT-BR)* | `a500cd8295d1c3433f18ba78f702b86b4e9c120062e6f0bbd541e8386048ade0` | [`paper-pt-br/`](paper-pt-br/) (8 languages: `pt-BR`, `en`, `es`, `fr`, `it`, `de`, `zh-CN`, `ja`) | [`ots/prova-blockchain-arquivo-EE2E2346.ots`](ots/prova-blockchain-arquivo-EE2E2346.ots) |
| `ZND-03_os-noise-bench-c17_v1.0.0.zip` *(v1.0.0 source archive)* | `0089ff588a33721515af1aa192e96a6f7126bee239be232370ab6d60f1bf3619` | [`source-v1.0.0/`](source-v1.0.0/) (`en`) | [`ots/prova-blockchain-arquivo-EB457B8B.ots`](ots/prova-blockchain-arquivo-EB457B8B.ots) |

## Independent Verification (Zero Third-Party Trust Required)

### 1. Verify Online
- **Bitcoin Explorer (TX):** https://mempool.space/tx/649e5a3540511b4a08b392751b2f48c07128f000c3e2c7defbe2efbcd43c861f
- **Bitcoin Explorer (Block):** https://mempool.space/block/0000000000000000000064c7885363f3b21fab4d062dfe08822c59845a798615
- **RegistrarObra Public Portal:**
  - Paper EN: https://registrarobra.com.br/verificar?hash=a1586f38f6cb37e89382359d513f24738126cd61eb2e3e4a1c490c591d524846
  - Paper PT-BR: https://registrarobra.com.br/verificar?hash=a500cd8295d1c3433f18ba78f702b86b4e9c120062e6f0bbd541e8386048ade0
  - Source `v1.0.0`: https://registrarobra.com.br/verificar?hash=0089ff588a33721515af1aa192e96a6f7126bee239be232370ab6d60f1bf3619

### 2. Verify Independently via OpenTimestamps (`ots`)
```bash
# Requires opentimestamps-client (`pip install opentimestamps-client`)
ots verify proof/registrarobra/ots/prova-blockchain-arquivo-647B1634.ots -f /tmp/v10_anchored.pdf  # extract v1.0 via: git show 26667bb:paper/ZND-03_OS_Scheduler_Noise_Affinity_Tail_C17_EN.pdf
ots verify proof/registrarobra/ots/prova-blockchain-arquivo-EE2E2346.ots -f /tmp/v10_anchored.pdf  # extract v1.0 via: git show 26667bb:paper/ZND-03_Ruido_Escalonador_Afinidade_Caudas_C17_PT-BR.pdf
```

> **Version Provenance Note (`v1.0` Anchor vs. `v1.2` PDFs):** The SHA-256 digests and OpenTimestamps (`.ots`) proofs in this directory anchor the **initial `v1.0` release** prior to subsequent `v1.1`/`v1.2` academic revisions. To verify the `.ots` proofs against the exact anchored `v1.0` bytes, extract the `v1.0` file via `git show 26667bb:paper/<file>.pdf > /tmp/v10.pdf` (when present in repository history) or use the original `v1.0` Zenodo archival zip rather than passing the revised `v1.2` PDF in `paper/`.
