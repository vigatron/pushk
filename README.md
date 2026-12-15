# PUSHK Archiver

**Representation-First Compression Pipeline**
*Active entropy management through domain-aware preprocessing*

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)


**Update: December 15, 2026**

## 1. PUSHK 0.1.0 — Preview Release

PUSHK 0.1.0 is an early, feature-limited preview. It provides working C++ source code for both compression and decompression, with the following limitations:

- Uses a fixed demonstration pipeline. A configurable, dynamic pipeline is planned for future releases.
- The G-key alphabet is limited to 256 entries.
- Adaptive Huffman coding is not enabled.
- Container support is disabled; benchmark results are based on raw compressed streams.
- Vocabulary size and sliding-window capacity are limited.
- Several auxiliary processing stages planned for the extended pipeline are not yet integrated, including bit packing, clustering, deduplication, and 2D shape recognition.

The current benchmark results should therefore be considered representative of the 0.1.0 demonstration pipeline, rather than the intended capabilities of the complete architecture.

## 2. PUSHK 0.2.0 — Development Roadmap

**Target release: Q1 2027**

The next release is planned to introduce an expanded feature set and a more flexible processing architecture.

Planned improvements:

- Configurable dynamic pipeline, replacing the current fixed demonstration pipeline.
- 16-bit G-key alphabet and extended sliding-window capacity.
- Code refactoring and cleanup.
- Removal of development and debug instrumentation.
- Performance optimizations.
- Integration of additional processing stages.

The exact feature set and pipeline configurations will be finalized during development.


# Archiving Tools

| | `pushk` | `zip` | `rar` | `lzma` | `7z` | `xz` | `zstd` | `brotli` | `bzip2` | `gzip` | `arj` |
|---|---|---|---|---|---|---|---|---|---|---|---|
| **Version** | `0.1.0` | `3.0` | `7.00` | `5.4.5` | `23.01` | `5.4.5` | `1.5.5` | `1.1.0` | `1.0.8` | `1.12` | `3.10` |
| **Parameters** | default | `-9` | `-m5` | `-9e` | `-mx9` | `-9e` | `--ultra -22` | `-q 11` | `-9` | `-9` | `-jm` |


## `.cells` - 2D-Videoram dump file benchmarks

| File | Original | pushk | zip | rar | lzma | 7z | xz | zstd | brotli | bzip2 | gzip | arj |
|---|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| `example7.cells` | 16 384 | 1 428 | 3 350 | 2 331 | 1 724 | 1 569 | 1 772 | 2 223 | 1 906 | 3 688 | 3 205 | 3 400 |
| `example8.cells` | 16 384 | 1 964 | 2 100 | 1 916 | 1 694 | 1 788 | 1 740 | 1 691 | 1 728 | 1 949 | 1 955 | 2 069 |
| `example9.cells` | 16 384 | 2 433 | 1 817 | 1 494 | 1 289 | 1 443 | 1 336 | 1 341 | 1 301 | 1 715 | 1 672 | 1 808 |
| `example10.cells` | 16 384 | 1 784 | 1 706 | 1 423 | 1 166 | 1 357 | 1 212 | 1 325 | 1 219 | 1 664 | 1 560 | 1 680 |

The current 0.1.0 demonstration pipeline performs particularly well on `example7.cells` and `example8.cells`.

Results for `example9.cells` and `example10.cells` are more limited by the current configuration, including:

- Restricted Huffman tree configurations.
- Fixed processing pipeline.
- 64-byte sliding window.
- Default entropy-coding settings.

These limitations are among the areas targeted for improvement in the next development iteration.


## `.bf16` - BFloat16 arrays benchmarks

| File | Original | pushk | zip | rar | lzma | 7z | xz | zstd | brotli | bzip2 | gzip | arj |
|---|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| `qwen3.5-0.8b-vec-1024.bf16` | 2 048 | 1 604 | 1 900 | 1 814 | 1 767 | 1 918 | 1 812 | 1 683 | 1 575 | 1 832 | 1 743 | 1 845 |
| `qwen3.5-2b-vec-2048.bf16` | 4 096 | 3 141 | 3 492 | 3 403 | 3 310 | 3 458 | 3 356 | 3 263 | 3 015 | 3 362 | 3 337 | 3 438 |
| `qwen3.5-4b-vec-2560.bf16` | 5 120 | 3 875 | 4 307 | 4 296 | 4 043 | 4 197 | 4 088 | 4 055 | 3 763 | 4 117 | 4 152 | 4 262 |
| `qwen3.5-9b-vec-4096.bf16` | 8 192 | 6 279 | 6 781 | 6 768 | 6 319 | 6 503 | 6 364 | 6 527 | 6 045 | 6 323 | 6 626 | 6 762 |

*All PUSHK results in this section were obtained using the 0.1.0 demonstration pipeline.*

*Test fragments are derived from Qwen model weights, which are distributed under the Apache License 2.0. License text: [`pushk/data/vectors/LICENSE`](pushk/data/vectors/LICENSE), attribution and scope: [`pushk/data/vectors/NOTICE`](pushk/data/vectors/NOTICE).*

### FPGA-oriented BF16 decompressor — architectural concept

A compact, FPGA-oriented BF16 decompressor is being considered, with an emphasis on deterministic streaming decoding.

The proposed architecture consists of two main stages:

**Stage 1 — TCode decoding**

- Parses the encoded symbol stream.
- Reconstructs the corresponding symbols and extracts BF16 fields.

**Stage 2 — Multi-byte stream output**

- Assembles decoded fields into multi-byte BF16 output words.
- Provides a streaming output interface.

Once the pipeline is filled, the output stage is expected to sustain the configured data rate, subject to input availability and downstream flow control.

Actual throughput, resource utilization, pipeline depth, and timing closure have not yet been established. These parameters will depend on the target FPGA family, implementation architecture, and clock constraints.

## `.xsvf` - Xilinx Serial Vector Format 


| № | File | Original |
|--:|---|--:|
| 1 | `cmb32f407hdmir3_hdmi_demo.xsvf` | 343 432 |
| 2 | `gvif_video_core_test.xsvf` | 237 826 |

| № | zip | rar | lzma | 7z | xz | zstd | brotli | bzip2 | gzip | arj |
|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| 1 | 30 150 | 28 554 | 25 023 | 26 157 | 25 068 | 25 414 | 24 419 | 28 734 | 29 990 | 30 335 |
| 2 | 17 258 | 16 978 | 14 027 | 15 253 | 14 072 | 14 582 | 14 185 | 16 204 | 17 102 | 17 357 |

*Internal PUSHK pipeline variants for reference:*
| № | pushk | xsvf_cmd | rle_ctl | rle_dat | decomposed |
|--:|--:|--:|--:|--:|--:|
| 1 | ~28 KBytes | 2 773 | 16 669 | 38 644 | 58 109 |
| 2 | ~14 KBytes | 1 950 | 12 040 | 14 588 | 28 601 |

The `xsvf_cmd`, `rle_ctl`, and `rle_dat` columns represent the corresponding components of the decomposed intermediate representation.

The `decomposed` column represents their combined size, including the reported representation overhead.

The PUSHK results above are from the current demonstration implementation.  
Further evaluation is needed to establish the best balance between compression ratio and decoding complexity.

For version 0.2.0, the pipeline is expected to support different configuration profiles:

- **High-ratio configuration:** prioritizes compression efficiency.
- **MCU-friendly configuration:** prioritizes simpler and more resource-efficient decoding.

The final configuration strategy and its benchmark results will be established after the dynamic pipeline is implemented.


## `.scr` — ZX Spectrum Screen Dumps

No .scr benchmark results are published for PUSHK 0.1.0. This preview does not enable several stages that are highly relevant to this format, such as bit-plane splitting, clustering, deduplication, adaptive entropy coding, and container support. Therefore, no compression-ratio claims are made for .scr files in v0.1.0.
Evaluation on a documented .scr corpus is planned for PUSHK 0.2.0. Any expected benefits from these planned stages remain a hypothesis until formally measured.

## Expected Improvements in v0.2.0
Future compression gains will be driven by a combination of specialized preprocessing 2D-filters:
- Utilizing `vhliboptimal` for partial or complete deduplication of similar patterns.
- Applying the `pushk2pre1move` filter, optimized for ZX Spectrum memory layout.
- Leveraging `vhlibzxtools` for 8x8 ZX cell clustering, deduplication, bit-stuffing, and rotation.


| Tool | Short description |
|:---|:---|
| `pushk2pre1move` | Block Move / Transform — counter-driven deterministic block rearrangement (YAML config) before compression |
| `pushk2pre2spc` | Representation analysis — byte presence map + symbol spectrum (`-statfile`, 1024 B) |
| `pushk2pre3rdrop` | Split/Merge using an RDROP table (offset, block count ≤256, block size) |
| `pushk2pre4bf16` | BF16 weight splitter — splits values into sign / exponent / mantissa streams |
| `pushk2pre5xsvf` | XSVF Split/Merge — separates the command stream from the data stream |
| `pushk2pre6splmr` | Split/Merge a binary file into consecutive parts |
| `pushk2pre7rle` | 7-bit RLE Packer/Unpacker (`vhlibrle7b`) with bmode / smode / dmode |
| `pushk2scn1svg` | Inspector — binary structure scanner rendering SVG “DNA” fingerprints and windowed byte statistics |
| `vhpack81treesvg` | Huffman — visualizes TCode / Spectrum / code trees as SVG |

**References:**

| Tool | Repository |
|:---|:---|
| `pushk2pre1move`  | https://github.com/vigatron/pushk2pre1move |
| `pushk2pre2spc`   | https://github.com/vigatron/pushk2pre2spc |
| `pushk2pre3rdrop` | https://github.com/vigatron/pushk2pre3rdrop |
| `pushk2pre4bf16`  | https://github.com/vigatron/pushk2pre4bf16 |
| `pushk2pre5xsvf`  | https://github.com/vigatron/pushk2pre5xsvf |
| `pushk2pre6splmr` | https://github.com/vigatron/pushk2pre6splmr |
| `pushk2pre7rle`   | https://github.com/vigatron/pushk2pre7rle |
| `pushk2scn1svg`   | https://github.com/vigatron/pushk2scn1svg |
| `vhpack81treesvg` | https://github.com/vigatron/vhpack81treesvg |
| `vhliboptimal`    | https://github.com/vigatron/vhliboptimal
| `vhlibzxtools`    | Scheduled for publication in Q1 2027.

Also published:  
source code of the **legacy demo decompressor** [legacy_2025_2026_unpack_demo](./demo/legacy_2025_2026_unpack_demo), which unpacks the test data demonstrated in early 2026. 


---

> **December 1, 2026 — scope correction & release status.**
> PUSHK is **not a new paradigm**: it is a domain-specific variant of the existing
> representation-first (transform-based) compression family — the same lineage as BWT,
> delta/move filters and structural preprocessors. The earlier “paradigm shift” wording
> should be read in this narrower sense.

The **first version of the compression pipeline is nearing completion**, with the source
release planned for this month (December 2026). The first experimental build already
works well on:

- `.cells` — CMBoard Video RAM / Sprites Layout
- `.zxscr` — ZX Spectrum screen layout
- `.xsvf` — Xilinx Serial Vector Format
- raw BF16 arrays


> **Important note (March 2026):** 
The project has been officially renamed from **PUSH** to **PUSHK** to avoid name collisions with legacy archivers and unrelated projects. All documentation, source code, and references have been updated accordingly.

## Abstract: Representation-First Entropy Management

PUSHK is **not** a classical archiver and **not** just an improved coder. It is a complete compression pipeline that moves the heavy lifting to the data-representation stage. Rather than searching for patterns inside fixed data, PUSHK physically transforms the input so that it becomes *inherently* more compressible by itself.

The March 23, 2026 preprint “PUSH Archiver: representation-first compression” (Viktor Glebov) formalizes this idea at a research level. It examines formal boundaries of provability, compares PUSHK to the Burrows-Wheeler Transform (BWT), and explains why this approach represents a domain-specific take on an established paradigm: **representation-first compression**.

This README builds directly on our earlier analysis (“PUSH Архиватор: анализ и потенциал”) and integrates the latest preprint findings.

## 1. Can PUSHK’s Effectiveness Be Formally Proven?

**Short answer:** In the general case — no. In a narrow, restricted domain — yes, partially.

Information theory remains inviolable. Shannon’s entropy is unchanged by any reversible transformation:

$$
H(X) = -\sum p(x) \log_2 p(x)
$$

For any bijective transformation \( T \):

$$
H(T(X)) = H(X) \quad (\Delta = 0)
$$

PUSHK reduces **effective entropy** *relative to the downstream coder* (RLE, Huffman, ANS, etc.):

$$
H_{\text{coder}}(T(X)) = H_{\text{coder}}(X) + \Delta_{\text{eff}}, \quad \Delta_{\text{eff}} \leq 0
$$

**Provable properties:**
- The transformation is fully lossless and reversible.
- For structured tiles, repeat counts increase, unique symbols decrease, and RLE run lengths grow.
- Huffman average code length shrinks when symbol distribution becomes more skewed:

$$
L = \sum p(x) \cdot l(x)
$$

**Non-provable claims:**
- Global superiority over 7-Zip / PAQ on arbitrary files.
- Performance on random, encrypted, or already-compressed data (PUSHK may even increase size).

PUSHK shines on domain-specific data — especially 2D graphics and structured blocks — exactly as identified in our previous analysis.

## 2. Comparison with Burrows-Wheeler Transform (BWT)

The preprint explicitly benchmarks PUSHK against BWT (1994), the classic “representation-first” method.

**BWT** performs one global permutation via lexicographic sorting of all cyclic shifts:

$$
\text{BWT}(T) = \text{last column of the sorted matrix of cyclic shifts}
$$

Both techniques leave true entropy unchanged and create low-entropy regions for later coders. However, they differ significantly:

| Parameter              | BWT (1994)                              | PUSHK (2026)                                              |
|------------------------|-----------------------------------------|-----------------------------------------------------------|
| Scope                  | One global permutation (entire block)   | Multi-level: analysis → clustering → tile segmentation    |
| Adaptivity             | Global suffix sorting                   | Local statistics + entropy control per region             |
| Target domain          | Optimal for text (1D streams)           | Designed for graphics and structured 2D data              |
| Entropy management     | Passive (symbol grouping only)          | Active (creates multiple low-entropy zones deliberately)  |
| Coder synergy          | Boosts RLE + MTF                        | Boosts RLE + dictionary + Huffman/ANS simultaneously      |
| Complexity             | \(O(n \log n)\) sorting                 | Analysis + several targeted local permutations            |
| Worst-case degradation | High on random/encrypted data           | Lower thanks to intelligent segmentation                  |

**Conclusion:** BWT proved that “a clever permutation can be more powerful than any coder.” PUSHK goes further by replacing one global sort with domain-aware, multi-level entropy management.

## 3. Where Does “Compression” End and “Preprocessing” Begin?

Classic monolithic approach:

DATA → COMPRESSION → BITSTREAM


PUSHK pipeline:

DATA → PREPROCESSING (analysis + permutation + dictionary) → COMPRESSION (RLE + Huffman/ANS) → BITSTREAM


The boundary is defined by **intent**, not algorithm:
- If the step is reversible and its goal is final size reduction → it is part of compression.
- If you stop at analysis/sorting without encoding → it is pure preprocessing.

PUSHK deliberately lives on this boundary and is best described as a **hybrid compression pipeline**.

**Philosophical inversion:**
- Classic mindset: “We compress data.”
- PUSHK mindset: “We **make** data compressible.”

This inversion is the core of the project’s potential.

## 4. Harsh Engineering Truth + Greatest Potential Areas

The preprint is refreshingly honest:
- PUSHK is a **strong, genuine idea** for domain-specific entropy reduction.
- It is **not** “a new Shannon,” not universal, and not a drop-in replacement for 7-Zip or PAQ.

**Where PUSHK delivers the biggest gains** (updated from our previous analysis):

- Data-aware compression for graphics, tile-based assets, and structured 2D arrays.
- Adaptive preprocessing pipelines with automatic structure detection.
- Hybrid workflows: PUSHK → PAQ (structural reduction + probabilistic modelling).

**status on December 2026**
- preprint published;
- pipeline v1 complete, sources this month;
- legacy demo decompressor sources released;
- benchmarks after release.

**Status on March 2026**
- Preprint published.
- Full source code expected within 4–6 months (Q3–Q4 2026). Working on table reindexing optimization
- Benchmarks against PNG tiles, game assets, and scientific datasets planned immediately after code release.


## Final Thoughts

PUSHK does not try to beat Shannon’s limit. It redefines the playing field *before* Shannon’s rules apply. By moving from passive pattern hunting to active entropy management through representation-first transformations, PUSHK opens a new chapter in practical data compression — especially for graphics and any data with inherent 2D or block structure.

We remain excited about its potential exactly as outlined in our earlier analysis. Once the source code drops, we will publish detailed benchmarks and integration guides.

---


**Project rename note:** PUSH → PUSHK (March 2026)

Contributions, discussions, and early feedback are welcome. Star the repo if you’re interested in representation-first compression!

**Author:** Viktor Glebov / V01G04A81

---

## Licensing

The PUSHK source code and the project's own test data are licensed under the **MIT
License** — see [`LICENSE`](LICENSE).

One exception: the BF16 test vectors in [`pushk/data/vectors/`](pushk/data/vectors/)
are short fragments extracted from Qwen3.5 model weights (Qwen3.5-0.8B, Qwen3.5-2B,
Qwen3.5-4B, Qwen3.5-9B), Copyright (C) Alibaba Cloud / Qwen Team, and remain under the
**Apache License 2.0**:

- license text — [`pushk/data/vectors/LICENSE`](pushk/data/vectors/LICENSE);
- attribution, scope, checksums and the "unmodified fragment" statement —
  [`pushk/data/vectors/NOTICE`](pushk/data/vectors/NOTICE);
- descriptive notes and benchmark reproduction steps —
  [`pushk/data/vectors/README.md`](pushk/data/vectors/README.md).

A summary of all third-party material is kept in [`NOTICE`](NOTICE). The Apache
License 2.0 applies to those data files only; it does not extend to the rest of the
project, and the MIT license does not extend to them. If you redistribute the
repository or the test vectors, keep the license and notice files alongside the data.

Third-party libraries and submodules under `pushk/src/extmods/` and `pushk/extapps/`
carry their own license files.
