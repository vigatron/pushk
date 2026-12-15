# PUSHK

![Language](https://img.shields.io/badge/language-C%2B%2B17-blue)
![Version](https://img.shields.io/badge/version-0.1.0-green)
![CMake](https://img.shields.io/badge/cmake-3.16%2B-blue)
![License](https://img.shields.io/badge/license-MIT-green)
![Author](https://img.shields.io/badge/author-V01G04A81-purple)

# Description

PUSHK Archiver — Revision 0.1.0 (preview).

Representation-first compression pipeline: domain-aware preprocessing
(pre-filters) followed by global-key and Huffman packing. The project is an
experimental data compressor: input formats are split into independent streams,
each stream is packed separately, and all streams are assembled into a `.pushk`
container.

# Requirements and Build

Requirements:

- C++17 compiler (GCC/Clang), CMake 3.16 or newer
- git submodules: `src/extmods/vhlib*` (read-only) and `extapps/*` (external tools)
- external tools are required for packing: split/RLE filters for the matching
  formats; Huffman stages also need `pushk2scn1svg` (heating map) and
  `vhpack81treesvg` (Huffman tree SVG)

```sh
# 1. Sources and submodules
git clone --recursive <repo-url> pushk2
# or, from an existing checkout:
python3 extapps/update_external_tools.py --init

# 2. External tools: build in extapps/_build/<name>, install to $HOME/bin/pushk2
python3 extapps/build_tools.py

# 3. Main application (use a fresh build directory; build/ may hold a stale cache)
cmake -S . -B tmp/build -DCMAKE_BUILD_TYPE=Release
cmake --build tmp/build -j

# 4. Binary
./tmp/build/pushk2
```

Optional: `-DENABLE_ASAN=ON` enables AddressSanitizer (GCC/Clang only).

The external tools are looked up in `$HOME/bin/pushk2`; another folder can be
selected with `-toolsfolder`.

# Quick start

```sh
# pack
./tmp/build/pushk2 -pack \
    -srcfile data/cells/example7.cells \
    -dstfile results/cells/example7.cells/example7.pushk

# unpack
./tmp/build/pushk2 -unpack \
    -srcfile results/cells/example7.cells/example7.pushk \
    -dstfile results/cells/example7.cells/example7.cells
```

# Command Line Interface

```
pushk2 -pack|-unpack -srcfile <file> [-dstfile <file>] [-toolsfolder <dir>]
       [-S <n>] [-B <n>] [-cd <n>] [-cntr]
       [-userhint-vhcells256] [-userhint-vhzxscr] [-userhint-xsvf] [-userhint-bf16array]
       [-logfolder <dir>]
```

| Key                    | Type   | Default                              | Status       | Description |
|------------------------|--------|--------------------------------------|--------------|-------------|
| `-pack`                | cmd    | — (required)                         | works        | Pack source file into `.pushk` |
| `-unpack`              | cmd    | — (required)                         | works        | Restore source file from `.pushk` |
| `-srcfile`             | file   | — (required)                         | works        | Input file (pack: source, unpack: `.pushk`) |
| `-dstfile`             | file   | pack: `<src>.pushk`; unpack: `<src>` without `.pushk` | works | Output file |
| `-toolsfolder`         | string | empty → `$HOME/bin/pushk2`           | works        | External tools folder; relative paths resolve from `$HOME`, non-existent explicit folder is an error |
| `-S`                   | int    | `1024` (1..16384)                    | ignored      | Scan block size (overridden by the preset) |
| `-B`                   | int    | `1024` (1..16384)                    | ignored      | Pack block size (overridden by the preset) |
| `-cd`                  | int    | `0` (0..4096)                        | ignored      | RDROP block size (`0` = disabled); stored but not used |
| `-cntr`                | flag   | off                                  | experimental | Single-symbol container; packing aborts with `ContainerGroupByCountRepsSyms() unimplemented` (105) |
| `-userhint-vhcells256` | flag   | off                                  | ignored      | Hint: `.cells` 16K |
| `-userhint-vhzxscr`    | flag   | off                                  | ignored      | Hint: ZX screen |
| `-userhint-xsvf`       | flag   | off                                  | ignored      | Hint: XSVF |
| `-userhint-bf16array`  | flag   | off                                  | ignored      | Hint: BF16 array |
| `-logfolder`           | string | `$TMP/ramdisk/pushk2/<srcname>` if `$TMP/ramdisk` exists, else `$TMP/pushk2/<srcname>` | works | Logs and working folder (created if missing) |

Notes:

- Type detection is based on file extension and size (`VHPack81Inspector`);
  `-userhint-*` flags are accepted but do not affect detection.
- `-S` and `-B` are overwritten by every `HuffPack256/512/1024` pipeline chunk
  (block size comes from the preset), so the CLI values have no effect.
- `-cd` is stored in `sInParams::optRDrop` but never read: RDROP sizes are fixed
  by the preset (`CellsRDrop32/64/2048`).
- `-cntr` activates the single-symbol container path (`SetContainerEnableFlag`),
  but the container stages are stubs (104/105): with `-cntr` packing stops at
  `ContainerGroupByCountRepsSyms() unimplemented`. The container payload is not
  written into the stream, so such files could not be unpacked anyway.
- `-dstfile` explicit value is used as-is; unpack derives the name only when the
  source ends with `.pushk`.

# Supported Formats

| Extension / size | `DataArrType` | Description | Pack | Unpack |
|---|---|---|---|---|
| any file, unknown format | `Def` | arbitrary stream, Huffman only | ✅ requires external tools | ✅ GKeys + Huffman path, validated on synthetic containers |
| `.cells`, 16384 bytes | `CellsStd` | CMBoards 16K VideoRAM dump | ✅ requires `pushk2pre2spc` | ✅ byte-for-byte |
| `.scr`, 6912 bytes | `ZxScr` | ZX Spectrum screen dump | ⚠️ partial (split/move only, Huffman stage disabled) | ⏳ reverse filters pending |
| `.xsvf`, any size | `Xsvf` | Xilinx Serial Vector Format (JTAG stream) | ⚠️ partial (split/RLE only, Huffman stage disabled) | ⏳ reverse filters pending |
| `.bf16`, even size | `Bf16` | array of bfloat16 values, 2 bytes per value | ✅ | ✅ byte-for-byte |

Notes:

- `.cells` detection always calls the SPC tool; without `pushk2pre2spc` the
  inspector fails and packing stops with an error.
- `CellsVGrad` is chosen when the SPC report has exactly two distinct symbols;
  the heuristic is a draft and may classify regular tiles incorrectly.
- A Huffman block supports at most 129 leaves (TCode < 0x80): data with 130 or
  more distinct symbols in one block fails to pack.
- `ZxScr` and `Xsvf` presets currently stop after the split/RLE filters: their
  `HuffPack*` stages are disabled, so those streams are stored without Huffman
  packing.

# Current limitations

- The whole input file is loaded into memory (1 GiB cap); there is no streaming
  block loop at the application level.
- Tracks larger than 16 KiB are not defined: `EnterPackProc` splits the track,
  but `PackAndWrite` keeps only the last part, so a stream (track) larger
  than 16 KiB is packed incorrectly.
- `-unpack` reverse filters `ZxSplit`/`ZxMove`/`XsvfSplit`/`XsvfRle` are not
  implemented (`verrUndefined`, "Unpack operator TODO").
- `-S`, `-B`, `-cd` and `-userhint-*` are parsed but have no effect.
- `-cntr` is unimplemented: packing aborts in `ContainerGroupByCountRepsSyms()`
  (105), and the container payload is never written into the stream.
- Format limits: ≤ 255 tracks per container, ≤ 65535 bytes per track, ≤ 256
  addressable global keys (1-byte local index), ≤ 129 Huffman leaves per block
  (a block with 130+ distinct symbols fails to pack).
- Packing requires the external tools: split/RLE filters for the matching
  formats; Huffman stages additionally need `pushk2scn1svg` (heating map) and
  `vhpack81treesvg`. If a required tool is missing or fails, packing aborts.
- The pipeline is single-threaded.

# Architecture

`VHPushK2` (main application):
- CLI (`VHPushk2CLI`) and parameter validation (`VHPushK2CLIConfig`)
- Inspector (`VHPack81Inspector`) — `DataArrType` detection
- Pipeline preset (`VHPack81Pipeline`, stateless, hardcoded per dtype)
- Tracks (`VHPack81Track`) — one buffer per stream
- Operators (`VHPack81Operator`) — pre-filter + `VHPCK81Mgr` packing
- Container assembly (`VHPushK2`) — `[N][sizes][blocks]` + header
- Unpack (`VHPack81Restore`) — header/CRC, GKeys, Huffman, reverse filters
- Bit reader (`VHPack81InBitStream`) — MSB-first with bounds checking
- Packing manager (`VHPCK81Mgr`) and key/reps transfer (`VHLidxGidx`)
- CRC32 (`VHPack81CRC32`)

Packing stages (per stream): pre-filter → GKeys collection → local Huffman
packing → container.

# `pushk` file header

```c++
struct PushkFileHeaderR010 {   // 16 bytes, packed, little-endian
    uint8_t  hdr[4];           // 'PSHK'
    uint8_t  mver;             // 0
    uint8_t  sver;             // 1
    uint8_t  opt1;             // reserved, 0
    uint8_t  opt2;             // DataArrType
    uint32_t fsize;            // original (uncompressed) file size
    uint32_t crc;              // CRC32 of the container content
} __attribute__((packed));
```

Container content: `[1 B: N][N × uint16 LE: track sizes][track data…]`.

# Structure type (`opt2`)

| Value | `DataArrType` | Input |
|---|---|---|
| 0 | `Def` | arbitrary stream (Huffman only) |
| 1 | `CellsStd` | `.cells` standard |
| 2 | `CellsVGrad` | `.cells` vertical gradient |
| 3 | `ZxScr` | `.scr` ZX screen |
| 4 | `Xsvf` | `.xsvf` |
| 5 | `Bf16` | BF16 array |
| ≥ 6 | invalid | — |

The block ↔ track mapping is not stored in the file: it is implied by the
pipeline preset for `opt2`.

# External Dependencies

Submodules are located in `src/extmods` and used read-only:

| Library | Version | Source |
|---|---|---|
| `vhlibplatform` | 0.5.0 | https://github.com/vigatron/vhlibplatform |
| `vhlibfsys` | 0.1.4 | https://github.com/vigatron/vhlibfsys |
| `vhlibargs` | 0.2.1 | https://github.com/vigatron/vhlibargs |
| `vhlibmetacrc` | 0.0.3 | https://github.com/vigatron/vhlibmetacrc |
| `vhlibbitptr` | 0.0.1 | https://github.com/vigatron/vhlibbitptr |
| `vhlibtimerstamp` | 0.0.2 | https://github.com/vigatron/vhlibtimerstamp |

External pre-filter tools are separate programs (`extapps/`, read-only
submodules), built by `extapps/build_tools.py` and looked up in
`$HOME/bin/pushk2` or the `-toolsfolder` folder:

| Tool | Purpose |
|---|---|
| `pushk2pre1move` | block move/transform filter (CellsMove / ZxMove) |
| `pushk2pre2spc` | representation analysis (byte presence map + symbol spectrum); used by the inspector for `.cells` |
| `pushk2pre3rdrop` | RDROP split/merge (CellsRDrop32/64/2048) |
| `pushk2pre4bf16` | BF16 split (e8 / sm8) |
| `pushk2pre5xsvf` | XSVF split (commands / data) |
| `pushk2pre6splmr` | binary split/merge into parts |
| `pushk2pre7rle` | 7-bit RLE packer (single / dual / D-mode) |
| `pushk2scn1svg` | inspector/heating map report (SVG) |
| `vhpack81treesvg` | Huffman tree representation (SVG) |

# Test Files

Single `weight` vector from publicly available Qwen models in BF16 format
(`data/vectors/`):

| File | Bytes | Values |
|---|---|---|
| `qwen3.5-0.8b-vec-1024.bf16` | 2048 | 1024 |
| `qwen3.5-2b-vec-2048.bf16` | 4096 | 2048 |
| `qwen3.5-4b-vec-2560.bf16` | 5120 | 2560 |
| `qwen3.5-9b-vec-4096.bf16` | 8192 | 4096 |

`Values` — vector length in BF16 values (2 bytes per value).

These vectors are fragments of Qwen3.5 model weights and are licensed under the Apache
License 2.0, not MIT: see [`data/vectors/LICENSE`](data/vectors/LICENSE),
[`data/vectors/NOTICE`](data/vectors/NOTICE) and [`data/vectors/README.md`](data/vectors/README.md).

ZX examples (`data/zx/`): `example1.scr` … `example6.scr`, 6912 bytes each.

CMBoard Video Layout `CELLS` files with tiles (`data/cells/`):
`example7.cells` … `example10.cells`, 16384 bytes each.

XSVF examples (`data/fpga/`):

| File | Bytes |
|---|---|
| `cmb32f407hdmir3_hdmi_demo.xsvf` | 343432 |
| `gvif_video_core_test.xsvf` | 237826 |

# Tests and Benchmarks

Class tests (`testcase_01`…`testcase_10`, subprojects in `testcases/`):

```sh
python3 testcases/test_classes.py
```

External tool tests (`testcase_11`…`testcase_17`, require tools built in
`extapps/_build/`):

```sh
python3 testcases/test_external.py
```

Reports are written to `testcases/test_results/`. Packing and benchmark scripts
live in `scripts/`; results are written to `results/<file>/`.

# Project layout

```
src/mods         engine: CLI, container, inspector, operators, huffman, logs
src/extmods      read-only submodules (vhlib*)
extapps          read-only external tools submodules + build/update scripts
data             input samples (cells, zx, fpga, vectors)
results          packing results (git-ignored)
scripts          packing/benchmark scripts
testcases        class and external-tool test subprojects
docs/screens     screenshots
```

# Versions

| Version | History |
|---|---|
| 0.1.0 | Tracks & inspector, pipeline pack, container v2, unpack (Bf16/CellsStd) |
| 0.0.0 | Draft: `ver1 = 0`, `ver2 = 0`, CRC hardcoded |

# License

MIT License, Copyright (c) 2026 V01G04A81. See `LICENSE`.
